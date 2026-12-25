# Bugs: kai

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. "First report" is what the reader wrote, "defence" what the agent told to refute it answered, "reproduction" what an independent agent ran.


## Concurrent kai-pkg runs share fixed /tmp files and can lock another repository's SHA

- id P499-B1, high, reproduced
- `tools/kai-pkg/main.kai:788`

**Impact.** Wrong commit pinned in kai.lock with a success status. The cache directory for ra is also named after rb's SHA, so it does not match its contents.

**Cause.** tools/kai-pkg/main.kai:788-795: time_now_unix returns string_length("kaikai-pkg") = 10, so every process uses /tmp/kaikai-pkg-10-{lsr.lsr,sha.sha,clone.log} (paths at 655-656, 701-702, 751-752).

**First report.** time_now_unix is a constant, so every kai-pkg process uses the same temp files /tmp/kaikai-pkg-10-{lsr.lsr,sha.sha,clone.log}.

Two concurrent `kai fetch`/build runs: process A runs git ls-remote into the .lsr file, B overwrites it before A reads it, and A locks B's repository SHA into its kai.lock.

Evidence: Body is string_length("kaikai-pkg"); paths are built at 655-656, 702-703 and 752-753.

**Defence (confirmed-by-reading).** The token is the constant 10 (the run produced kaikai-pkg-10-clone.log). No lock around kai-pkg in cli_pkgcmd.kai or path_flags. The concurrent race itself was not reproduced.

**Reproduction.**

```
Two local repos ra and rb, packages A (depends on ra@main) and B (depends on rb@main). A runs `kai-pkg install` with a git shim on PATH that does the real ls-remote, then sleeps 3s (widens the race window). B runs `kai-pkg install` during the sleep. Expected A/kai.lock sha = ra HEAD 6c2b013507fc... Actual: A exits successfully and writes source = .../ra, sha = af9b27e941f0..., which is rb HEAD.
```


## Bumping a dependency from v0.9.0 to v0.10.0 is ignored by the build

- id P499-B2, high, reproduced
- `tools/kai-pkg/main.kai:978`

**Impact.** The build silently uses the old version after an explicit manifest bump. By reading, a downgrade such as v0.2.0 to v0.1.0 is also not seen as stale. The version-selection half (v0.9.0 beating v0.10.0) is a documented limitation (docs/packages.md 626-630); the ignored manifest bump is not covered there.

**Cause.** tools/kai-pkg/main.kai:978-1008 compares refs lexicographically, and lock_stale/dep_disagrees (line 1303) uses `source != p.source or ref_lt(p.ref, ref)` to decide whether the lock is stale, instead of checking that the ref differs.

**First report.** ref_lt compares version tags lexicographically.

Lock pins v0.9.0 and the manifest is bumped to v0.10.0: ref_lt("v0.9.0","v0.10.0") is false, so lock_stale says not stale, no reinstall happens and the build keeps using v0.9.0. In MVS, v0.9.0 also beats v0.10.0.

Evidence: ref_lt_loop compares the first differing char ('9' vs '1'); used at 922 and 1304.

**Defence (confirmed-by-running).** Bumping the manifest from v0.9.0 to v0.10.0 gave an empty `stale`, and `paths` still returned the old checkout. docs/packages.md documents lexicographic MVS as a limitation, but not that a manifest bump is silently ignored by build. `kai fetch` does re-resolve a direct dependency.

**Reproduction.**

```
Local repo vl: ver() returns "nine" at tag v0.9.0 and "ten" at v0.10.0. App with vl ref v0.9.0 and main printing vl.ver(): `kai run main.kai` prints nine. Change kai.toml to ref = "v0.10.0" and run again: expected ten, actual nine; kai.lock still says ref = "v0.9.0". `kai-pkg stale` prints nothing. Separately, a root requiring v0.9.0 and a dependency requiring v0.10.0 resolves to v0.9.0.
```


## `kai update` empties kai.lock on failure, and `update <name>` moves other dependencies

- id P499-B5, high, reproduced
- `tools/kai-pkg/main.kai:1254`

**Impact.** Pinned SHAs are lost while the message says the lock is unchanged, and unrelated dependencies are upgraded silently, against docs/packages.md 374-376 ("only that package is dropped from the lock and re-resolved").

**Cause.** cmd_update_all writes "" to kai.lock before resolving (tools/kai-pkg/main.kai:1253). cmd_install re-resolves every dependency from the manifest and never reads the lock, so filtering one entry in cmd_update_one (1257-1262) has no effect.

**First report.** `kai update` empties or rewrites kai.lock before resolving, and `update <name>` re-resolves every dependency.

`kai update` while offline leaves kai.lock empty although fetch_failed prints 'kai.lock unchanged'. `kai update uira` also moves every other branch-ref dependency to its new tip, against docs/packages.md 'only that package is ... re-resolved'.

Evidence: cmd_update_all writes "" at 1254 before cmd_install; cmd_install never reads the lock.

