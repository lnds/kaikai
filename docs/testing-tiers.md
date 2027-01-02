# Testing tiers

Decision pinned 2026-04-29 (post fibers + perceus honesty-targets).
Three tiers of test coverage with explicit cadence: per-commit, per-PR,
and daily. The point is that **velocity at the lane level (parallel
agents in worktrees, tag at lane close, semver per release) does not
require running every test on every commit — it requires being honest
about which tier ran and when**.

Sister docs:
- `docs/fibers-honesty-targets.md` — what "fibers as advertised" means.
- `docs/perceus-honesty-targets.md` — what "RC as advertised" means.
- This file — what "tested as advertised" means.

## The problem

Today's session uncovered three preexisting bugs whose commit messages
all claimed `make test clean`:

- R2 — `m8x_2_yield_interleave` SIGSEGV from v0.4.0 (R2 scheduler land).
- R3 — `interp.kai` panic from `9fe6f6d` (match-scrutinee leak plug).
- R4 — `let _ = fiber_spawn(...)` deadlocks (never had a fixture).

The pattern: **the gate the commit message named was not the gate that
ran**, or the fixture for the case did not exist. `make selfhost` was
honest in its day (then a byte-identical fixed point across stage 1
↔ stage 2; today narrowed to per-compiler determinism — see
`docs/decisions/bootstrap-relax-byte-identical-2026-05-22.md`);
`make test` was honest in name but partial in practice;
`make demos-no-regression` was honest about its baseline but the
baseline did not include the regressions.

The fix is not "run more tests per commit" — that murders velocity
when 510 commits land in 10 days. The fix is to **name three tiers
explicitly, run each at its own cadence, and let CI — not the prose of
a commit message — record which tier ran**.

## Tier 0 — pre-commit (local, fast)

~30-60 seconds. Run inside the worktree before a commit while iterating
on compiler code.

```
make tier0    # selfhost + tier0-gates
```

`make selfhost` checks that `kaic2b` and `kaic2c` (stage 2 compiled by
itself, twice) are byte-identical; stage 1's output (`kaic2a.c`) is not
required to match stage 2's (see `docs/decisions/bootstrap-relax-byte-identical-2026-05-22.md`).
`tier0-gates` is every other gate: `fast-gates` (the audits that need no
compiler) and `kaic2-gates` (the ones that need a built `kaic2`, the demo
baseline among them).

Tier 0 is local feedback, not the merge gate: CI runs the same targets
on every PR, so what a skipped local run misses is caught there. The
3-level gate's "Level 1 mechanical" maps onto Tier 0.

## Tier 1 — per-PR (the merge gate)

Runs in CI on every PR. Green on the required checks is what merges.

```
make tier1    # make test + demos baseline + fmt + negatives + stdlib modules + audits + …
```

CI does not run it as one job. `tier1.yml` builds the C `kaic2` once and
partitions `make tier1` across the `tier1-shard-N` and `tier1-part-*` targets,
packed into runners; a `preflight` job runs the checks that need no compiler of
the tree first, and the fan-out needs it;
`tier1-native.yml` builds the native `kaic2` once and gates that backend.
The required checks are `tier1`, `tier1-native`, `tier1-tsan`,
`tier1-mn-corpus`, `tier1-macos-mn` and `cost-ab`; the workflow structure
is in `docs/ci-time-analysis.md`. `cost-ab` measures self-compile, the
empty program and an edit of a multi-module program whose modules give
warnings (`docs/build-system.md` §`tools/cost-ab.sh`). Running
`make tier1` locally is optional, for faster feedback.

**Disciplina**: the evidence is the CI run on the PR's head commit —
"make test clean" as prose is not the same as `make test exit 0` as
fact.

The 3-level gate's "Level 2 invariant verifier + audit" and most of
"Level 3 demo gate" map onto Tier 1.

**Fixture optimisation level.** On a PR the light slices compile each
fixture's emitted C at `-O0` (`TIER1_LIGHT_OPT` in the root `Makefile`,
passed to `test-light-shard` as `LIGHT_OPT`). A fixture's C build is
almost all clang optimising the runtime and the core it includes, and a
test needs its program to run, not to run fast. The phases outside the
light slices — the self-compiles, the RC ledger, the namespace axes, the
sanitizer shards — keep the flags their recipes set. Running
`make -C stage2 <target>` by hand still uses `-O2`.

## Stdlib tests — a `test` block by default

A stdlib function is tested by a `test` block in
`tests/stdlib/<module>_test.kai` that asserts on the value it returns.
`make test-stdlib-values` runs them all. `tests/stdlib` is a package, so
its files build as one binary and a new `*_test.kai` runs with nothing to
register. The target runs on the C backend in `tier1-part (linearity)` and on the
native one in `native-shard-1b`, which is why a check on values needs no
golden program to cover both backends.

