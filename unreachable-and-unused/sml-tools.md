# sml: tools

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `tools/bench-phases.sh`

### 38-42  net 5, risk low, legacy
- **Claim** (P493-8, G1-dead, 38-42): Always-empty prelude_flags variable and its explanation, still interpolated into five run_row commands.
  - Evidence: Assigned once, to the empty string, at line 42; used only at lines 81-85.
  - Defence: The local variable is assigned only the empty string and used only in the five run_row lines below, which need the interpolation removed. Nothing exports or overrides it.
- **Second judge** (remove, net 5, risk low): prelude_flags is assigned the empty string and never changed; drop it, its comment and the five interpolations. The header comment about mirroring stdlib_prelude_flags is stale too.

## `tools/gen-runtime-decls.py`

### 84-109  net 7, risk low, impossible-case
- **Claim** (P498-9, D1-impossible, 84-109): The `cold` stack (and the COLD regex on line 22) has no effect: whenever `cold` is non-empty, depth is already non-zero, so `depth != 0 or cold` equals `depth != 0`. The docstring's 'outside the !KAI_HOT_ONLY blocks' really means outside every #if.
  - Evidence: Lines 90-91 append to cold only after depth += 1, and lines 97-99 pop it when that level closes. A COLD line also matches IF, so deleting the COLD branch leaves depth identical.
  - Defence: Ran render() with and without the cold stack on a modified in-memory copy: output is identical and matches the committed header. The COLD regex on line 22 goes too; the docstring needs correcting. Disclosure: my first attempt ran the generator's unguarded main(), which rewrote runtime_llvm_decls.h in the clone with identical content (git status shows no change). The untracked stage2/compiler/g, g.kai and sc.kai predate my run and are not mine.
- **Second judge** (remove, net 8, risk low): A non-empty cold stack implies depth >= 1, and COLD lines also match IF. A patched copy without the stack generated a header byte-identical to the committed one. Fix the docstring to say outside every #if.

## `tools/kai-lsp/main.kai`

### 403-415  net 5, risk low, pointless-wrapper
- **Claim** (P499-7, X1-duplicate, 403-415): lcons wraps the list literal [x, ...xs], and cons_reverse only forwards to cons_reverse_loop with the same arguments (W1). Together with the store_*_loop helpers they are hand-written list plumbing.
  - Evidence: lcons body is '[x, ...xs]'. cons_reverse body is 'cons_reverse_loop(acc, tail)'. All callers are in store_put_loop and store_remove_loop.
  - Defence: lcons is a list literal and cons_reverse only forwards. cons_reverse_loop itself is needed (rename it), so net is about 6 lines, not 9.
- **Second judge** (remove, net 5, risk low): lcons is just [x, ...xs] and cons_reverse only forwards to cons_reverse_loop. Inline the first and rename the loop. The store_*_loop functions themselves stay.

### 1771-1777  net 6, risk low, pointless-wrapper
- **Claim** (X-dups-tools-23, W1-passthrough, 1771-1777): extract_change_text and extract_int_for_key are synonyms that only forward to extract_doc_text and extract_int_field.
  - Evidence: Each body is one call with the same arguments. Callers are inside this file only (766, 1146-1147, 1174-1175, 1428-1429, 1603-1604).
  - Defence: Both are private one-line forwards with no other callers. The didChange comment on extract_change_text is worth moving to its call site.
- **Claim** (P499-20, W1-passthrough, 1771-1776): extract_change_text only calls extract_doc_text, and extract_int_for_key only calls extract_int_field with the same arguments.
  - Evidence: Both bodies are a single forwarding call. The callers are all in this file (767, 1146-1147, 1175-1176, 1429-1430, 1603-1604).
  - Defence: Both are single forwarding calls used only in this file. Move the one-line Full-sync note to the didChange call site.
- **Claim** (X-passthrough-59, W1-passthrough, 1771-1773): extract_change_text forwards to extract_doc_text.
  - Evidence: Single caller at line 766.
  - Defence: One caller. The didChange Full-sync note can move to the call at line 766.