**Defence (confirmed-by-running).** Failed `update` left kai.lock at 0 bytes while printing 'kai.lock unchanged'. `update dep` moved `other` to a new SHA. A failed `update dep` also dropped dep from the lock.

**Reproduction.**

```
(a) Add a local repo @main, move the repo away, run `kai-pkg update`: prints "dependency 'o1' could not be fetched; kai.lock unchanged", rc=2, but `wc -c < kai.lock` = 0 (expected the previous lock). (b) Add u1@main and u2@main, commit to both, run `kai-pkg update u1`: expected only u1's sha to change; actual u1 7b9f0ff -> 095fb01 and u2 c33e5d8 -> d173417.
```


## Changing C_INCLUDE_PATH returns a stale binary; the [native] object cache ignores include env vars too

- id P502-B1, high, reproduced
- `tools/kai/cli_bin_memo.kai:43`

**Impact.** Silent stale binary: it was compiled against headers that are no longer the ones selected.

**Cause.** Two independent layers. (1) tools/kai/cli_bin_memo.kai:43-45 CC_ENV lists CPATH but not C_INCLUDE_PATH. (2) tools/kai/cli_nativedeps.kai:240-251 object_key hashes cc, cflags, host, paths and package headers, but no include env var (CPATH, C_INCLUDE_PATH), and the previously recorded files are unchanged, so the old object is reused. Fixing only CC_ENV would not cure the symptom.

**First report.** The binary memo key omits C_INCLUDE_PATH, which changes the headers the C compiler reads.

Build a package with native C sources, point C_INCLUDE_PATH at a directory with a different header and rebuild: the key is unchanged and the previously listed files are unchanged, so the old binary is returned.

Evidence: CC_ENV lists CPATH and LIBRARY_PATH but not C_INCLUDE_PATH; cli_memo_key.kai_env only takes KAI* variables; cc_identity keys on the compiler path, stat and version. Traced by reading, not reproduced.

**Defence (confirmed-by-running).** Package with a native C source including <val.h>: built with C_INCLUDE_PATH=h1 printed 111, and with h2 still printed 111, also with KAI_BIN_MEMO=0. Only a fresh KAI_NATIVE_DEP_CACHE_DIR gave 222. So the native object cache (cli_nativedeps.object_key) omits it too, not only the binary memo.

**Reproduction.**

```
Package: kai.toml with [native] sources=["c/shim.c"]; c/shim.c: #include <stdint.h> / #include <val.h> / int64_t my_val(void){return VAL;}; main.kai declares extern "C" fn my_val() : Int / Ffi and prints it; inc1/val.h #define VAL 1, inc2/val.h #define VAL 2. Run: C_INCLUDE_PATH=$W/inc1 kai build main.kai -o out; ./out; then the same with inc2. Expected 1 then 2. Actual 1 then 1. Layer isolation in a fresh cache after the inc1 build: delete cache/kai/nativedep and build with inc2 (memo on): prints 1; delete it again and build with inc2 and KAI_BIN_MEMO=0: prints 2. CPATH=inc1 then CPATH=inc2 also prints 1, 1, even with KAI_BIN_MEMO=0.
```


## a/b_test.kai and a_b_test.kai share one runner binary, so kai test can exit 0 with a failing test

- id P503-B2, high, reproduced
- `tools/kai/cli_blocks.kai:340`

**Impact.** A required test gate passes on failure. One file's tests never run, and which one wins varies between builds.

