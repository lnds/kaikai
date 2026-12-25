# com: tests

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `tests/fixtures/git-fixtures/setup.sh`

### 4-6  net 1, risk low, false-comment
- **Claim** (P481-8, C4-false-comment, 4-6): The header claims re-running regenerates the repos 'ensuring SHA stability across runs'.
  - Evidence: build_repo runs a plain `git commit` without GIT_AUTHOR_DATE or GIT_COMMITTER_DATE, so every run at a different second produces different SHAs.
  - Defence: git commit runs with no fixed dates, and no GIT_AUTHOR_DATE or GIT_COMMITTER_DATE appears in tests, tools, CI or the Makefiles. The substituted absolute path also varies by machine. No tracked lockfile pins these SHAs.
- **Second judge** (remove, net 1, risk low): Commits set no fixed dates, so SHAs are not stable across runs. Keep 're-running regenerates the bare repos from scratch'.

## `tests/fmt_help_scope.sh`

### 4-9  net 4, risk low, history-comment
- **Claim** (P482-7, C2-history, 4-9): The header narrates the history of the stale help text, with issue numbers #670 and #786.
  - Evidence: 'The help text once advertised ... The formatter grew past that envelope'. The repo CLAUDE.md bans issue numbers and narrative in comments; the durable fact is that the help must not claim refusals the formatter does not make.
  - Defence: History with issue numbers. The durable point (help must not claim refusals the formatter does not make) fits in two lines and is already restated at line 57.
- **Second judge** (remove, net 4, risk low): Issue-numbered history. Keep one line: the help must not claim a refusal scope the formatter lacks.

## `tests/fmt_ledger.sh`

### 73-77  net 2, risk low, false-comment
- **Claim** (P482-8, C4-false-comment, 73-77): The corpus size figures are far out of date.
  - Evidence: The comment says '~220 files' and '~2,000-file examples tree'; git ls-files gives 523 .kai files in stdlib plus stage2/compiler and 5772 under examples.
  - Defence: Counts are stale (523 and 5772 tracked files). Keep the rationale for measuring only stdlib and compiler, without figures.
- **Second judge** (remove, net 2, risk low): stdlib plus compiler is about 620 files, not 220, and examples about 5800, not 2000. Keep why only the selfhost corpus is measured.

## `tests/fmt_property.sh`

### 65-68  net 3, risk low, history-comment
- **Claim** (P483-7, C2-history, 65-68): Parenthetical history of what the AST dumper once dropped.
  - Evidence: '(The dumper once dropped the last three and dumped post-lowering decls; ...)' describes past behaviour; lines 59-64 already state what the dumper covers.
  - Defence: Past-tense history of the dumper. Lines 59-64 already state what it covers and that losing any of it fails (c).
- **Second judge** (remove, net 3, risk low): Parenthetical about past dumper holes; the preceding sentences already state what must print.

### 75-77  net 2, risk low, bloated-comment
- **Claim** (P483-8, C3-bloat, 75-77): Design justification about other consumers of --ast and why widening the dump was safe.
  - Evidence: It informs a past change to the dumper, not this harness.
  - Defence: Justifies a past widening of --ast and says nothing about this harness. The other consumers I found use exit status or markers, and stage2/Makefile:398 already notes the output is not byte-compared.
- **Second judge** (remove, net 2, risk low): One-off justification for widening the dump; says nothing about this harness.

### 106-109  net 2, risk low, history-comment
- **Claim** (P483-9, C2-history, 106-109): Narrates the earlier coverage loss before --path was added.
  - Evidence: 'which silently shrank coverage by roughly a quarter of the corpus before it was caught'. The durable reason is that the corpus imports stdlib.
  - Defence: Keep the invariant (the corpus imports stdlib, and without --path files drop as unparseable). The 'before it was caught' narrative goes.
- **Second judge** (remove, net 2, risk low): Keep the trap: without --path stdlib, imports fail and files are dropped as unparseable. Drop the story.

### 311-315  net 2, risk low, false-comment
- **Claim** (P483-10, C4-false-comment, 311-315): The cost figures are stale.
  - Evidence: '~1800 files is ~18 minutes serial'; examples/ now tracks 5772 .kai files.
  - Defence: '~1800 files' against 5772 tracked .kai under examples. Keep the reason for fanning out and the CPU-count default.
- **Second judge** (remove, net 2, risk low): The file count and timing are stale. Keep that the work is per-file independent, fans out, and defaults to the CPU count.

## `tests/migrate_fixtures.sh`