A golden program under `examples/stdlib/` costs a compile, a link and a
run of its own. It is the right form when the check needs one:

- **The printed form** is what is under test: `show`, interpolation, real
  formatting, the order of effects, or a grid of results too large to
  state as asserts.
- **A diagnostic, a trap, the emitted C or a reference count**, which a
  block cannot observe.
- **The compiler** is what is under test through the stdlib: dispatch,
  name reach, derives, units, refinements. A shared binary imports more
  modules than the program did and would check something else.
- **The host**: files, sockets, processes, the environment, stdin,
  the secure random source.
- **The target**: integer width, libm, runtime primitives. The wasm and
  WASI parity gates walk `examples/`, not `tests/`.
- **More than one thread**: the M:N gate walks `examples/` too, so a
  program with fibers stays there.
- **Scale**: a time, stack or memory bound that needs its own process.

Moving a golden program to a block takes it out of the parity, M:N, wasm
and WASI walks. Every value the golden pinned must appear in an assert.

## Negative-space discipline (issue #511)

Positive tests assert "this valid program compiles and runs". They do
NOT assert "this invalid program is rejected with the expected
diagnostic". That blind spot let `pub` go silently unenforced for the
full life of the language (issue #510): the contract was advertised
in `docs/design.md` and 672 `pub` lines across `stdlib/` assumed
otherwise, but no test ever asserted "a non-`pub` decl called across
modules is rejected", so the gap survived three years.

**Every contract advertised in primary docs must have a negative
fixture that asserts the rejection.** Without that, the contract is
not load-bearing — it's an aspiration the compiler may or may not
have implemented.

Negative fixtures live under `examples/negative/<category>/` and are
gated by `tools/test-negative.sh`, wired into Tier 1 via the
`test-negative` target. Three modes are supported:

- **Compile-time**: `<name>.kai` + `<name>.err.expected`. The harness
  runs `kaic2 <name>.kai`, asserts non-zero exit, and greps stderr
  for the first line of the golden — same convention as the existing
  `test-modules-qualified-neg` target. Multi-file fixtures use
  `<dir>/main.kai` + `<dir>/lib.kai` + `<dir>/main.err.expected`.
- **Stage 1 rejection**: `<name>.kai` + `<name>.kaic1.err.expected`
  routes to `stage1/kaic1` instead of `kaic2` (used for stage-2-only
  features like `protocol`, `impl`, `effect`).
- **Runtime-time**: `<name>.kai` + `<name>.run.err.expected`. The
  harness compiles via kaic2 → cc, runs the binary, asserts non-zero
  exit, and greps stderr for the panic message. Used for contracts
  that `docs/effects-impl.md` declares runtime-only (one-shot resume
  is the prototype). A runtime fixture in the backend-parity corpus
  (`tools/lib/corpus.sh`) also runs there, so every backend must print
  the same panic the C golden pins.

Two optional siblings:

- `<name>.core.kai` — implicit `--core` invocation.
- `<name>.flags` — extra CLI args (e.g. `--core stdlib/protocols.kai`
  for derive fixtures, `--path stdlib` for actor fixtures).

When a fixture is authored and the language SILENTLY ACCEPTS the
prohibited construct, the audit has succeeded — the language has a
silent contract. The fixture moves to
`examples/negative/silent_contract/` (excluded from the harness via
path filter), the lane files a `bug,pre-1.0` issue, and
`silent_contract/README.md` gets a row linking the fixture to the
issue. When the issue closes, the closing lane moves the fixture
back out and adds the `.err.expected` golden.

The #511 audit surfaced 14 silent-contract fixtures clustered into
3 issues (#516, #517, #518) — see
`docs/lane-experience-issue-511-negative-tests.md` for the matrix.

## Backend-parity discipline (issue #575)

Positive tests assert "this program compiles and runs on the C
backend" (or, in a hard-coded handful, on both). They do NOT assert
that *every* fixture compiles + runs identically on both backends.
That blind spot let five LLVM-only failures ship to main in two
weeks (#513, #522, #524, #570, #571), each discovered by a
downstream consumer (notably ahu) rather than by CI.

The C backend is the spec-by-construction (it is the bootstrap
path; it must work). The native (LLVM) backend is the default.
They must agree on every program kaikai can express. When they
disagree, that is a backend bug, not a language ambiguity.

`tools/test-backend-parity.sh` walks every entry-point fixture
under:

- `examples/effects/`, `examples/segments/`, `examples/actors/`,
  `examples/perceus/`, `examples/refinements/`, `examples/llvm/`,
  `examples/packages/`, `examples/minimal/`, `examples/quickstart/`,
  `examples/stdlib/`, `examples/attributes/`, `examples/unstable/`
- `demos/`

For each fixture, the harness builds with the oracle backend
(`ORACLE_BACKEND`, default `c`) and the target backend
(`TARGET_BACKEND`, default `native`), executes both binaries (with a
30-second per-binary timeout), and diffs stdout + exit code. Any
divergence is a failure. `examples/negative/` is intentionally
excluded — those fixtures must reject at compile time, so
backend-parity (which assumes both build cleanly) does not apply.

Entry-point detection: kaikai fixtures live in two shapes —
**flat** (`<dir>/<name>.kai` is a standalone program) and
**package** (`<dir>/<pkg>/main.kai` is the entry-point; sibling
files are libraries loaded by main). The harness walks `*.kai`
directly under each listed dir for the flat shape and `**/main.kai`
for the package shape. Library files are never compiled standalone
— they would always C-FAIL at link time (no `kai_main` symbol) and
that's not a backend-parity concern.

In CI the harness runs on every PR in the three `native-parity` jobs of
`tier1-native` (with `NATIVE_PARITY_RATCHET=1`), and
for the wasm/WASI targets in the scheduled runs of `main` (§Jobs that a pull
request does not run). Each workflow builds the C
oracle of a fixture once for its parity walks: `native-parity` stores the
results `native-wasm` reads, and in `tier1-wasm` the wasm walk stores those
of the WASI walk (`tools/lib/parity-reference.sh`). An `.out.expected` golden
is not used as the reference: it pins stdout alone, and reading it instead
would stop comparing the target with what this tree's C backend does. The
nightly M:N corpus run keeps its own C build, because it compares one binary with
itself across thread counts and builds with the default `cc`, where
`native-parity` builds with clang. Locally it runs as
`tools/test-backend-parity.sh` from the repo root after `make all`.

The `make tier1-backend-parity` convenience target rebuilds `kaic2`
through `tools/parity-preserve-native.sh` rather than as a plain
prerequisite. `stage2/Makefile` resolves an unset `KAI_LLVM` from
`llvm-config` on PATH, and a keg-only LLVM (Homebrew's default) is
off PATH — so a plain prerequisite relinks an existing *native*
`kaic2` as C-only, after which the harness probes native, finds it
gone, and exits 0 with SKIP: a green that verified nothing, over a
capability the same invocation destroyed. The wrapper probes the
tree's backend capability *before* the rebuild and never lowers it:
a native tree rebuilds with `KAI_LLVM=1` (resolving a keg-only
`llvm-config` via `brew --prefix`) or stops loud; a C-only tree
rebuilds C-only and reaches the intended SKIP; and `KAI_LLVM=1`
that does not yield native fails rather than reporting SKIP over an
explicit request. `make test-parity-preserve-native` (tier 0,
hermetic) locks all four.

**Skip discipline.** Two skip mechanisms, used differently:

- `tools/backend-parity-skips.txt` — one line per fixture:
  `<relative-path>:<issue-number>:<one-line-reason>`. Every entry
  must reference an *open* tracking issue. The skip is the
  bookmark; the issue is the work. When the issue closes, the
  closing lane removes the line and re-runs the harness to confirm
  parity.
- Inline annotation — a fixture whose first line contains
  `// skip-backend-parity: <reason>` is skipped silently. Reserved
  for fixtures that are *intentionally* backend-specific by design
  (e.g. a feature only one backend implements, with no expectation
  the other ever will).

**What to do when this gate fails.** The failure output names the
fixture and the divergence (build-failure on one backend, exit-code
mismatch, or stdout diff). Two valid responses:

1. **Backend bug.** The divergence is unintended — fix the
   offending backend (usually LLVM, since the C backend is the
   spec). The fix is in scope for the same PR if small; otherwise
   file a tracking issue and add the fixture to the skips file in
   the same PR that introduced it.
2. **Intentional divergence.** The fixture exercises a
   backend-specific feature. Add the inline `// skip-backend-parity`
   annotation with a reason. This is rare — the language is
   designed for the two backends to be observationally equivalent.

Adding a new fixture to any of the walked dirs implicitly opts it
into this gate. New fixtures that fail on one backend but not the
other should not merge until the divergence is resolved or
explicitly skipped with a tracking issue.

## Generated-program differential test

The parity corpus above only holds the combinations somebody wrote.
`tools/progen` (a kaikai program) generates the ones nobody did: from a
seed it prints one well-typed, terminating, deterministic program, and
`tools/progen-diff.sh` builds each on both backends and compares stdout
and exit code. No expected output is involved — C is the reference, so
any divergence is a bug whatever the right answer is. The native build
also runs the KIR linearity check: a value freed under a live owner can
be recycled at once, which leaves the output plausible and the RC ledger
balanced; the check reads the ownership itself.

**What a generated program contains.** `Int`, `Bool` and `[Int]`
expressions; one record type and one sum type with nested payloads;
`let` and block bodies; `if`; `match` over the sum, lists and `Int`
with nested patterns, ranges and guards; lambdas and closures over
locals; the four pipes with lambdas, closures and bare function names
as stages; top-level functions that call earlier ones, recurse down a
list, or use a clause-block body; functions named after core builtins;
and locals, parameters and lambda parameters that shadow globals,
record fields and each other. It contains no effects beyond `Stdout`,
no fibers, no I/O. Every program prints the values it computes and a
checksum over all of them.

Programs are well-typed by construction (the generator builds each
expression for a requested type in a tracked scope — nothing is
generated and filtered), terminate (a function calls only functions
declared before it, or recurses down a list), and cannot trap (divisors
are non-zero literals; products, function results and list lengths are
reduced, so no value nears the `Int` range). A program that fails to
compile on both backends is therefore a finding too: either the
front-end or the generator is wrong.

**Running it.**

```sh
tools/progen-diff.sh <first-seed> <count>     # needs a KAI_LLVM=1 kaic2
stage2/build/progen-diff/progen <seed>        # print one program
```

Each seed is classified `agree`, `output-differs`, `exit-differs`,
`crash`, `timeout`, `c-rejects`, `native-rejects`, `both-reject`,
`over-release`, or `bad-program`. Anything but `agree` keeps its program, build logs and
outputs under `stage2/build/progen-diff/findings/<seed>/` and prints a
one-line reproduction command.

**Known bugs.** `tools/progen-diff-skips.txt` lists them as
`<class>:<issue>:<regex>`, the regex matched against the finding's
evidence. A matching finding is reported as known and does not fail the
run. On a new finding: reduce the program by hand, open one issue per
distinct bug, and add its signature. The entry is deleted by the PR
that closes the issue.

**Cadence.** The `progen-diff` workflow runs weekly (Friday night,
Chile time) and on dispatch, never on a pull request. Its seed base is
the UTC date, so every run covers new programs; a run with a new
finding uploads the programs and opens that run's issue (label `progen-diff`). On every PR the
light target `test-progen-smoke` keeps the generator from rotting as
the language changes: it must build, regenerate a pinned program byte
for byte (`tools/progen-seed.expected`; refresh with
`tools/progen-smoke.sh --update`), and its programs must build and run
on the C backend.

## Random edits over the caches

`tools/random-edits.py` generates a small package per seed, edits it at random
(a body, a signature, a type, an alias, an impl, a declaration added, removed
or moved, a renamed import, a blank line) and builds it after each edit with
the caches the earlier builds left and without any. The two must agree on exit
code, diagnostics and emitted C, and the cached build must store the modules the
edit wrote and nothing else. It runs on every PR inside `test-user-cache`, under a 40 s
budget (`KAI_RANDOM_EDITS_BUDGET`).

```
tools/random-edits.py --first 1000 --count 400 --budget 480   # a wider sweep
tools/random-edits.py --seed 7 --steps 12 -v                  # one seed, step by step
tools/random-edits.py --cases                                 # tests/random_edits/
```

A failure prints its seed and its edits and keeps the package before and after
the last one. Cut that down and add it as `tests/random_edits/<name>/` with the
fix: a kept package stays the same case when the generator changes.

## A clean exit is not a pass (RC verification)

Three signals that look like evidence and are not, each of which
produced a wrong "this works" verdict on a program that was corrupt:

- **An exit code of 0.** With the cell pool active, a use-after-free
  routinely completes: the freed cell is recycled and the program runs
  to the end. One repro printed `eq=true` and `4`, exit 0. The bytes
  were `e q = t r u e \n 4 \0 \0 \0 \n` — the `len=` prefix
  overwritten with NULs. Whether such a program aborts or prints
  garbage is decided by heap layout, not by whether the bug is there.

- **A balanced RC ledger.** `KAI_TRACE_RC=1` reporting
  `alloc_total == free_total, leaked=0` does not mean each reference
  was released once. An over-release recycles the cell and the counts
  still match. A binder that over-released a borrowed param reported
  `6/6/0` while the list it aliased was already truncated — visible
  only in the value (`list_length` returned 1 on a 3-element list, and
  2 on the other backend).

- **Reading output by eye.** Both cases above were reported as passing
  because the output "looked right" in a terminal.

- **A deterministic selfhost.** `stage2/kaic2` is linked from C that
  this tree's own codegen emitted (the boot takes two hops), so a
  Perceus or emit change also compiles the compiler. `kaic2b.c ==
  kaic2c.c` holds just as well for a compiler that miscompiles itself
  the same way every time: a skip-set change once freed a param inside
  the native lowering and the selfhost stayed byte-identical, while
  native programs printed wrong values. Only running golden-diffed
  fixtures through the built `kaic2`, on both backends, shows it.

What to use instead:

- Compare the **value** against the expected bytes — `diff` against a
  golden, or `od -c` when the difference may be non-printing. A fixture
  whose `.out.expected` is diffed by the harness gets this for free;
  an ad-hoc check at a terminal does not.
- Use **ASAN with `KAI_NO_CELL_POOL`** as the detector. The pool is
  what hides the failure; turning it off is what makes a UAF abort at
  the point of the bug rather than somewhere unrelated later.
- Treat `tools/baselines/rc-leak/` as a **ratchet, not a proof**. It
  catches a count that moves, which is its job; it cannot catch a count
  that was always wrong in a self-cancelling way.

The backend-parity harness above is the strongest detector for this
class precisely because it diffs stdout: a corrupted value that still
exits 0 diverges from the other backend, and the diff fails even
though both exit codes are 0.

## M:N corpus-determinism discipline (issue #1207)

Backend parity asks whether two backends agree. This gate asks a
different question of the same corpus: whether **one** backend agrees
with **itself** when the scheduler is given more than one thread.

Nothing asked it before. The `KAI_THREADS` default was 1, so every
gate in the repo measured the single-threaded scheduler; the M:N
coverage was ~9 hand-authored `mn_*` stress fixtures, none of which
asks whether an ordinary program prints the same thing at N=4 that it
prints at N=1. The consequence was self-referential: shipping the
multi-threaded default was blocked on "no known M:N bug", and the only
thing discovering M:N bugs was the PR raising the default. The blast
radius was never confined to scheduler code either — at
`KAI_THREADS>1` `main` itself becomes a fiber, so allocator and
scheduler paths change for **every** program.

`tools/run-mn-corpus-determinism.sh` walks the same entry-point corpus
as backend parity (shared walk: `tools/lib/corpus.sh`), on the native
backend in a PR and on both in the nightly run. Per fixture it takes the `KAI_THREADS=1` run as the
reference, then runs at each higher thread count and requires the
stdout **and** the exit code to reproduce it.

**Six buckets, never collapsed.** A hang, an empty output, an
exit-code mismatch and a stdout divergence are four different bugs;
merging them into "failed" cost an earlier lane three useless rounds.

| bucket | meaning |
|---|---|
| `ok` | stdout and exit code reproduce the N=1 reference |
| `hang` | the bounded run hit its deadline (124/137) |
| `crash` | exit code differs from the reference (SIGSEGV, trap, abort) |
| `empty` | exit code matched, stdout empty, reference non-empty |
| `diverge` | exit code matched, stdout non-empty, contents differ |
| `reorder` | same lines as the reference, different order, on a fixture that declares its interleaving unspecified |

**`diverge` and `empty` clear two adjudications before they are believed.**
First N=1 self-stability: a fixture whose own N=1 output varies cannot
witness anything about thread count. Then reproduction — the divergence must
reappear on at least one of N further runs at the same thread count. That
second check exists because `Stdout.print` is not line-atomic across
scheduler threads (#1388), so any multi-fiber program can occasionally emit
a torn line; it tears a different fixture every run, and a byte-exact gate
that believed each one would be red at random. A held flake is still
announced loudly, with a CI annotation. `crash` and `hang` clear neither
adjudication: re-running a one-in-many SIGSEGV until it behaves is how a
gate learns to lie.

**Two observation conditions are load-bearing.** stdout goes to a
FILE, never a pipe — a pipe (like a tty) changes the buffering enough
to close the window on a whole family of races. And every run is
bounded via `tools/lib/timeout.sh`, so a wedged scheduler is counted
as a hang instead of being absorbed into the job ceiling, where it
reads as a cancelled run.

**Order-dependence, declared not assumed.** A demo that prints from
two fibers has no specified line *order*: at N=1 the round-robin
scheduler alternates, at N=4 the fibers really run at once. Such a
fixture is listed in `tools/mn-corpus-order-dependent.txt` with a
reason, and the gate then compares the **multiset** of its output
lines instead of the sequence. Every line must still appear exactly
once, so lost work, a duplicated message and a torn line all remain
findings. The file forgives interleaving and nothing else; a fixture
that prints a *result* does not belong in it, and neither does one
that gains or loses a line — that is a real divergence, fixed in the
runtime or by making the fixture's delivery point deterministic, not
declared here. Every entry names an open issue — the declaration is
the bookmark, the issue is the work, and these goldens also break
tier1's own byte-for-byte comparison once `KAI_THREADS` defaults to
ncpu (#1390).

**Known findings ratchet.** `tools/mn-corpus-baseline.txt` holds the
(fixture, backend) pairs that were already broken above one thread
when the gate first walked the corpus, each line naming an open
issue. A pair failing that is not listed fails the gate; the queue
may only shrink. These defects are timing- and platform-dependent —
a pair reproduces on one runner and not another — so the file is the
union over the platforms measured, and a quiet run is not evidence
an entry is fixed.

**What the gate refuses to judge, it names.** Fixtures that fail to
build, fixtures whose N=1 reference does not complete, and fixtures
whose N=1 output varies between runs are each listed by name in the
summary rather than folded into the pass. The walk also checks its own
arithmetic: if it did not reach every fixture on every arm it fails
outright, because a truncated walk otherwise produces a tidy and
entirely false "no findings".

**Where it runs.** `.github/workflows/tier1-mn-corpus.yml`, called from
`tier1-native.yml` on the shared native build and aggregated there as the
required `tier1-mn-corpus` check; always-on
(a path filter would encode the false assumption that the blast radius
is local), sharded per `tools/mn-corpus-shards.txt`. The shard split is
asserted to partition the corpus before any fixture runs — a shard list
that quietly stopped naming a directory would leave the gate green over
a smaller corpus. PR path, and the 4-hourly run on `main`: native
backend, N=4, 2 repeats. Nightly cron and manual dispatch: both
backends, N in {2,4,8}, 3 repeats. A divergence only the C backend shows
is therefore found after the merge, by the nightly run, which opens or
updates a `daily-failure` issue when it fails (`main-full-notify.yml`).
Locally: `make test-mn-corpus` runs both backends; scope it with
`MN_CORPUS_DIRS` and `MN_CORPUS_BACKENDS` while iterating.

## Formatter meaning-preservation discipline (issue #1605)

`kai fmt` had two nets and neither checked the property that matters.
`tests/fmt_fixtures.sh` compares 54 fixtures against goldens — it covers
what somebody thought to write down. `tests/fmt_selfhost.sh` requires
exit 0 and byte-identical idempotency over `stdlib/` + `stage2/compiler/`
— which sounds total but only ever sees **code that already exists in
the repo**. A surface form no repo file happens to use is invisible to
both. Six writer bugs shipped through that gap in a single week
(#1597, #1599, #1600, #1601, #1602, #1603); three of them left the file
**unparseable**, after a rewrite that is in-place, silent, and inherited
by `kai migrate` through the shared writer (`kai migrate` re-emits via
`fmt_program`, so a package with nothing to migrate takes pure damage).

The first run of the property gate found four more the two older nets
could not see, because all four produce output that **parses**: #1606
(a `requires`/`ensures` clause erased from the signature into a body
`assert`, so the compiler stops checking the contract at call sites —
a compile-time error becomes a runtime failure), #1607 (hex and binary
literals re-rendered as decimal: `0xFFFFFFFFFFFFFFFF` comes back as
`-1`), #1608 (`3i` emitted as its `complex.mk` desugar) and #1610 (a
`~r/.../` regex literal emitted as a malformed desugar). The last two
produce files that no longer compile.

The gate then caught the fix for those: #1614 restored the `requires`
clause but emitted it on the signature line ahead of a block body, a
shape the parser rejects, so eleven `examples/refinements/` files went
from failing (c) to failing (b) — #1617. That is the loop working as
intended: the net moves a silent corruption into a loud one, and then
holds the fix to the same standard.

The missing assertion is the central property of a formatter: **`fmt`
preserves meaning**. `tests/fmt_property.sh` (target `test-fmt-property`)
asserts four things per source:

- **(a) exit 0** — fmt does not refuse the file.
- **(b) re-parse** — the output is still valid kaikai. Catches a writer
  emitting an internal encoding (`s#Shape`, `...__list_rest_10_10__`).
- **(c) AST equality** — `parse(fmt(src))` equals `parse(src)` modulo
  source position. Catches output that parses but denotes something
  else.
- **(d) idempotency** — `fmt(fmt(x)) == fmt(x)`.

**The corpus is `examples/**`, and that is the whole point.** It is
~1780 files against the selfhost corpus's 214, and more importantly it
exercises surface the compiler's own sources never use — rest-patterns,
kind-annotated type parameters, record literals delimited in condition
position. That is where the six bugs lived. A run covers ~1620 files;
193 are dropped because the parser rejects them (negative fixtures,
by design). The exception lists are empty; a new failure must either
be fixed or excused against an open, numbered issue.

Cost is four `kaic2` invocations per file, ~18 minutes serial, so the
script fans out over `$(nproc)` workers (`FMT_PROPERTY_JOBS` overrides) —
the work is per-file independent. It runs in three `tier1-part` jobs of
`tier1.yml`, a third of the corpus each, in the scheduled runs of `main` and on
a PR that changes the formatter or the harness (§Jobs that a pull request does
not run). The corpus it checks can still
regress from a stdlib or fixture change; the scheduled run finds that, the PR
does not. Nor does the whole sweep fit one job: it is
one CPU-bound `xargs` fan-out with no serial section, and on a 4-vCPU runner
it took 16–26 minutes for the same corpus depending on the host. So the
parts pass `FMT_PROPERTY_SHARD=1/3` to `3/3`: `FMT_PROPERTY_SHARD=I/N` keeps
the sorted corpus lines whose number is congruent to I mod N — disjoint and
total by construction, with the kept count asserted. Unset, the script sweeps the whole corpus. Note the harness passes
`--path stdlib`: without it most of the corpus fails to resolve its
imports and is silently dropped as unparseable, which costs about a
quarter of the coverage.

The field-types gate (`tools/field-types-gate.sh`) typechecks the same
kind of corpus, one `kaic2` per file, and took about ten minutes on a
CI runner. In tier0 it sat on the critical path after the build, so
it runs as eight parts instead, two on each of four `tier1-part` jobs: part N passes `FIELD_TYPES_SHARD=N/8`,
with the same congruence rule and kept-count assertion.

(c) compares `kaic2 --ast` output with `@line:col` suffixes stripped;
normalising position is mandatory, since reformatting moves every token
and an unnormalised dump would differ for every file. The dumper is
structural and exhaustive over Expr/Pattern/TypeExpr/Decl with no
catch-all arm, but it is a **proxy**, not structural equality on the AST
type, and it drops three slots: the `TyRefine` where-predicate, the
`DDoc` text, and lambda parameter annotations. Comments are not in the
AST at all, so (c) cannot see a comment re-attached to the wrong element
(#1597) except when the move also perturbs structure. **This is why the
property gate does not retire the golden fixtures** — goldens remain the
only net over comment placement and layout, and the two are complements.

Exception lists inside the script are keyed by issue number and waive
**one property for one file**; an excused file must still satisfy the
other three, so an exception cannot mask a total refusal. A file that
stops failing while still listed fails the run as a stale exception —
that is what forces the list to empty instead of rot. **The lists must
reach zero**, exactly like the skip-list in `tests/fmt_selfhost.sh`.

## Tier 1 on `main` — every 4 hours

A PR need not be up to date with `main` to merge, so a run on `main` is the
only check of merged PRs combined. It runs on a timer, not per merge:

| Event | `tier1.yml` and `tier1-native.yml` run |
|---|---|
| `pull_request`, `merge_group` | the PR gate |
| push to `main` | only the builds whose caches PRs restore from `main`; the required-check jobs are skipped |
| schedule (every 4 hours) | the whole suite, or nothing when `main` differs only in docs from the last green scheduled or dispatched run |
| `workflow_dispatch` | the whole suite |

`tools/ci-run-scope.sh` takes that decision in each workflow's `changes`
job. A scheduled run that fails or times out opens or updates a
`daily-failure` issue (`main-full-notify.yml`), as does a scheduled run of
`tier1-mn-corpus`, `prune-differential` or `rc-native-census`. A commit on `main` is
therefore untested as a combination until the next scheduled run; dispatch
both workflows to check one at once, such as before a release.

The c-modular self-host cache PRs restore from `main` is saved by the full
runs, not by pushes.

### Jobs that a pull request does not run

These do not block a merge, so they run on `main`. A pull request that touches
the compiler, the runtime or the stdlib does not start them; one that changes a
job's own files does.

| Job | Runs on `main` | A pull request runs it when it changes |
|---|---|---|
| `tier1-wasm` (`tier1.yml`) | every 4 hours | `stage2/wasi/`, `stage2/web/`, `examples/wasi/`, `examples/web*`, `tools/kai/cli_{wasi,wasm}.kai`, its harness and baselines, the workflow |
| `tier1-web` (`tier1.yml`) | every 4 hours | `stage2/web/`, `examples/web*`, `tools/kai/cli_wasm.kai`, its harness, the workflow |
| `tier1-part (fmt-property-N)` (`tier1.yml`) | every 4 hours | `stage2/compiler/fmt*.kai`, `tests/fmt_property.sh`, `examples/fmt/`, the workflow |
| `tier1-part (check-threads)` (`tier1.yml`) | every 4 hours | `tools/check-threads-gate.sh`, `examples/check_threads/`, the workflow |
| `tier1-gcc15` (`tier1.yml`) | every 4 hours | `tools/test-musttail-gcc.sh`, the workflow |
| `tier1-asan (a)`, the demos under ASAN (`tier1.yml`) | every 4 hours | `demos/`, the workflow |
| `native-wasm` (`tier1-native.yml`) | every 4 hours | as `tier1-wasm`, with its own baselines and `tools/gen-runtime-bc.sh` |
| `linux-aarch64`, `tarball`, `install` (`linux-aarch64.yml`) | daily | `scripts/build-release.sh`, `install.sh`, `tools/ci-install-toolchain.sh`, the workflow |
| `prune-differential` (`prune-differential.yml`) | daily | its scripts and skip list, the workflow |
| `cost-ab-release`, `cost-ab-release-base` (`daily.yml`) | daily | never |
| `run-speed` (`daily.yml`) | daily | never |

A red scheduled run opens or updates a `daily-failure` issue, and any commit
since the last green one may be the cause. To check a branch before it merges,
dispatch the workflow on it: `gh workflow run linux-aarch64.yml --ref <branch>`.

## Tier 2 — `make daily` (end of day / cron)

Runs once a day on `main` HEAD, not on each PR. Its shards run with
`TIER1_LIGHT_OPT=-O2`, so the emitted C of every light fixture and of the
`tests/stdlib` blocks still goes through the optimiser once a day.

```
make tier1
make daily-tail           # C selfhost + stress fixtures + coverage probe
                          # + BinSerialize budget + large-package test cost
                          # + copy policies
make test-edit-cost       # native: needs a kaic2 built with KAI_LLVM=1
```

`make daily` runs the three in series, locally. In CI
(`.github/workflows/daily.yml`) one job builds `kaic2` and publishes it,
then parallel jobs split the work: the `tier1-shard-N` targets,
`tier1-unsharded` (the `tier1` phases no shard runs, among them the
Perceus RC leak ledger, which on a PR rides the tier0 job) and
`daily-tail`, which also runs every fixture with no copies of generic
functions, the default and every copy (`tools/copy-policies.py`; a PR runs
a sample, `test-copy-policies`). `edit-cost` builds a native `kaic2` of its
own and runs `test-edit-cost` on it. The union is `make daily`. `cost-ab-release` compares the
compile cost with the release `benchmarks/BASE` names. A closing `daily`
job fails unless every part, `edit-cost` and that comparison succeeded, and opens the
`daily-failure` issue.

If Tier 2 fails, **`main` is not broken** — Tier 1 already gated every
PR. Tier 2 produces a diagnostic that opens a lane the next morning.
Velocity is preserved.

The 3-level gate's "Level 3 programa no contemplado" maps onto Tier 2:
fixtures that were not anticipated when a feature shipped, exercised
nightly to surface latent regressions.

## Stress fixtures

Stress fixtures live beside the features they exercise, mostly under
`examples/effects/`. They cover patterns that the per-feature suite
does not exercise but that real programs hit, for example:

- **Polymorphic flow-through**: `m4c_flow_through.kai`
  (`fn f[a](x) = g(x)` chain that exercises body type substitution).
- **Negative regressions**: `m8_fiber_discard.kai`, `interp_recursive_walk.kai`
  (each documents a closed regression with an executable repro that
  panics if the fix regresses).

A stress fixture is graduated to Tier 1 once its bug is fixed and the
fixture stops being aspirational.

## Coverage probe

A script under `tools/coverage-probe.sh` that walks every `## ` heading
in the runtime / language design docs (`docs/effects.md`, `docs/
structured-concurrency.md`, `docs/actors.md`, `docs/fibers-impl.md`,
`docs/effects-impl.md`, `docs/effects-stdlib.md`) and matches each
heading against `examples/effects/*.kai` looking for a fixture whose
prefix or comment names the section. Headings without a fixture are
reported as **coverage gaps**.

This is preventive: when a doc grows a new section but no fixture
follows, the probe catches it before someone hits the bug at runtime.
A heading is allowed to lack a fixture only if it explicitly carries
`<!-- coverage: skip -->` (e.g. design discussion, not a feature).

## RC budget probe

`make test-rc-budget` (`tools/rc-budget-gate.sh`, tier0) runs the shapes
under `tools/rc-budget/` with `KAI_TRACE_RC=1 KAI_THREADS=1` and compares
the incref/decref counts they execute against
`tools/rc-budget-baseline.txt` (C backend; `RC_BUDGET_BACKEND=<b>` reads
`tools/rc-budget-baseline-<b>.txt`). The leak gate
asks whether every allocation came back; this one asks at what cost, so
a pass that plants a redundant dup/drop pair fails here while the ledger
stays balanced.

## Cadence summary

| Tier | When it runs | Owner | Gate |
|---|---|---|---|
| 0 | Before a commit, locally; on every PR in CI | The committing agent / human | Local feedback; red in CI blocks the merge |
| 1 | Every PR, in CI | The lane that owns the PR | Merge blocked |
| 1 on `main` | Every 4 hours when `main` moved, in CI | The maintainer | Issue opened |
| 2 | Daily cron on `main` | The maintainer | Diagnostic opens a lane next AM |
| (Pre-release) | `tier1` and `tier1-native` green on the commit to tag | Release captain | Release blocked |

**A release needs `tier1` and `tier1-native` green on the commit to tag.** The
release workflow builds the three platforms before it publishes anything. The
scheduled runs are not waited for: one that fails later opens its issue, and the
fix goes out in the next version.

## What this document is NOT

- Not a CI configuration. The cadences above are the contract; the
  workflows under `.github/workflows/` implement them, and
  `docs/ci-time-analysis.md` describes their structure.
- Not a list of all `make` targets — only the ones that map to a
  tier.
- Not an excuse to merge past a red or skipped check because "the
  change is small". The R2 / R3 regressions were each a 30-line diff;
  both passed Tier 0 and broke Tier 1, which had not run.
