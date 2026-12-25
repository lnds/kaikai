# dead: tools

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `tools/block-reuse-gate.sh`

### 48-48  net 1, risk low, dead-code
- **Claim** (P493-15, G1-dead, 48-48): Python variable `env` is built and never used.
  - Evidence: The child code string on lines 52-55 builds its own env=dict(os.environ,KAI_THREADS='1'); the outer `env` has no other reference in the heredoc.
  - Defence: The outer Python `env` is never referenced; the child code string builds its own environment with KAI_THREADS=1, and subprocess.run for the child inherits the parent's environment, not this variable.
- **Second judge** (remove, net 1, risk low): The outer `env` is never read; the child code string builds its own env with KAI_THREADS. The `os` import on the outer script then becomes unused.

## `tools/gen-runtime-decls.py`

### 25-25  net 1, risk low, dead-code
- **Claim** (P498-8, G1-dead, 25-25): MACRO_USE is compiled and never used.
  - Evidence: grep for MACRO_USE in the file finds only the definition on line 25.
  - Defence: grep finds MACRO_USE only at its definition.
- **Second judge** (remove, net 1, risk low): MACRO_USE occurs only at its definition.

## `tools/kai-lsp/main.kai`

### 616-641  net 12, risk low, dead-code
- **Claim** (P499-11, G1-dead, 616-641): The ServerState shutdown flag (ss_shutdown, ss_set_shutdown) has no observable effect.
  - Evidence: The only reader is line 1791, 'if ss_shutdown(state) { () } else { () }'. should_exit (1806-1813) ignores the flag.
  - Defence: The only reader is an if whose two branches are both (). Grep of examples/lsp found no exit-code assertion and Makefile test-lsp only runs those drivers. LSP's exit-code-1-without-shutdown is not implemented, so the flag has no effect.
- **Second judge** (remove, net 12, risk low): The flag is read only by `if ss_shutdown(state) { () } else { () }`. Drop the flag, its two accessors and that no-op. The figure excludes collapsing ServerState into DocStore.

## `tools/kai-pkg/main.kai`

### 748-765  net 18, risk medium, dead-code
- **Claim** (P499-26, G1-dead, 748-765): git_head_sha computes a SHA that no code consumes; its only role is as a success flag for git_clone_to.
  - Evidence: Its only callers are lines 652 and 668 inside git_clone_to, whose result is discarded as Some(_) at 1041. git_clone_to could return Bool from run_shell.
  - Defence: Only callers are inside git_clone_to and the SHA is discarded as Some(_); it is never compared with the resolved SHA. run_shell's Bool is enough after a successful clone.
- **Second judge** (remove, net 18, risk medium): The SHA is never read. It acts only as a post-clone success check, and a successful run_shell clone or checkout already implies a resolvable HEAD. Depends on the K3446 Bool change; the lines are not counted twice.

## `tools/kai/cli_compile.kai`

### 14-14  net 1, risk low, dead-code
- **Claim** (P504-5, G1-dead, 14-14): `import cli_memo_key` is unused.
  - Evidence: grep `cli_memo_key` in cli_compile.kai matches only the import line.
  - Defence: No qualified or bare use of any cli_memo_key symbol in cli_compile.kai. A scratch copy of tools/kai with the line removed passed `kai typecheck main.kai` with installed 0.210.2.
- **Second judge** (remove, net 1, risk low): cli_compile uses no cli_memo_key symbol, qualified or bare (the only match for 'field' is doc text). The modules that use it import it themselves.

## `tools/kai/cli_test_coverage.kai`

### 7-7  net 1, risk low, dead-code
- **Claim** (P511-1, G1-dead, 7-7): Unused `import os.env`.
  - Evidence: The file has no `env.` call; only the builtin `Env` effect appears in rows, and cli_usage.kai uses that effect without the import. Not build-verified.
  - Defence: No use of os.env's pub names in the file. Build-verified: a scratch copy of tools/kai with all three imports removed passes `kai check main.kai` (kai 0.210.2, same as the tree). Aside: the clone has untracked stage2/compiler/{g,g.kai,sc.kai} that my commands did not write.
- **Second judge** (remove, net 1, risk low): No env.* use in the file. A scratch copy without the import passed kai typecheck with installed kai 0.210.2; the Env effect row resolves without it.

## `tools/kai/cli_test_query.kai`