**Cause.** tools/kai/cli_blocks.kai:338-341 module_runner maps '/' to '_' in the output path (#{tmp}/#{stem}-r); pooled prebuild writes both before either runs.

**First report.** Runner output names flatten `/` to `_`, so two files can share one binary path, and pooled builds write them all before they run.

A package with `a/b_test.kai` and `a_b_test.kai` maps both to `<tmp>/a_b_test-r`. Under parallel prebuild the later build overwrites the earlier, so one file's tests run twice and the other's never run.

Evidence: module_runner builds `#{tmp}/#{replace(stem, "/", "_")}-r`; cli_group.full_task passes r.out as BUILD_ONLY (cli_group.kai:63) and cli_prebuild queues these children ahead of their run turns. Traced by reading, not reproduced.

**Defence (confirmed-by-running).** Scratch package with a/b_test.kai and a_b_test.kai, `kai test -j 4 .`: the a_b_test test ran twice (also under the a/b_test.kai header), the a/b_test test never ran, and each reported 1/1 passed.

**Reproduction.**

```
Package (kai.toml, main.kai) with a/b_test.kai: test "slash file" { assert 1 == 1 } and a_b_test.kai: test "underscore file" { assert 1 == 2 }. Run: kai test. Expected: underscore file FAILs, nonzero exit. Actual (2 of 3 runs): under both '== kai test a/b_test.kai' and '== kai test a_b_test.kai' it prints 'ok   slash file', '1/1 tests passed', exit 0. In the other run the underscore binary ran twice and slash file never ran.
```


## A partially written ledger temp file is renamed over .kai-installed

- id P505-B8, high, reproduced
- `tools/kai/cli_ledger.kai:38`

**Impact.** Data loss in the install ledger; binaries no longer recorded are not carried across kai upgrade. The trigger (full disk or write limit) is rare.

**Cause.** tools/kai/cli_ledger.kai:37-38 ignores the results of both fio.write and fio.rename.

**First report.** The ledger's temp file is renamed over the ledger even if writing it failed.

On a full disk, a partially written .tmp replaces .kai-installed and earlier entries are lost.

Evidence: `let _ = fio.write(part, ...)` then `let _ = fio.rename(part, file)` with no check.

**Defence (confirmed-by-reading).** Both the write and rename results are discarded in cli_ledger.record, with no guard, so a failed or partial write of the temp file is still renamed over the ledger.

**Reproduction.**

```
Harness calling the unmodified cli_ledger.record on a ledger of 100 entries (3500 bytes), with a full disk simulated by sh -c "trap '' XFSZ; ulimit -f 1; exec ./l" (KAIKAI_HOME pointing to the test folder). Expected: the old ledger is kept or an error reported. Actual: exit 0, the ledger is 1024 bytes, 29 lines, the last one truncated; most old entries and the new one are gone.
```


## git@ and ssh://git@ sources are split at the first '@'

- id P499-B3, medium, reproduced
- `tools/kai-pkg/main.kai:1139`

**Impact.** SSH sources cannot be used with `kai add` or the inline string form; it fails loudly. By reading, the table form {source, ref} is unaffected.

**Cause.** tools/kai-pkg/main.kai:303 and 1139 use split_at_char(spec, '@'), which returns at the first match, although git_url (819-825) and strip_url_prefix (598-603) support these forms.

**First report.** Specs are split at the first '@', which breaks the git@ (and ssh://git@) source forms that git_url and strip_url_prefix support.

`kai add git@github.com:o/r@v1` gives source 'git' and ref 'github.com:o/r@v1'; resolution of https://git fails. The inline manifest string form at line 304 splits the same way.

Evidence: split_at_char returns at the first match (379-397).

**Defence (confirmed-by-running).** `add git@example.invalid:o/r@v1` produced source 'git' and ref 'example.invalid:o/r@v1'. git_url explicitly supports git@ sources.

**Reproduction.**

```
With a fake git on PATH that logs its arguments and fails (no network): `kai-pkg add git@github.com:o/r@v1` prints "adding git = git@github.com:o/r@v1" and logs `git ls-remote https://git github.com:o/r@v1`. Expected a ls-remote of git@github.com:o/r at ref v1. `add git@github.com:o/r` (no ref) gives the same split; `ssh://git@github.com/o/r@v1` logs `ls-remote ssh://git github.com/o/r@v1`. The inline manifest form r = "git@github.com:o/r@v1" fails the same way.
```


## A failed SHA-pinned clone stays cached and the retry succeeds

- id P499-B4, medium, reproduced
- `tools/kai-pkg/main.kai:689`

**Impact.** An empty checkout is accepted and locked, so the build would fail later at import until the cache entry is deleted by hand. The same would follow a transient fetch failure for a valid SHA (by reading).

**Cause.** clone_at_sha_cmd (tools/kai-pkg/main.kai:679-690) leaves dest/.git behind on failure, and fetch_pkg (1026) and git_clone_to (649-651) treat the presence of .git/HEAD as a complete cache entry.

**First report.** A failed SHA-pinned clone leaves dest/.git in the cache, and the next run treats it as cached and succeeds.

`kai add <repo>@<nonexistent 40-hex>` fails once. Running it again: git_resolve_sha returns the ref, git_dir_exists(dest/.git) is true, and the dependency is locked with a checkout that has no files.

Evidence: Reproduced the clone_at_sha_cmd shell chain in a scratch directory with a bad SHA: rc=128 and dest/.git/HEAD still exists. fetch_pkg 1026-1037 only probes .git/HEAD.

**Defence (confirmed-by-running).** With a nonexistent 40-hex ref the first add failed with rc=2; the second reported 'cached', exited 0 and wrote the lock. The cache directory contains only .git.

**Reproduction.**

```
`kai-pkg add <local repo>@0123456789012345678901234567890123456789` twice. First run: "git clone failed", "add aborted", rc=2. Second run: expected the same failure, actual "cached lib", rc=0, with the bad SHA written to both kai.toml and kai.lock. The cache directory contains only .git.
```


## A trailing comment on the [native] header drops the whole table

- id P508-B2, medium, reproduced
- `tools/kai/cli_nativedeps.kai:25`

**Impact.** Build fails with a misleading diagnostic: it says the sources are undeclared although they are declared. A grep of docs/packages.md for comment/[native] showed no restriction on header comments.

**Cause.** tools/kai/cli_nativedeps.kai spelling(): requires the trimmed line to end with ']', so a header with a trailing comment yields None and native_blob does not enter the section.

**First report.** A native table header with a trailing comment is not recognised, so the whole table is silently ignored.

kai.toml with `[native] # vendored C` followed by sources = ["a.c"]: spelling() returns None, no source is compiled and the link fails with undefined symbols.

Evidence: spelling() trims the line and requires ends_with(t, "]"). native_blob switches section based on table_of(t) == Some(module).

**Defence (confirmed-by-running).** `[native] # vendored C` gave an undefined symbol _zz_answer at link. Removing only the comment built and printed 42. The link note then wrongly says the sources are not declared.

**Reproduction.**

```
Package n: a.c `int cval(void){return 7;}`; main.kai `extern "C"("cval") fn cval() : Int / Ffi` and a main printing it; kai.toml `name = "n"` plus `sources = ["a.c"]` under `[native]`. `kai run --backend c .` prints 7. Change the header to `[native] # vendored C` (valid TOML). Expected: 7. Actual: 'Undefined symbols ... "_cval"', then a note that dependency 'n' ships C sources not declared in its kai.toml [native] table, 'native-modular link failed', non-zero exit.
```


## kai test ./... does not forward --only to --list runs

- id P511-B1, medium, reproduced
- `tools/kai/cli_test.kai:345`

**Impact.** Listing ignores the selection under a recursive walk, although help says --list honors --only. Separate observation: the root package's ids under ./... printed as absolute paths here (under /private/tmp) while the subpackage's were relative, contrary to the help's 'relative to the directory the walk starts from'.

**Cause.** tools/kai/cli_test.kai run_suite: child flags are only --backend, jobs and o.extra, not o.only. Runs still filter through the environment-fed runner, but each child's list_all passes its own empty o.only to cli_test_query.append.

**First report.** `./...` does not forward --only to the per-package runs, so `--list` ignores the selection under a recursive walk.

`kai test --json --list --only 'a_test.kai:x' ./...` lists every block, although help says --list honors --only.

Evidence: Child flags are --backend/--jobs/extra only (lines 343-345). The child's list_all passes its own empty o.only to cli_test_query.append (line 255). KAI_TEST_ONLY is read only by the C harness, which --list never runs. Found by code trace, not executed.

**Defence (confirmed-by-running).** With installed kai 0.210.2, `kai test --json --list --only 'a/a_test.kai:x' ./...` listed both x and y. The same command without --list ran only x.

**Reproduction.**

```
Package t (kai.toml, main.kai, a_test.kai with tests x, y) with subpackage t/sub (kai.toml, main.kai, b_test.kai with tests p, q). From t, `kai test --json --only sub/b_test.kai:p ./...` runs only p (one test record, rc=0). `kai test --json --list --only sub/b_test.kai:p ./...`. Expected: one record for p. Actual: all four records (x, y, p, q), rc=0.
```


## kai test silently discards arguments after the spec

- id P511-B2, medium, reproduced
- `tools/kai/cli_test.kai:91`

**Impact.** Requested output format or test filter is silently ignored; CI can believe it ran a selection or got JSON. The usage line puts options before the spec, but nothing reports the trailing ones.

**Cause.** tools/kai/cli_test.kai parse(): the first non-flag stops parsing (`_ -> Ok((o, args))`); cli_blocks.target and the './...' arm read only the head of the rest.

**First report.** Arguments after the spec are silently discarded.

`kai test . --json` or `kai test ./... --only X` runs without JSON output or without the filter, with no error.

Evidence: parse stops at the first non-flag (`_ -> Ok((o, args))`); cli_blocks.target (cli_blocks.kai:426-436) and the './...' arm read only the head of rest.

**Defence (confirmed-by-running).** `kai test . --only a_test.kai:x` ran both tests, and `kai test . --json` printed text output. Neither raised an error.

**Reproduction.**

```
In package t: `kai test . --json`. Expected: NDJSON or a usage error. Actual: plain text output ('ok x', 'ok y', '2/2 tests passed'), rc=0. `kai test ./... --only a_test.kai:x`. Expected: a filtered run or an error. Actual: both x and y run, rc=0, no message.
```


## --debug/--release after `--backend c` is ignored for the C optimisation level

- id P511-B6, medium, reproduced
- `tools/kai/main.kai:69`

**Impact.** C backend builds use the wrong optimisation level depending on flag order (debug builds optimised, release runs under-optimised). Program output is unaffected.

**Cause.** tools/kai/cli_build.kai profile_opt_level recurses only past words starting with '-', so it stops at the value 'c' and returns the default; tools/kai/main.kai sets KAI_C_OPT from it before real flag parsing.

**First report.** The --debug/--release pre-scan stops at the value of a spaced flag, so the C optimisation level ignores the profile.

`kai run --backend c --debug x.kai` compiles C at -O1 instead of -O0; `kai build --backend c --debug` uses -O2.

Evidence: cli_build.kai:377-382 profile_opt_level recurses only past words starting with '-', so it returns the default at 'c'. main.kai sets KAI_C_OPT from it before the real flag parser runs; export_profile sets only KAI_NATIVE_OPT and KAI_BUILD_MODE.

**Defence (confirmed-by-running).** Logged CC: `build --backend c --debug` compiled with -O2 four times, while `--backend=c --debug` used -O0 (plus one -O2 object). `run --backend c --debug` used -O1. export_profile never sets KAI_C_OPT.

**Reproduction.**

```
With CC set to a wrapper that logs its arguments, x.kai printing "hi", fresh cache each time: `kai run --backend c --debug x.kai` gives cc -O1 (expected -O0); `kai build --backend c --debug -o out x.kai` gives -O2 (expected -O0); `kai run --backend c --release x.kai` gives -O1 (expected -O2). Controls `run --debug --backend c`, `run --backend=c --debug` and `build --debug --backend c` all give -O0.
```


## --debug after the input or after a flag's value does not lower the C optimisation level

- id P503-B1, medium, reproduced
- `tools/kai/cli_build.kai:377`

**Impact.** C backend builds are optimised despite --debug, contrary to the help text (cli_build_help.kai: 'The C backend compiles at -O0'). Program results are unaffected.

**Cause.** tools/kai/cli_build.kai:377-382 profile_opt_level stops at the first non-flag argument and takes the first profile flag; main.kai sets KAI_C_OPT (and KAI_NATIVE_OPT for run) from it, while parse_build accepts flags anywhere and takes the last.

**First report.** profile_opt_level stops at the first non-flag argument, while parse_build accepts flags anywhere, so --debug or --release after the input or after a flag's value is ignored for the C optimisation level.

`kai build hello.kai --debug --backend=c`, `kai build -o out --debug hello.kai` or `kai run --backend c --debug hello.kai` compile C at -O2 (build) or -O1 (run) instead of -O0, although help says the C backend compiles at -O0 with --debug. `--debug --release` also takes the first flag here but the last in the parser.

Evidence: cli_build.kai:377-382 recurses only while the argument starts with `-`. main.kai:65 and 69-70 set KAI_C_OPT from it, and cli_toolchain.kai:36 consumes it. export_profile only sets KAI_NATIVE_OPT.

**Defence (confirmed-by-running).** Installed kai 0.210.2 (tools/kai at the clone matches that release line) with a logging CC wrapper: `--backend=c --debug hello.kai` compiled with -O0, but `hello.kai --backend=c --debug`, `-o c --backend=c --debug hello.kai` and `--backend c --debug hello.kai` used -O2, and `run --backend c --debug` used -O1 for the program.

**Reproduction.**

```
CC set to a wrapper that logs its argv, KAI_BIN_MEMO=0. Control: kai build --backend=c --debug hello.kai -o h -> cc gets -O0. kai build hello.kai --backend=c --debug -o h -> -O2 (expected -O0). kai build -o h --debug hello.kai --backend=c -> -O2. kai run --backend c --debug hello.kai -> -O1 (one TU -O2) instead of -O0. kai build --backend=c --debug --release hello.kai -o h -> -O0, although the parser takes the last flag (release).
```


## kai install splits SSH URLs without a ref at the user '@'

- id P505-B2, medium, reproduced
- `tools/kai/cli_install.kai:162`

**Impact.** SSH installs without an explicit @ref always fail with a confusing message. By reading, adding @main splits correctly and works around it.

**Cause.** tools/kai/cli_install.kai:160-164 split_spec treats everything after the last '@' as the ref, although git_url (line 127) supports git@ and ssh://. The ./a@b sub-case is weaker, since the comment says the ref is deliberately split first.

**First report.** split_spec splits on the user '@' of an SSH URL given without a ref.

`kai install git@github.com:o/r` becomes source `git` and ref `github.com:o/r`, then tries to clone `https://git` and fails. `ssh://git@host/r` breaks the same way, as does a local `./a@b` directory.

Evidence: Lines 160-164 take everything after the last '@' as the ref, while git_url (line 127) explicitly supports the `git@` and `ssh://` forms.

**Defence (confirmed-by-reading).** split_spec takes the text after the last '@', so `git@host:o/r` without a ref gives source `git`, which git_url turns into https://git. No guard exists. Minor correction: a local `./a@b` fails differently, with "is not a directory" (ran it, rc=2).

**Reproduction.**

```
With a fake git on PATH that logs argv and fails: kai install git@github.com:o/r -> git argv 'clone --depth 1 --branch github.com:o/r https://git <tmp>/src', 'kai: error: failed to clone git at ref 'github.com:o/r'', exit 2. Expected: clone git@github.com:o/r at main. kai install ssh://git@host/r -> '--branch host/r ssh://git'. kai install ./a@b (existing directory) -> './a@b is not a directory'.
```


## [low, confirmed once] tools/kai-pkg/main.kai:408

A [dependencies] value that is not a table is silently treated as no dependencies.

kai.toml with `dependencies = "foo"`: `kai fetch` prints 'no dependencies', writes an empty lock and exits 0.

Evidence: read_deps returns [] in the `_` arm (408), and cmd_install takes the [] path.

Defence (confirmed-by-running): `dependencies = "foo"` printed 'no dependencies', wrote an empty lock and exited 0.


## [low, confirmed once] tools/kai-pkg/main.kai:1219

`kai add` rewrites kai.toml through toml.decode/encode, which discards the user's comments despite 'content is preserved'.

A kai.toml with `# pinned for bug` comments loses them after `kai add`.

Evidence: append_dep_to_manifest writes toml.encode(TTbl(new_root)); the TomlValue constructors used here carry no comments.

Defence (confirmed-by-running): After `kai add` both the full-line and inline comments in kai.toml were gone.


## [low, confirmed once] tools/kai/cli_info_json.kai:15

hex4 passes an end offset as string_slice's length argument, so control characters are escaped wrongly in `kai info --json`.

A page section containing U+0001 emits `\u00012` (decodes as U+0001 followed by '2'); ESC (27) emits `\u00` followed by `12bcdef`.

Evidence: string_slice is (s, from, len) (stdlib/core/string.kai:956; stage0/runtime.h:6934). The code calls string_slice(digits, d, d + 1), which returns d+1 characters.

Defence (confirmed-by-running): Ran `kai info ctl --json` on a scratch page with U+0001 and ESC: output was "a\u00012b\u0012bcdefc".


## [low, confirmed once] tools/kai/cli_install.kai:117

The result of renaming the built binary into place is discarded.

With `--force` and a directory at <prefix>/bin/<name>, the rename fails but the ledger records the install, 'installed' is printed and the exit status is 0.

Evidence: `let _ = file.rename(part, dest)` is followed unconditionally by record, the success message and Ok(0).

Defence (confirmed-by-reading): The rename result is discarded. The trigger is narrower than stated: cli_ledger.reserved refuses any existing bin/ entry that the ledger does not record, so a directory there reaches the rename only if that name was previously installed (and --force is given).


## [low, confirmed once] tools/kai/cli_fmt.kai:64

A failed write of the formatted file is ignored.

`kai fmt` on a read-only unformatted file leaves it unchanged and exits 0.

Evidence: `let _ = fio.write(file, formatted)` then `true`; the fmt_verb doc (line 203) says 1 when a rewrite fails.

Defence (confirmed-by-running): `kai fmt` on a chmod 444 unformatted file left it unchanged and returned 0.


## [low, confirmed once] tools/kai/cli_info.kai:135

`kai info builtins` ignores the compiler's exit status.

If `kaic2 --builtins-doc-json` fails, a header with an empty table is printed and the exit status is 0.

Evidence: out.fst from cli_proc.capture is never read; line 139 returns Ok(0). The --json branch at line 125 propagates the status.

Defence (confirmed-by-reading): out.fst from capture is never read on the text path, which always returns Ok(0). ensure_built only guards a missing compiler, not a failing dump.


## [low, confirmed once] tools/kai/cli_info.kai:126

`kai info builtins` accepts unknown flags silently.

`kai info builtins --bogus` prints the table and exits 0, while other topics reject unknown flags with status 2.

Evidence: The `_` arm of `match flags` catches any list not starting with "--json".

Defence (confirmed-by-running): `kai info builtins --bogus` printed the table and returned 0, while `kai info pipes --bogus` returned 2.


## [low, confirmed once] tools/kai/cli_info_json.kai:87

A repeated --section selector is reported as a missing section.

`kai info <topic> --json --section X --section X` with X present errors 'no section "X"' and exits 1.

Evidence: wanted_at returns the first matching index, so only that hit is set; the duplicate's hit stays false and lands in `missing` (line 141).

Defence (confirmed-by-running): Passing --section Description twice to `kai info pipes --json` errored 'no section "Description"' with rc 1, while listing Description among the available sections.


## [low, confirmed once] tools/kai/cli_manifest.kai:58

A root-table `name` or `entry` after line 30 is ignored.

A kai.toml with 30 comment lines and then `name = "x"` makes `kai install .` fail with "kai.toml has no 'name'"; a late `entry` silently falls back to main.kai.

Evidence: `root` is never true without a `[package]` header because callers pass in_root=false, so only `nr <= 30` hits count. declared_names still sees the name through root_value.

Defence (confirmed-by-running): A kai.toml with 31 comment lines then `name = "x"` made `kai install ./p15` fail with "has no 'name'". The documented quirk only promises that the first 30 lines count; it does not say later root keys are ignored.


## [low, confirmed once] tools/kai/cli_guard_memo.kai:176

own_report matches the entry name as a substring, so another file's diagnostic can count as the entry's own.

Entry `util.kai` importing a module at `lib/util.kai` whose body emits a warning: the line contains `util.kai:`, so it is cached under the interface key and replayed after the imported body changes.

Evidence: `string.index_of(l, "#{shown}:") |> is_some()` accepts a match anywhere in the line. The module doc (lines 11-15) says reports naming another source must go under the full-source key.

Defence (confirmed-by-reading): own_report uses a substring match on "<shown>:", so `lib/util.kai:` satisfies shown=`util.kai`. The only guard is rc == 0, which a warning passes; guarded() is reached through cli_compile.front_check. I did not reproduce it with a real imported-module warning.


## [low, confirmed once] tools/kai/cli_completions.kai:95

Failures of mkdir_p and copy are discarded and success is reported.

With an unwritable or full install prefix, `kai install` prints `kai: installed zsh completion to <target>` although no file was written.

Evidence: Lines 95-97: `let _ = cli_fs.mkdir_p(...)`, `let _ = cli_fs.copy(...)`, then an unconditional eprint. cli_fs.copy returns false on failure.

Defence (confirmed-by-reading): place() discards mkdir_p and copy results (cli_fs.copy returns Bool) and always prints 'installed'. Its caller in cli_install.kai adds no check. Not run, to avoid writing to a real install prefix.


## [low, confirmed once] tools/kai/cli_build.kai:331

--target is accepted and ignored in report modes.

`kai build --holes --target=wasm32-wasi x.kai` reports on the host target with no error, while -o and --backend are explicitly refused.

Evidence: `report` (lines 182-193) checks o.out and o.backend only; o.target is never read on that path.

Defence (confirmed-by-running): `kai build --holes --target=wasm32-wasi hello.kai` printed '(no typed holes)' and exited 0; report() never reads o.target.


## [low, confirmed once] tools/kai/cli_budget.c:114

try_jobserver does poll then a blocking read on an inherited jobserver pipe.

Under `make -j` with pipe-fd jobserver, if another client takes the token between poll and read, the non-waiting try_take blocks while the process already holds slots, so finished compiles are not reaped and tokens not returned until another token appears.

Evidence: Only the fifo path opens with O_NONBLOCK (line 44); inherited fds (lines 49-53) are used as given.

Defence (confirmed-by-reading): cli_cmodular.pool calls try_take while holding running jobs, and try_jobserver does poll then read on inherited fds as given. It only bites with blocking pipe jobservers, such as macOS's system make 3.81; the fifo path is O_NONBLOCK, and newer make may already set the pipe non-blocking.


## [low, confirmed once] tools/kai/cli_native.kai:194

emit_modular creates a hold directory before checking kaic2's status, and the failure branches never release it.

A modular native build with a compile error (cached=true, rc != 0) takes the Err(1) or NoLlvm branch at lines 206-210 and leaves an empty hold.XXXXXX directory in the shared holds cache on every attempt.

Evidence: Line 194 calls hold_dir when cached, whatever rc is. With rc != 0, listed is [] and held is Some([]). release_hold is called only at lines 197 and 204. emit_whole creates the directory only when rc == 0.

Defence (confirmed-by-running): With installed kai 0.210.2, a modular native build with an undefined name exited 1 and left an empty hold.XXXXXX directory in KAI_HOLD_CACHE_DIR. The Err and NoLlvm branches never call release_hold. The impact is bounded: the daily cache trim rmdirs old empty directories (cli_cache.c trim_files, default 5 days).


## [low, confirmed once] tools/kai/cli_pkg.kai:29

Race in await_lock: a lock released between the failed mkdir and the is_dir test is reported as uncreatable.

Two concurrent kai invocations build a helper. B's dir_create_dir fails because A holds the lock, A removes it, B's is_dir returns false and B dies with 'cannot create build lock'.

Evidence: Lines 27-30 treat mkdir failure plus a missing directory as fatal, with no retry.

Defence (confirmed-by-reading): In await_lock, if the holder removes the lock between the failed dir_create_dir and is_dir, is_dir is false and it dies with 'cannot create build lock'. There is no retry or other guard. The window is tiny and a rerun succeeds. Not reproduced.


## [low, confirmed once] tools/kai/cli_pkg_help.kai:91

`kai add --help` states the wrong cache location on macOS.

On Darwin with KAIKAI_CACHE and XDG_CACHE_HOME unset, the help says ~/.cache/kai/pkg/, but packages are fetched to ~/Library/Caches/kai/pkg.

Evidence: cli_pkg.cache_root calls cli_caches.root("KAIKAI_CACHE", "pkg", t.os), and cli_caches.base returns the Library/Caches path on Darwin.

Defence (confirmed-by-running): `env -u XDG_CACHE_HOME kai add --help` on Darwin prints ~/.cache/kai/pkg/, while cli_caches.base resolves to ~/Library/Caches/kai (also documented in docs/packages.md:576). It is the same item as P508-17.


## [low, confirmed once] tools/kai/cli_runners.kai:104

An empty --iters= value is accepted and ignored instead of rejected.

`kai bench --iters= x.kai` runs with the default iteration count. `--iters=0` and `--iters=abc` are rejected.

Evidence: Line 43 stores "", which is also the 'not given' value, and line 104 validates only when o.iters != "".

Defence (confirmed-by-running): `kai bench --backend=c --iters= x.kai` ran 1000 iterations with exit 0, while --iters=0 exited 2 with the validation error.


## [low, confirmed once] tools/kai/cli_wasi.kai:66

require_switching creates a scratch directory that is never removed.

Every `kai run --target=wasm32-wasi` of a program with fibers leaves a $TMPDIR/tmp.XXXXXXXXXX directory containing engine-probe.

Evidence: cli_fs.scratch_dir is mkdtemp with no cleanup (cli_fs.kai:75-83); only with_scratch removes. The caller already holds a scratch dir it could pass.

Defence (confirmed-by-reading): require_switching calls scratch_dir() (plain mkdtemp, no atexit or cleanup in cli_sys.c) and never removes it. It is reached only for switching modules under `kai run`. Could not run it: wasm-merge is not on PATH. The attempt did make kai download wasi-sdk into my scratch cache, which I deleted.


## [low, confirmed once] tools/kai/cli_toolchain.kai:108

A failed --package-root probe is read as 'flag unsupported', so the flags are silently dropped.

With KAI_CORE_CACHE_DIR unwritable, help.err cannot be opened, the child exits 126, knows is false and a current kaic2 is run without --package-root.

Evidence: cli_sys.c redirect returns -1 and the child does _exit(126); cli_proc.run's status is discarded (line 108) and read_or_empty of the missing file is "".

Defence (confirmed-by-reading): If help.err cannot be opened, redirect fails and the child does _exit(126). The status is discarded, read_or_empty gives "", knows is false and the flags are stripped. It needs an unwritable core cache dir; nothing wrong is persisted.


## [low, confirmed once] tools/kai/cli_usage.kai:143

`kai --version` infers the default backend from the presence of runtime_llvm.bc, which does not decide it.

A libLLVM kaic2 with no runtime_llvm.bc prints `backend: c` although builds run native; a kaic2 without libLLVM with the .bc present prints `backend: native` although builds degrade to C.

Evidence: cli_compile.resolve_backend always defaults to native and degrades only when kaic2 lacks libLLVM; cli_native.whole_link links llvm_c when llvm_bc is empty.

Defence (confirmed-by-reading): default_backend looks only at llvm_bc, while resolve_backend always picks native and degrades only when kaic2 lacks LLVM. Supporting run: the installed libLLVM toolchain with KAI_INCLUDE set to an empty dir prints `backend: c`.


## [low, confirmed once] tools/kai/cli_watch.kai:110

The mtime baseline is taken after the initial build and run, so a save made during them is missed.

Without fswatch, saving the file while the first cycle is still running the program triggers no rebuild until another save.

Evidence: watch calls cycle(s) at line 105 and only then poll(s, cli_sys.mtime(src)); the fswatch reader likewise starts after the first cycle.

Defence (confirmed-by-reading): cycle() builds and runs the program synchronously, and only then is mtime(src) sampled for poll, or the fswatch reader spawned. A save made in between triggers nothing.


## [low, confirmed once] tools/kai/cli_wasm.kai:120

A concurrent first-use SDK fetch makes the losing process fail even though the SDK is installed.

Two `kai build --target=wasm32-wasi` runs start with an empty cache; the second rename onto the now non-empty dir fails and it dies with 'cannot install the wasi-sdk'.

Evidence: `moved` is false when rename fails and there is no re-check of dir/bin/clang before cli_err.die (lines 120-126).

Defence (confirmed-by-reading): fetch has no lock and no re-check of dir/bin/clang when the rename fails, so it dies. A scratch rename onto a non-empty directory fails with ENOTEMPTY. It happens only on concurrent first use, and a retry succeeds.


## [low, confirmed once] tools/kai/cli_test_help.kai:141

The check help says each block runs 'KAI_CHECK_ITERS times (default 100)', which reads as an overridable setting. KAI_CHECK_ITERS is an unconditional C macro and no environment variable of that name is read.

A user who sets KAI_CHECK_ITERS=1000 before running property checks still gets 100 iterations, with no warning.

Evidence: stage2/runtime/harness_extra.h:189 is `#define KAI_CHECK_ITERS 100` with no #ifndef and no getenv. The neighbouring KAI_CHECK_SHRINK_ITERS (same file, around line 450) is read from the environment. Found by reading the code, not by running it.

Defence (confirmed-by-running): With the installed kai 0.210.2, KAI_CHECK_ITERS=7 kai check on a one-check program still printed 'always: 100 iter, OK'. stage2/runtime/harness_extra.h:189 is an unconditional #define with no getenv. The help text never calls it an environment variable, so the defect is misleading wording ('KAI_CHECK_ITERS times (default 100)') that suggests it can be overridden.