- **Claim** (X-passthrough-60, W1-passthrough, 1775-1776): extract_int_for_key is a rename of extract_int_field.
  - Evidence: Same (msg, marker); the callers at 1146-1429 can call extract_int_field.
  - Defence: Same arguments as extract_int_field in the same file.
- **Second judge** (remove, net 6, risk low): Both are same-signature forwards used only in this file. Call extract_doc_text and extract_int_field directly, and move the didChange note to extract_doc_text's comment.

## `tools/kai-pkg/main.kai`

### 643-676  net 5, risk low, impossible-case
- **Claim** (P499-25, D1-impossible, 643-676): git_clone_to's 'dest already has .git' branch cannot be reached, and its Option[String] payload is never read.
  - Evidence: The only caller, fetch_pkg, calls it only when git_dir_exists(dest/.git) is false (1027-1039) and matches 'Some(_)'.
  - Defence: grep shows fetch_pkg is the only caller and it calls only when .git/HEAD is absent, matching Some(_). The branch could only fire in a tiny race between concurrent processes.
- **Second judge** (remove, net 5, risk low): The only caller calls git_clone_to after git_dir_exists on the same dest/.git returned false, and it ignores the Some payload. Only a concurrent process in that tiny window could reach the branch. Return Bool.

## `tools/kai/cli_blocks.kai`