### 8-8  net 1, risk low, dead-code
- **Claim** (P511-2, G1-dead, 8-8): Unused `import os.env`.
  - Evidence: The file has no `env.` call; `abspath` is a builtin (stdlib/effects.kai:250, tools/kai-builtins.txt:94). Not build-verified.
  - Defence: No use of os.env's pub names; abspath is a builtin. Build-verified on the scratch copy.
- **Second judge** (remove, net 1, risk low): Same as K3487: no env.* use, and the scratch copy typechecks without the import.

## `tools/kai/main.kai`

### 20-20  net 1, risk low, dead-code
- **Claim** (P511-3, G1-dead, 20-20): Unused `import cli_sys`.
  - Evidence: main.kai has no `cli_sys.` reference; `program_name` comes from stdlib/effects.kai:314, not cli_sys. Other modules import cli_sys, so its externs stay linked. Not build-verified.
  - Defence: No cli_sys reference in main.kai. Scratch copy without the import compiles and links.
- **Second judge** (remove, net 1, risk low): kai typecheck on the unmodified copy itself warns 'unused import cli_sys' at main.kai:20, and it passes with the import removed.

## `tools/kai/plugins/kai-upgrade`

### 240-249  net 2, risk low, dead-code
- **Claim** (P511-14, G1-dead, 240-249): `entry=""` (240) and `tag=""` (248) are overwritten on the next line and never read.
  - Evidence: Line 241 assigns `entry` unconditionally and line 249 assigns `tag`, both with `|| true`. test-upgrade-resolver.sh greps only the `tag="$(upgrade_latest_tag)" || true` line.
  - Defence: Both are reassigned on the next line with `|| true`, so set -u is satisfied either way. test-upgrade-resolver.sh greps only the `tag="$(upgrade_latest_tag)" || true` line.
- **Second judge** (remove, net 2, risk low): entry="" and tag="" are each reassigned on the next line by an assignment with '|| true', which always sets the variable, even under set -eu. tarball_url and want stay.

## `tools/lib/entries.py`

### 73-74  net 2, risk low, dead-code
- **Claim** (P514-11, G1-dead, 73-74): The 'name' CLI subcommand has no caller. Python gates import load and put, and shell gates use only cat and put. Its usage line (6) goes with it.
  - Evidence: grep for entries.py and 'import entries' across the tree finds only cat and put invocations plus load/put imports. tools/baselines/README.md documents put only.
  - Defence: Searched the tree for entries.py and imports: only cat and put are invoked, plus load/put imports; baselines/README documents put and 'delete the file'. name() the function must stay. The docstring line 6 also goes (outside this range). Only a manual user would miss the subcommand.
- **Second judge** (remove, net 3, risk low): All references to entries.py use cat or put, or import load/put. No script or doc invokes the name subcommand; the elif, its print and docstring line 6 go. name() itself stays.

## `tools/superlinear-survey.py`

### 38-51  net 8, risk low, dead-code
- **Claim** (P523-10, G1-dead, 38-51): The `lp` field (list parameters) is computed and never read, which makes sig() dead as well.
  - Evidence: `lp=` is set at line 51 from sig(b); no `['lp']` access exists in the file, and sig has no other caller.
  - Defence: `lp` is never read and sig() has no other caller. The JSON output dumps findings, not FNS, so lp is not exported either.
- **Second judge** (remove, net 9, risk low): The lp key is only written, never read, and sig() is called only to build it. Nothing imports this hyphenated script, and lp is not part of the JSON findings output.

## `tools/tail-call-matrix-gate.sh`

### 14-48  net 7, risk low, dead-code
- **Claim** (P523-12, G1-dead, 14-48): The expected-fail mechanism guards a list that is empty and, by its own header, only ever shrinks, so no entry can be added again. The xfail branch, the listed check and the header text can go with expected-fail.txt.
  - Evidence: tools/tail-call-matrix/expected-fail.txt holds only its comment line. The header at lines 14-16 says the list only ever shrinks.
  - Defence: expected-fail.txt holds only its comment and nothing else reads it (searched tools, stage2/Makefile, CI, docs). The header says the list only shrinks. The one possible future use would be landing a new shape or backend as known-failing, which that rule forbids.
- **Second judge** (remove, net 9, risk low): expected-fail.txt holds only its comment, no other file reads it, and the gate's header says the list only shrinks. The xfail and now-passes branches are unreachable, and failures would still fail.
