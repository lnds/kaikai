# kaikai

A functional language with static typing, LLVM native compilation, algebraic effects as a first-class primitive, and Elixir-style pipelines. Full design lives in `docs/design.md`.

## Project language

- Commit messages, PR titles/bodies, and all documentation are **English only** — no Spanish loanwords, even when the briefing is in Spanish.
- Conversation with the user (Spanish) is not documentation and does not appear in the repo.

## kaikai syntax — `kai info` is authoritative

Before claiming a kaikai surface form exists in conversation, code suggestions, or examples, run `kai info <topic>`. `kai info` with no args lists the topics; `kai info syntax` is the one-page cheat sheet of every form kaikai actually has, including an explicit **NOT IN KAIKAI** section listing the false-friends that look plausible but do not exist (operator sections, `\x -> body`, list comprehensions, `do { }`, `throw/catch`, `return` statements, etc.). LLM agents in particular extrapolate from Haskell/Python/JS when uncertain — `kai info` is the cheap, always-correct way to check before writing. `kai info <topic> --json` returns the same content as structured JSON for programmatic consumption.

Use `kai info` as your first source of truth, ahead of any prior memory or guess:

- **Before writing a `.kai` snippet** to demonstrate something — check `kai info syntax` and the relevant per-topic page (`kai info effects`, `kai info match`, `kai info protocols`, `kai info units`, `kai info pipes`, etc.). The check costs one shell call; a wrong snippet costs a parser-error round-trip plus credibility.
- **Before adding a new arm** to a kaikai-AST consumer (a typer pass, a codegen path, a formatter helper) — check the corresponding `kai info` topic to confirm the surface syntax you are reproducing, AND read the AST type definition in `stage2/compiler/ast.kai` for the slot order. Past slip: implementing `DDerive` printer with `#derive(P)` because that was the legacy syntax (issue #608 removed it); the only accepted spelling is `#[derive(P)]`, and `kai info syntax` says so on a single line.
- **When the user uses a kaikai keyword you have not seen recently** (e.g. `where`, `default {}`, `axiom`, `extern "C"`, `unit`, `Measure`, `variants[t]()`) — re-read the relevant topic instead of relying on stale memory. Topics drift toward correctness faster than agent memory does.

The reference pages live at `docs/info/*.md` and travel with the binary (dev checkout reads from there; installed tarball ships `share/kaikai/info/`).

## Cross-cutting principles

Three tiers; the higher tier wins on conflict.

### Tier 1 — Load-bearing

1. **Safe at compile time.** Memory-safe by default; `Option[t]` instead of null; effects visible in row types (catalog in `docs/effects-stdlib.md`); explicit runtime escapes (`panic`, `?`, `todo!`, `axiom`, FFI) are audited, not incidental. `Array[t]` writes ride the `Mutable` effect per `docs/effects-stdlib.md` §`Mutable` on the observable-effects discipline (issue #251 + #252): observable mutations require `Mutable`, locally-constructed Arrays mask it.
2. **Runtime-efficient.** Generics monomorphised; mandatory TCO; primitives unboxed inside fibers; effects compile to one-shot continuations as the zero-cost default.
3. **Fast compilation.** Single-pass parse, LL(1) with minor bookkeeping; HM extended with effect rows, decidable; **no Haskell-style type-class resolution** (no HKT, no constraint propagation, no functional dependencies, no type families). Single-dispatch protocols Go/Clojure/Elixir-style — `O(1)` impl-table lookup — are permitted (`docs/protocols.md`). Pipeline `lex → parse → resolve → infer → monomorph → perceus → lower`, dumpable between any two passes.
4. **Stability without stagnation** (Rust-inspired, [2014 manifesto](https://blog.rust-lang.org/2014/10/30/Stability/)). Upgrades between kaikai versions never break user code without a migration path. We iterate fast on internals — runtime, codegen, RC discipline, cache layers, typer refactors — but the surface a user wrote against is preserved across versions within the same **edition**. Breaking changes to the language surface require an **edition bump** (Tongariki → Hanga Roa → Orongo, geographic Rapa Nui names), which is a deliberate public commitment, not an incidental side effect of a refactor lane. Editions are tracked in the `EDITION` file at repo root, surfaced in `kai --version`, and documented in `docs/editions.md`. The lesson load-bearing here: **we owe users that they never dread upgrading kaikai**.

### Tier 2 — Aspirational (Tier 1 wins ties)

5. **Structured compiler output.** Diagnostics + queries come as stable JSON alongside human text. Typed holes + `--holes-json` are the prototype. **Not** "one canonical form per construct" — the language has intentional redundancies (`=` vs `{}` bodies, `|>` vs `|`, multiple lambda forms); the rule is *few forms, each with clear intent*.
6. **Approachable core, novel where it pays off.** Day-to-day syntax (declarations, `let`, `if`, `match`, pipes, patterns) stays close to Python/JS/Elixir. Advanced surface — effects, handlers, nursery, fibers, holes — is novel on purpose.
7. **Few visible concepts, layered.** ~10 concepts for basic code; advanced features stack on top.

### Tier 3 — Strategic bet

8. **LLM authorability.** Bet that typed holes + structured JSON + stable rules let LLMs author kaikai despite weak prior exposure. Acceptance: an LLM with JSON access completes the top 80% of typical functions within one round of compilation.

### Tie-breakers

- Safety beats ergonomics.
- Fast compilation beats generality.
- Runtime efficiency beats expressive novelty.
- Approachability beats one-canonical-form.
- LLM-friendliness is not a veto: a feature good for LLMs but bad for humans does not ship.

### Not principles (do not cite)

- *One canonical form per construct* — already violated four times deliberately; see #5.
- *Never surprise a Python programmer* — effects surprise them, by design.
- *Zero-cost abstractions* — effects, fibers, RC have small but non-zero costs.
- *Full backward compatibility forever* — within an edition, yes (per #4 stability). Across editions, breaking changes are allowed but require opt-in. Pre-1.0 we still ship `feat:` / `fix:` rapidly; the protection is at the edition boundary, not at every minor version.

## Baseline architecture

- **Backend**: LLVM directly (stage 2). Stages 0–1 emit portable C.
- **Memory**: Perceus (compile-time-optimised RC, Koka-style) inside each fiber + isolated fibers BEAM-style (private heap, messages copied). No borrow checker.
- **Effects**: hybrid dispatch (Effekt-style) + inference. Capability passing for user / value-transportable effects (evidence travels with the call; named instances `with Eff as a` are first-class capability values, §6); per-fiber O(1) slots for the fiber-local builtins (`Cancel`/`Link`/`Monitor`/`Spawn`/`Actor`, must not cross a `spawn`; a clause dispatching on a stack segment walks only that segment's own handlers) and a bounded runtime lookup for `Ffi`; by-id for `var`/State/Reader cells. NOT "by-name walk deleted" — the walk is bounded, not gone (`docs/dispatch-honesty-targets.md`). Inferred in local bodies; mandatory annotation in public signatures. Three pinned docs: `docs/effects.md` (semantics), `docs/effects-stdlib.md` (catalog + defaults), `docs/effects-impl.md` (CPS + runtime). Sugars in `docs/syntax-sugars.md`.
- **Concurrency**: fibers and actors live inside the effect system. `spawn/await/select/cancel` are ops of `Spawn` (`docs/structured-concurrency.md`); `send/receive/self` are ops of `Actor[msg]` (`docs/actors.md`); `Cancel` is a separate cooperative-cancellation effect.
- **FFI**: crosses to C via the `Ffi` capability. `extern "C" fn name(args) : T`.
- **Tooling**: single `kai` binary (`build`/`run`/`test`/`fmt`/`lsp`/`doc`). REPL is permanently out of scope — see `docs/decisions/repl-removal-2026-05-09.md`.
- **Tests**: builtin syntax (`test "..." { ... }` + `assert`), via `kai test`.

## Three-stage bootstrap

- **Stage 0** — minimal C compiler, zero deps. Compiles kaikai-minimal → portable C.
- **Stage 1** — intermediate compiler in kaikai-minimal. **Frozen**: it compiles kaikai-minimal, and no longer carries the obligation to compile what stage 2 writes.
- **Stage 2** — definitive compiler in full kaikai, direct LLVM backend, self-hosted (`docs/stage2-design.md`).

**Stage 2 is built by the previous compiler, Rust/Go-style.** `KAIC_BOOT` is kaikai's `GOROOT_BOOTSTRAP`: it resolves to the previous release's tarball, and the default is `release`. That is what frees stage 2 to use the language it implements — while stage 1 compiled it on every build, the compiler was capped at the kaikai-minimal subset.

The rescue path from a bare `cc` is the **frozen seed**: a `stage2.c` emitted by a release and pinned in a `bootstrap-seed-v*` tag, alongside the `runtime.h` it pairs with (OCaml's `boot/ocamlc` model). Each release boots from the newest seed and freezes the next one. Bootstrap from any machine with `cc`:

```sh
make kaic2 KAIC_BOOT=seed          # add KAI_LLVM=1 where libLLVM is available
```

That picks the newest seed at or below `VERSION`, compiles it against its own `runtime.h`, and takes both hops. Reach for the seed's files by hand only when debugging the seed itself — and then keep the build out of the seed's directory, because `#include "runtime.h"` resolves next to the `.c` and would shadow this tree's runtime with the frozen one.

Stage 0 and stage 1 are frozen, never deleted: GHC is the cautionary tale, having abandoned its C bootstrap and become unbuildable without a prior GHC.

## Build system — read before running the compiler or touching a Makefile

Full map in **`docs/build-system.md`** (Makefile structure, the bundle, bootstrap chain, verification targets, parity harness, traps). The two rules that prevent the recurring time-sinks:

- **To run/build kaikai code, use `./bin/kai run <file.kai>` / `./bin/kai build <file.kai> -o <out>`.** The wrapper resolves stdlib (`--path`), the backend, and the `cc`/link step. Do NOT call `kaic2` raw, pass `--path ../stdlib` yourself, or reconstruct a `cc … -I ../stage0` line from Makefile recipes.
- **To rebuild the compiler after editing `stage2/compiler/*.kai`, run `make kaic2-fast`** from the repo root: it uses the `kaic2` in place, one hop, and recompiles only the modules that changed. `make kaic2` (the two-hop bootstrap from the previous release) is for the first `kaic2` of a fresh tree and for `make KAI_LLVM=1 kaic2` (native); CI runs the bootstrap, so a lane does not repeat it per edit. On macOS with Homebrew LLVM, `llvm-config` is not on a non-interactive PATH: build native with `PATH="/opt/homebrew/opt/llvm/bin:$PATH" LIBRARY_PATH="/opt/homebrew/lib" make KAI_LLVM=1 kaic2` (without `LIBRARY_PATH` the link fails on `-lzstd`). The root Makefile is a thin façade delegating to `stage0/1/2` via `$(MAKE) -C`; the compiler's own targets, hundreds of them, live in `stage2/Makefile` (`make -C stage2 <target>`). **`stage2/main.kai` is a short stub, not the compiler** — the compiler is the hundreds of `compiler/*.kai` modules it reaches through `import compiler.driver`. Both kaic1 and kaic2 resolve imports; compilation order comes from the import graph, so a new module only needs its own `import` lines — there is no ordered source list to update.

## Testing discipline

Three tiers, three cadences. Spec in `docs/testing-tiers.md`; CI structure in `docs/ci-time-analysis.md`. Each PR builds the compiler twice: `tier1.yml` builds the C `kaic2` once and hosts every job that consumes it (tier0, the tier1 shards, the always-reporting `tier1-tsan`, the path-gated `tier1-asan`), with `fast-gates` (the no-compiler audits) riding its `selfhost-fixed-point` job; `tier1-native.yml` builds the native `kaic2` once and hosts its shards plus the `tier1-mn-corpus` gate and the path-gated `rc-detector` (whose jobs live in `tier1-mn-corpus.yml` and `rc-detector.yml`, called with the shared artifact; both also run a nightly cron that builds its own). The REQUIRED checks are the six jobs `tier1` (which also requires `fast-gates`), `tier1-native`, `tier1-tsan`, `tier1-mn-corpus`, `tier1-macos-mn` (path-gated: it reports success on a PR outside its paths) and `cost-ab` (fails when self-compile or the empty program is up by more than 1 %; skipped on a PR that does not touch the compiler). Two jobs compare with the fixed release `benchmarks/BASE` names, so small losses do not add up: `bench-ab` (what the programs of `benchmarks/` cost, on PRs through `tier1-native`; `docs/build-system.md` §`tools/bench-ab.py`) and `cost-ab-release` (compile cost, once a day in `daily.yml`). `tier1-wasm`, `tier1-web`, `native-wasm`, `linux-aarch64` with its `tarball`, and `prune-differential` run in the scheduled runs of `main`; a PR runs one only when it changes that job's own files, and touching the compiler or the runtime is not a reason (`docs/testing-tiers.md` §Jobs that a pull request does not run). `daily.yml` and `release.yml` are cron/release, and `llvm-prebuilt.yml` publishes the prebuilt static libLLVM the release fetches. `rc-native-census.yml` is a daily cron sweeping the full golden corpus on the native backend under ASAN + no-cell-pool (`tools/rc-native-census.sh`).

- **Tier 0** — pre-commit fast sanity (~30–60 s): `make tier0`. Run before each commit when iterating on compiler code; CI catches what local skips miss.
- **Tier 1** — gated by CI on every PR: the `tier1` workflow shards `make tier0 && make tier1` across parallel runners; `tier1-native` gates the default native backend (build + self-host gate + ~650-fixture parity corpus across three shards); `tier1-tsan` (M:N data races) and `tier1-mn-corpus` (whole corpus at `KAI_THREADS>1`, native backend; the nightly run adds the C one) run on every PR. **CI green on all six required checks is the merge gate.** Optional locally for faster feedback (~2–4 min on mac). On `main` a push runs only the cache builds; `tier1` and `tier1-native` run in full every 4 hours when `main` moved, and on dispatch (`docs/testing-tiers.md`).
- **Tier 1-ASAN** — path-gated CI on PRs touching `stage0/**`, `stage1/compiler.kai`, `stage2/compiler/**`, `stage2/runtime.h`, `stage2/runtime/**`, `stage2/Makefile`, `stdlib/**`, `examples/effects/**`, or `examples/perceus/**`. Catches non-portable fixes that pass on macOS but fail on Linux (note: Linux ASAN runs LeakSanitizer; macOS does not — a leak-clean local run on mac proves nothing about the CI leak check). `tier1-macos-mn` (mac M:N determinism) and `rc-detector` (RC ledger, also daily cron) gate their own path sets similarly. Artifacts do not cross workflows: a new job that needs `kaic2` belongs in the workflow that builds it, behind `needs:`.
- **Tier 2** — `make daily`: maintainer / cron only, ~10–20 min. Tier 1 + stress + coverage probe + RC budget. Failures are diagnostics, not blockers — `main` already gated by Tier 1.
- **Doc-only changes** (diff confined to `docs/`, root `*.md`, `LICENSE`) skip the tiers locally AND in CI, except `doc-blocks`: every PR, doc-only included, runs `make test-doc-blocks` (`tools/test-doc-blocks.sh`), which builds, parses or expects the rejection of every fenced kaikai block in tracked Markdown as its fence tag says (`kaikai`, `kaikai-snippet`, `kaikai-neg`, `kaikai-fragment`, `kaikai-minimal`; a ```` ```kai ```` or untagged kaikai fence fails). A doc pushed straight to main is checked after the fact by `doc-blocks-main.yml`, which opens a `doc-blocks-failure` issue when it fails. Pushes to main skip via `paths-ignore`, which also covers `VERSION`/`.cz.toml` bump commits. Code paths (`stage*/`, `stdlib/`, `examples/`, `demos/`, `.github/`, `Makefile`, build scripts) always trigger tiers.

## Code-quality bar — C at least, cohesive files up to 1000 lines

**Every new file a lane authors scores `km score` C or better (the default model of the kimun version pinned in CI); below C does not land. Reaching A is not a goal.** This is the *differential* standard: it applies to code the lane writes from scratch, not to pre-existing files it merely edits. The existing F monoliths (`stage2/compiler/infer.kai`, `emit_c.kai`, `cache.kai`) are debt being paid down, NOT the baseline — never calibrate a new file's acceptable quality against them. "We're already at F" is never a reason to relax; new code is debt-free and has no excuse.
Concrete gate, measured with `km` on each file the lane adds (cross-check `km score` with `km cogcom`):

- **`km score`: C or better.** Never split a cohesive file to raise its grade: `km`'s Halstead term grows with file size, so chasing A forces ~300-line files.
- **File size: 1000 lines hard cap, grouped by cohesion.** No small-file target: prefer a few cohesive modules over many small ones. A file nearing the cap is split *before* it grows, along a cohesive seam.
- **Cognitive complexity (`km cogcom`): average < 5/fn, max < 25/fn.** A high number is a *design smell* — usually logic that belongs in a shared/earlier layer leaked into a leaf — fix the design, don't accept the cost.
- **No new duplicate groups** (`km dups`) the lane authored.

Binary, like CI-green and selfhost byte-id: a lane that ships a sub-C file does not close until it is split or simplified. Editing an existing F file does not *raise* its grade obligation (that's separate refactor work), but it must not *lower* it either — don't grow a monolith.

## Lane discipline

- **One worktree fixes one thing.** If you find a bug outside your lane, open a GitHub Issue with repro + hypothesis (label `regression` plus topic labels: `runtime`, `compiler`, `perceus`, `typer`, `stdlib`, `unboxing`, `refinements`). Do not fix it inline.
- **Working tree clean at every commit** — no uncommitted leftovers, no stashes tied to other lanes.
- **Regression-fixture discipline.** Every fix lane adds at least one fixture exercising the bug shape, in the closest `examples/<dir>`; a directory with a `FIXTURES` manifest runs it in CI with no list to edit (`docs/build-system.md` §Adding a test target). A bespoke target is one row in `stage2/test-registry.txt`. Precedents: `examples/effects/` (effect-shaped), `examples/perceus/` (RC), `examples/sugars/` (sugar desugar). Negative fixtures get `.err.expected` goldens; positive fixtures get `.out.expected`. A check on what a stdlib function returns is a `test` block in `tests/stdlib/<module>_test.kai`, not a golden program (`docs/testing-tiers.md` §Stdlib tests). The closing PR must name the new fixture(s).
- **Lane owns its PR and its CI end-to-end, until green + merged.** Worktree-spawned agents (e.g. via `/wt-claude`) push the lane branch, open a PR via `gh pr create`, and run `gh pr merge <N> --auto --squash` right after — GitHub merges the moment CI passes, no integrator hand-merge. This is a standing exception to the global "do not push without explicit ask" rule. **The lane is responsible for getting its own CI to green and its PR merged — it does not hand a red or behind PR back to the integrator.** If CI goes red, the lane diagnoses and fixes on the same branch and pushes again (force-push is fine for unreviewed lane branches). Main does not require a PR to be up to date, so a PR that is merely behind `main` merges as it is: the lane does not rebase it, because each rebase restarts its CI. The lane rebases only when the PR conflicts with `main` or when its red is caused by the base. The lane keeps doing this — fix red, rebase on conflict — until its CI closes green and the PR merges. The integrator MONITORS and may diagnose/guide, but the closing-the-loop work (green CI + merge) is the lane's, not the integrator's.
- **Pending work lives in GitHub Issues.** Tracking docs were retired in PR #99; do not recreate them.
- **No separate retro files.** Do NOT write `docs/lane-experience-*.md` retros. The PR body is the record: what was done, problems hit, and clear follow-ups — each follow-up as an open GitHub issue linked by number. Keep it tight; no scope-vs-plan essays, no cost estimates, no narrative. (The existing `docs/lane-experience-*.md` files stay as historical bitácora — see *Primary docs vs. lane bitácora* below — but no new ones are created.)

## Comments — brief, timeless, or absent

Comments drift: nobody updates them when the code changes, and they end up lying (a comment says "0x not supported" when the lexer supports it; "chunked not implemented" when `dechunk_body` is wired). A lying comment is worse than none. Seniors comment little. The default is **fewer**.

- **If the code is clear, write no comment.** A comment that paraphrases the code is noise and debt.
- **Brief.** One line where possible. Not paragraphs narrating every decision.
- **Timeless.** No contingent references in code comments: no issue/PR/ticket numbers, no lane names, no dates, no "v1 status / shipped in #N / lands when… / deferred". That history lives in git and issues, not in the source. A comment must still be true a year from now untouched.
- **Document invariants and traps, not narrative.** A non-obvious invariant, a trap that bites, a subtle reason something is NOT done the obvious way — yes. The file's history, spec citations by section — no.
- **When editing code, reduce existing comments** that violate this rather than add more. If a comment and the code contradict, the code wins: fix or delete the comment.

**The one mandatory exception: every `pub` symbol carries a `#[doc]`.** That is API documentation for users, not an internal comment, and it is required (see Doc discipline below — `#[doc]` first line is a one-sentence synopsis). The "fewer comments" rule governs internal `#` comments and over-long `#[doc]` bodies; it never licenses dropping a `pub` `#[doc]`. Keep the `#[doc]` synopsis itself brief and timeless too — no issue numbers, no "v1", no narrative.

## Doc discipline

Catalog docs (`docs/stdlib-roadmap.md`, `docs/stdlib-layout.md`, `docs/effects-stdlib.md`, `docs/roadmap.md`) drift away from reality unless lanes update them at close. Issue #367 catalogued the last round of drift; this section exists to prevent the next round.

The closing PR for any feature lane MUST update:

- `docs/stdlib-layout.md` catalog entry — flip the operation's marker from `(planned: #N)` to `(shipped)`.
- `docs/stdlib-roadmap.md` *Current inventory* table — cite the closing PR number on the affected row.
- Any aspirational sentence in `docs/effects-stdlib.md` that the lane has now made factual — drop or trim the v1-status sidebar.
- The closing GitHub issue body if it lists out-of-scope work that the lane in fact covered.

Two further rules:

- **Issue numbers in roadmaps must verify.** Before citing `#N` in `docs/roadmap.md` (or any other doc), run `gh issue view N --json title` and confirm the title matches the citation context. Ghost references (#92, #120 in the pre-#367 Hanga Roa text) waste downstream readers' time.
- **Aspirational text gets a v1-status sidebar.** When a doc describes runtime behaviour that has not yet shipped (reactor, suspend, scheduler), pin a `> **v1 status (YYYY-MM-DD):** …` callout next to the aspirational paragraph stating what actually runs today and which lane closes the gap. The sidebar comes off when the lane closes.
- **Stdlib `pub` symbols carry `#[doc]`, not `#` headers.** Since #681 Phase 1 (PR #768) the canonical documentation form for stdlib is the `#[doc("...")]` / `#[doc("""...""")]` attribute — see `kai info syntax` §Attributes. Every NEW `pub` symbol a stdlib lane adds (`fn`, `type`, `effect`, `protocol`, `const`) MUST carry a `#[doc]` whose first line is a one-sentence synopsis (body is CommonMark); every NEW stdlib module gets a file-top `#[doc]` module doc. Plain `#` comments stay only for section dividers, inline body notes, and `priv` helpers — never as the doc of a `pub` declaration. A lane that branches a stdlib file from before the migration must not reintroduce `#`-header docs (the drift #770 hit). Coverage across the *existing* stdlib is not yet complete (audit tracked in #774); new code has no excuse — this is part of the quality bar, like `km score`.

Without this discipline, doc → reality drift recurs and downstream analysis (Linus / Eric strategic consults, new-contributor onboarding, agent prompts) draws wrong conclusions because the catalog lies. The audit triggered by #367 was launched after a strategic consultation reached a wrong recommendation because Phase 2 was documented as "not landed" while M1+M2+M3 were live in `stdlib/`.

### Primary docs vs. lane bitácora — what's authoritative

When reasoning about *current state* of the language, runtime, or stdlib, the **primary** sources are:

- `docs/design.md`, `docs/effects.md`, `docs/effects-stdlib.md`, `docs/effects-impl.md`, `docs/protocols.md`, `docs/structured-concurrency.md`, `docs/actors.md` — language semantics.
- `docs/fibers-honesty-targets.md`, `docs/perceus-honesty-targets.md`, `docs/dispatch-honesty-targets.md` — what's shipped vs. deferred per honesty tier.
- `docs/stdlib-layout.md`, `docs/stdlib-roadmap.md` — current inventory.
- `docs/roadmap.md` — milestone state.

The **secondary / historical** sources are the lane retrospectives and audits:

- `docs/lane-experience-*.md` (hundreds of files) — per-lane retros: what was attempted, what reworked, what got proposed and didn't ship, what surprised the lane.
- `docs/lane-audit-*.md`, `docs/*-phase0-audit.md`, `docs/*-followups.md` — point-in-time audits, often pessimistic about features that have since shipped.
- `docs/lane-experience-*-disclaimer-sweep.md` — the sweeps that aligned other docs to reality.

These are **bitácora**: project diary, retrospective, work log. Use them for **meta-analysis** ("did this feature need rework?", "what was the original scope?", "what did the lane discover?") — **not** as source of truth for current behavior.

Common failure mode an agent should avoid:

- Reading a 4-week-old `lane-experience-X.md` that says "Phase Y not landed" and reporting Phase Y as missing, when the primary docs (catalog + honesty targets) show Phase Y shipped two weeks ago.
- Citing an audit doc's pessimistic finding ("RC is fictional") as if it described today's runtime, when the closing lane already shipped the fix.

Rule: when a lane retro / audit and a primary doc disagree, the primary doc wins. Lane retros may be stale; primary docs are the lane-close discipline's responsibility to keep current.

## Commit messages — Conventional Commits

`<type>(<scope>)?: <subject>`. Type drives changelog placement and version bump:

- `feat` → CHANGELOG "Added", MINOR bump (pre-1.0).
- `fix` → "Fixed", PATCH.
- `perf` / `refactor` → "Changed", PATCH.
- `docs`, `chore`, `ci`, `test`, `build` → excluded from changelog, no bump.

Domain areas (`typer`, `runtime`, `perceus`, `emit`, `tco`, `stdlib`, `demos`, `fmt`, `unbox`, `sigharness`, …) are **scopes**, not types: `fix(typer): correct row inference`, never `typer: correct row inference`. The legacy bare-domain-prefix style is invisible to cz.

**Breaking changes**: `feat(typer)!: drop X` plus `BREAKING CHANGE: <why>` footer. cz reads the footer to bump MINOR (pre-1.0) or MAJOR (post-1.0).

## VERSION + CHANGELOG (agent side)

Do **NOT** touch `CHANGELOG.md` or `VERSION`. Both are regenerated by `cz bump` at release time from commit messages.

## Integrator workflow (post-CI)

**Pull before inspecting.** The integrator session (the one launching lanes) drifts behind `origin/main` as each lane merges its PR. Reading the stale local working tree to judge whether a feature landed produces false alarms ("nursery still `= body()`", "`kai lint` missing", "the walk is still live") when the merge is actually in origin. Before inspecting code or judging the state of anything a lane may have touched, run `git fetch origin && git pull --ff-only origin main` first. If `git rev-parse HEAD` ≠ `git rev-parse origin/main`, the local view is stale — pull (or read `git show origin/main:<file>`) before asserting anything is missing/half-done/broken.

Before `cz bump`, the last scheduled runs must be green on the same compiler, runtime and stdlib (`docs/testing-tiers.md` §Cadence summary). Once tier1 is green:

```sh
gh pr merge <N> --merge --subject "..." --body "..."
git pull --ff-only origin main
cz changelog --dry-run | head -40    # eyeball the section
cz bump --yes                         # writes VERSION + CHANGELOG.md + tag
git push origin main --follow-tags
```

cz reads `.cz.toml` (`change_type_map = { feat = "Added", fix = "Fixed", … }`, `major_version_zero = true`), walks commits since the most recent `v$version` tag, and bumps the version mechanically from commit types. `cz bump --files-only` writes the diff without committing if a hand-written narrative is wanted on top.

## Coverage + honesty

- **Coverage probe ratchet**: `tools/coverage-baseline.txt` is the current allowed gap count. New gaps fail the probe; closed gaps bump the baseline down. Add `<!-- coverage: skip -->` only for non-testable concerns (design rationale, references), not for forgotten fixtures.
- **Honesty targets**: runtime changes affecting fibers or Perceus update the relevant tier in `docs/fibers-honesty-targets.md` or `docs/perceus-honesty-targets.md`.

## Working discipline (speed)

- **Think before acting; don't over-complicate.** Pick the direct path, do it, move on. No analysis spirals on simple tasks.
- **Use what's already in context.** Don't re-run commands for facts you already have (branch states, commit logs, file contents read this session). Re-running known state is wasted time.
- **Commands must be direct and fast.** One command that answers the question, not a chain of exploratory probes. For git state: a single `git log`/`git branch`/`git status` answers it — don't bisect what one command shows.
- **Simple things stay simple.** Resolving commits in a log, checking a branch, confirming a merge — these are one-command answers, not investigations.

## Things to avoid

- **Do not go back to Go** for the compiler. The prior Go frontend was discarded on purpose.
- **Do not introduce a Rust-style borrow checker.** Perceus + fibers resolves memory at compile time without cognitive cost.
- **Do not add forms whose intent overlaps an existing one.** Two function bodies (short vs block) is fine; two pipes (apply vs map) is fine; a third way to do the same thing with no new intent is not.
- **Do not add dependencies to stage 0.** It must build on any system with an ANSI `cc`.
- **Do not design against post-MVP targets other than WebAssembly and Windows.** WebAssembly is in scope: the browser target follows `docs/wasm-target-plan.md` (phase 1 through the C backend; the native backend is phase 4). Windows 11 and later (x86_64 and ARM64) is in scope as a native port on the llvm-mingw toolchain — no Cosmopolitan/APE layer; the plan is #3633. New runtime and tooling code keeps the OS surface behind a per-area seam rather than assuming POSIX.
- **Do not cite retired principles** in design arguments (see *Not principles*).