### 170-172  net 3, risk low, pointless-wrapper
- **Claim** (P502-2, W1-passthrough, 170-172): `run_binary` only calls `run_binary_in` with an empty homes string.
  - Evidence: grep over tools/kai: the only caller is cli_test.kai:287; ran_in calls run_binary_in directly.
  - Defence: The only outside caller is cli_test.kai:287, which can pass "". The record-stream and env contract is documented on run_binary (the #[doc] above line 170) and must move to run_binary_in, whose doc points back to it.
- **Second judge** (remove, net 3, risk low): run_binary forwards with homes="" and has one caller (cli_test.kai). Pass "" there and move the main #[doc] onto the surviving function.

### 292-294  net 3, risk low, pointless-wrapper
- **Claim** (P502-1, W1-passthrough, 292-294): `ran` only calls `ran_in` with an empty homes string.
  - Evidence: Its single caller is take_step (cli_blocks.kai:320). cli_prebuild.kai:42 has its own private `ran` and calls cli_blocks.ran_in directly. tools/kai is a program, not stdlib.
  - Defence: Searched tools/kai, tests, scripts, Makefiles. The only caller of `ran` is take_step (line 320). cli_prebuild has its own `ran` and calls ran_in. tools/kai is a program, not stdlib. The ran_in doc string '`ran` through `run_binary_in`' must be rewritten.
- **Second judge** (remove, net 3, risk low): cli_blocks.ran has one caller, inside the same file; cli_prebuild already calls ran_in with "" explicitly. Move the doc onto ran_in.

## `tools/kai/cli_doc.kai`

### 83-96  net 5, risk low, pointless-wrapper
- **Claim** (P504-8, A1-speculative, 83-96): item_row joins name, kind and synopsis with tabs, only for row_line to split them again and discard kind.
  - Evidence: row_line matches `[name, _, syn]` (line 94). A (name, syn) pair sorted by name replaces the string round trip and the comment at line 91, which quotes a shell `read` command.
  - Defence: The tab string is built only to be split again. Empty synopses still print, so there is no hidden behaviour there. Caveat: today's sort breaks name ties by kind then synopsis; a name-only sort would keep source order for ties. read_fields stays, since cli_mutate_driver uses it.
- **Second judge** (remove, net 6, risk low): item_row and row_line have one use each, in module_view. The row can be formatted directly. Same-name order is kept by space padding as by tab. Only same-named pub items of different kind would tie on synopsis instead of kind.

## `tools/kai/cli_layout.kai`

### 96-100  net 3, risk low, unused-option
- **Claim** (P505-5, A1-speculative, 96-100): meta_or's `dflt` parameter has one value: its only caller is `meta`, which passes "unknown".
  - Evidence: A grep for meta_or over tools/**/*.kai finds only cli_layout.kai:97 (the call) and :100 (the definition).
  - Defence: meta_or is pub, but this is CLI-internal code, not stdlib. A grep of tools/ including plugins finds only `meta` calling it, always with "unknown". The external callers (compile, migrate, usage) all use `meta`.
- **Second judge** (remove, net 3, risk low): Whole-tree search finds meta_or only in cli_layout.kai, called by meta with "unknown". It is internal tool code, not stdlib API, so it can be merged into meta.

## `tools/kai/cli_manifest.kai`

### 145-146  net 1, risk low, impossible-case
- **Claim** (P505-11, D1-impossible, 145-146): The `starts_with(line, "[")` conjunct is redundant once trim_right(line) == "[unstable]".
  - Evidence: trim_right only removes trailing characters, so equality with "[unstable]" implies the line starts with "[".
  - Defence: string.trim_right only removes a suffix (stdlib/core/string.kai:161), so equality with "[unstable]" already implies the leading "[".
- **Second judge** (remove, net 1, risk low): trim_right(line) == "[unstable]" removes only trailing whitespace, so the line necessarily starts with '['.

## `tools/kai/cli_memo_place.kai`

### 137-138  net 2, risk low, pointless-wrapper
- **Claim** (P505-8, W1-passthrough, 137-138): `copied` only forwards to cli_sys.copy_file.
  - Evidence: Callers are cli_memo_place.kai:106 and 121 and cli_bin_memo.kai:235 and 271; signature and effect row are identical to cli_sys.copy_file.
  - Defence: Pure forwarder with the same signature and effect row. The four callers are all in cli_memo_place and cli_bin_memo, and can call cli_sys.copy_file. No string or registry use found.
- **Claim** (X-passthrough-61, W1-passthrough, 137-138): copied forwards to cli_sys.copy_file with the same result and effect.
  - Evidence: Callers are cli_memo_place:106 and :121 and cli_bin_memo:235 and :271; other modules call cli_sys.copy_file directly.
  - Defence: Forwards to the pub extern cli_sys.copy_file; both calling files already import cli_sys, and it is not passed as a function value at the calls seen.
- **Second judge** (remove, net 3, risk low): copied has the same signature and effect as cli_sys.copy_file and adds no concept. Its four call sites are in cli_memo_place and cli_bin_memo, and both already import cli_sys.

## `tools/kai/cli_native.kai`

### 91-92  net 1, risk low, impossible-case
- **Claim** (P508-9, D1-impossible, 91-92): The starts_with(trim_left(l), "import") test is implied by the first word of the line being "import".
  - Evidence: cli_proc.words splits on blanks and drops empty fields. If the head is "import", the left-trimmed line starts with it.
  - Defence: words splits only on space, tab and newline, and trim_left strips Unicode whitespace, a superset. A head word of `import` therefore implies the trimmed line starts with it.
- **Second judge** (remove, net 1, risk low): words splits only on space, tab and newline. If the first word is 'import', trim_left (Unicode whitespace) necessarily yields a line starting with 'import'.

## `tools/kai/cli_runners.kai`

### 186-193  net 2, risk low, unused-option
- **Claim** (P508-13, A1-speculative, 186-193): report_spec takes action and verb parameters but has a single caller, so both are constants.
  - Evidence: The only call is at line 217: report_spec(t, o.spec, "checking", mode, "typecheck", tmp).
  - Defence: report_spec is private with a single call (line 217), so action and verb are constants. If P508-5 folds into members, the literal "typecheck" is passed there.
- **Second judge** (remove, net 2, risk low): report_spec is private with a single caller (typecheck_verb) passing the literals "checking" and "typecheck".

## `tools/prebuilt-kaic2.sh`

### 65-72  net 5, risk low, legacy
- **Claim** (P517-1, L1-legacy, 65-72): complete_layout backfills the dev layout for builds stored before the layout existed. No key that is still looked up can lack it; its calls at lines 122 and 175 can go too.
  - Evidence: git log: the layout landed in e1afe8c10 (2026-10-20), and the <sha>-<boot> key in 0dacb8b4a (2026-10-21). Lines 19-20 say sha-only entries are never looked up. build_locked extracts STANDALONE into $key.tmp (line 145) before the mv, so every <sha>-<boot> entry already has stdlib/.
  - Defence: git log -S: complete_layout came in e1afe8c10, the <sha>-<boot> key in 0dacb8b4a. From that commit on, build_locked extracts STANDALONE into $key.tmp before the mv, so every looked-up entry has stdlib/. A grep found no caller or test that fabricates store entries. STANDALONE later gained entries, but the stdlib check would not backfill those either. Line 122 stays without the call, line 175 shrinks, and one line stating the dev-layout invariant is worth keeping.
- **Second judge** (remove, net 5, risk low): The dev layout (2026-10-20) predates the <sha>-<boot> key (10-21). Every entry under that key was built in .tmp with git archive STANDALONE before the mv, so it already has stdlib. Sha-only entries are never looked up.

## `tools/symid-census/gate.py`

### 91-188  net 12, risk medium, legacy
- **Claim** (P523-9, A1-speculative, 91-188): The pending-written machinery (pending counter, read/mint/test merging, --final) serves a migration that is over. The ledger has no rows, and both Make callers pass --final, so a new row can never pass CI.
  - Evidence: pending-written.txt has 21 comment lines and 0 rows. Makefile:393 and 400 both call symid-names-gate.sh --final. The pending code is at lines 91-94, 134-135, 148-149, 177-178, 185 and 187-188. The census README still offers this ledger as the place for unconverted sites.
  - Defence: The ledger has 0 rows, both Make callers pass --final, and 023227a9e made the gate final in tier0, which ends the migration. The only remaining use is a manual non-final run, which the script header documents. Removal also touches the script header, census README, tools/baselines/README.md:61, the ledger file and the --final flag.
- **Second judge** (remove, net 30, risk medium): pending-written.txt has no rows, and both Make targets pass --final, which fails on any row, so the pending merges cannot help anything pass CI. Removal also touches the wrapper's --final, the Makefile and the READMEs. It drops a local non-final ratchet mode.

## `tools/test-backend-parity.sh`

### 128-133  net 6, risk low, legacy
- **Claim** (P523-19, D1-impossible, 128-133): The `*)` arm that requires clang covers no documented or called TARGET_BACKEND; it looks left over from a removed backend.
  - Evidence: The header documents native, wasm and wasi; the Makefile and workflow callers use only those. Makefile:1597 notes that the llvm-text backend this gate also covered was removed. A manual TARGET_BACKEND=c run would reach the arm.
  - Defence: Makefile, workflows and docs use only native, wasm and wasi for this harness; llvm-text was removed. Only a manual TARGET_BACKEND=c (or a typo) reaches it, and the C backend does not need clang specifically.
- **Second judge** (remove, net 6, risk low): Callers of this script pass only native, wasm or wasi, each with its own arm. The clang arm serves no current backend, and without it an unknown TARGET_BACKEND fails at build instead of possibly skipping.

## `tools/test-check-parity.sh`

### 75-75  net 1, risk low, impossible-case
- **Claim** (P523-26, D1-impossible, 75-75): The `main.err.expected` case arm gives the same stem as the general `*.err.expected` arm.
  - Evidence: For main.err.expected, ${base%.err.expected} is `main`.
  - Defence: For main.err.expected the general *.err.expected arm yields stem `main`, and no earlier arm matches it.
- **Second judge** (remove, net 1, risk low): For main.err.expected the later *.err.expected arm yields stem 'main'. The earlier run/kaic1 and diag patterns do not match that name.

## `tools/test-job-budget.sh`

### 18-18  net 1, risk low, unused-option
- **Claim** (P526-10, K1-unset-knob, 18-18): SAMPLE_MS is an environment override nobody sets, and its name says milliseconds while the value is passed to `sleep` as seconds.
  - Evidence: A grep of the tree finds SAMPLE_MS only at lines 18 and 36 of this file. The default 0.02 is 20 ms.
  - Defence: git grep over the whole tree, including .github, finds SAMPLE_MS only at lines 18 and 36. It is not a documented variable, and the value is in seconds despite the name. Inline 0.02.
- **Second judge** (remove, net 1, risk low): SAMPLE_MS appears only at its definition and its one sleep in this script; no CI, Make target or doc sets it. Inline sleep 0.02.