### 122-127  net 2, risk low, history-comment
- **Claim** (P484-9, C2-history, 122-127): Comment narrates a past defect ('the defect lived entirely in bin/kai migrate's --from default-resolution').
  - Evidence: The lasting fact is that only the real driver resolves --from from kai.toml and that a second --write must be byte-stable.
  - Defence: It narrates a past defect. Keep that only the real driver resolves --from from kai.toml, and that a second --write must be byte-stable.
- **Second judge** (remove, net 2, risk low): Keep that raw kaic2 fixtures never exercise the driver's --from resolution and the second --write must be byte-stable.

### 160-164  net 3, risk low, history-comment
- **Claim** (P484-10, C2-history, 160-164): Comment retells an old failure ('died with "is not a directory"').
  - Evidence: Only 'a ./-prefixed file is a file, not a package spec' describes current behaviour.
  - Defence: The old error text and the find sweep anecdote are history. The rule that a ./ path is a file, not a package spec, stays in about two lines.
- **Second judge** (remove, net 3, risk low): Keep only that a ./file argument must be treated as a file, not a package spec.

### 223-227  net 1, risk low, history-comment
- **Claim** (P484-11, C2-history, 223-227): Comment narrates an old hang ('once spun find_manifest_dir forever').
  - Evidence: The lasting fact is that the manifest walk must terminate on relative paths, hence the time bound.
  - Defence: 'once spun forever' is history. The trap (dirname has fixed points on relative paths, so the walk must be time-bounded) is not visible from the code and must stay, so only about one line goes.
- **Second judge** (remove, net 1, risk low): Keep the trap (dirname has a fixed point on relative paths, so the run is bounded); drop 'once spun'.

## `tests/namespace_matrix.sh`

### 113-127  net 9, risk low, bloated-comment
- **Claim** (P485-5, C3-bloat, 113-127): A 15-line essay on why a cell needs two fixtures, with an anecdote about one past cell.
  - Evidence: The facts to keep are: two fixtures per cell by default, 'shallow: <reason>' in polarity exempts a cell, and more than five means split it. About 4-5 lines. The module/named-like-type story is history.
  - Defence: Keep the default of two fixtures, the 'shallow: <reason>' exemption and the ceiling of five. The module/named-like-type story is narrative, which the repo's CLAUDE.md bans.
- **Second judge** (remove, net 9, risk low): Keep the rules: two fixtures by default, 'shallow: <reason>' exempts, ceiling of five. Drop the essay and anecdote.

## `tests/namespace_matrix_status.sh`

### 4-9  net 3, risk low, false-comment
- **Claim** (P485-7, C4-false-comment, 4-9): The header says most cells are expected to fail until the implementation reaches them.
  - Evidence: Every file in tools/baselines/nscol/ holds 0, so CI requires every fixture on every axis to pass. The Makefile comment above test-namespace-matrix-status repeats the claim.
  - Defence: All nscol baselines are 0, so the corpus is required to pass in CI and 'most cells are expected to fail' is stale. The Makefile comment at 1108-1110 repeats it. The script being a report and not a gate is still true and must stay.
- **Second judge** (remove, net 3, risk low): The 'most cells expected to fail' framing is stale (not measured by running). Keep that it is a report, not a gate, and exits 0.

## `tests/native_diag_path.sh`

### 15-17  net 1, risk low, history-comment
- **Claim** (P485-11, C2-history, 15-17): Item 2 of the pinned list narrates the old behaviour ('the fallback to whole-program used to recompile the same source and print every diagnostic a second time').
  - Evidence: The current contract is only that a compile error on the native-modular path is reported once.
  - Defence: 'used to recompile' is history. Keep that a fallback to whole-program must not print the diagnostics a second time.
- **Second judge** (remove, net 1, risk low): State item 2 as the invariant: the whole-program fallback must not print diagnostics twice.

## `tests/sigharness.c`

### 1-35  net 20, risk low, bloated-comment
- **Claim** (P486-1, C3-bloat, 1-35): A 35-line header with an issue number, sandbox anecdotes and the story of the old fixed usleep race.
  - Evidence: The facts to keep are: fork and signal from the parent; wait for a 'ready' line while forwarding stdout; signal at EOF if it never appears; --sig defaults to TERM so a stub await cannot pass. About 10-12 lines. 'Issue #107' and 'A fixed usleep raced' are also C2.
  - Defence: It holds an issue number, sandbox anecdotes and the old usleep story. Keep about 12 lines: why the parent signals, the 'ready' line synchronisation, the EOF fallback, and why TERM is the default. The harness is still built by stage2/Makefile.
- **Second judge** (remove, net 20, risk low): Keep purpose, why the parent sends the signal, the wait for 'ready' with EOF fallback, --sig and the SIGTERM rationale. Drop the issue number and anecdotes.
