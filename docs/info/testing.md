# testing

Test blocks, assertions, benchmarks, property checks.

## Description

Testing is a LANGUAGE BUILT-IN, not a stdlib library. `test`,
`bench`, `check`, and `assert` are keywords. The `kai test` driver
compiles the source with a flag that includes the test blocks and
produces a test runner binary.

`assert` takes a boolean expression; on false it records a failure
with the expression's source text and line. There is no special
matcher DSL — `assert x == 42` is enough. `assert` belongs inside
`test` and `bench` bodies; `check` bodies are different (see below).

## Driver commands

```text
kai test [<spec>|./...]            # run tests
kai test --json [<spec>|./...]     # machine-readable results
kai test --only <id> [<spec>|./...]  # run named blocks (repeatable)
kai test --json --coverage [<spec>]  # + the lines each block ran, and could run
kai test --json --list [<spec>]    # the blocks a run holds, nothing runs
kai test --json --deps [<spec>]    # + the files each test file is built from
kai test -j <n> [<spec>|./...]     # up to n builds at once
kai bench [<spec>] [--iters N] [-j <n>]  # run benchmarks
kai check [<spec>]                 # run property blocks
kai check --json [<spec>]          # machine-readable results
kai check --only <id> [<spec>]     # run named blocks (repeatable)
kai check --json --list [<spec>]   # the blocks a run holds, nothing runs
kai check --json --deps [<spec>]   # + the files each file is built from
kai check -j <n> [<spec>]          # up to n builds at once
```

## Whose blocks run

A run holds the blocks of the package under test and no other. A
module imported from the stdlib or from a dependency, directly or
through another, never adds its blocks to a run: they belong to that
module's own suite, and run when it is the one under test.

Every file that declares blocks is the root of one test binary and
runs its own blocks alone, reported under its own file. A module's
blocks therefore run once, however many files import it: a
`*_test.kai` or `tests/` file links the modules it imports without
their blocks, as does the entry. With no `kai.toml`, a file's package is
the modules it imports from its own directory.

`kai bench` and `kai check` follow the same rule.

## Tests

```kaikai
fn double(n: Int) : Int = n * 2

test "double doubles" {
  assert double(0) == 0
  assert double(7) == 14
  assert double(0 - 3) == 0 - 6
}

fn main() : Int = 0
```

### Effects in test bodies

A `test` / `bench` / `check` body has no effect row and cannot
declare one. It absorbs what a program entry may carry: the
default-handled builtin effects (`Stdout`, `File`, `Clock`, …) plus
the compiler-synthesised `Ffi` capability — so a test can call an
`extern "C"` fn or a `/ Ffi` wrapper directly. A user-declared
effect has no handler at the runner's entry; handle it inside the
body (`handle { ... } with MyEff { ... }`).

The same move keeps a test from performing an effect it would rather
not: install your own handler over the code under test. An actor's
mailbox is the main case — a scripted `Actor[msg]` handler feeds
messages and expires deadlines without waiting (`kai info actors`
§*Testing: the mailbox is a handler*). A handler clause must return,
so a fake cannot emulate *blocking*: a mailbox can be replaced because
it is the thing that waits, but a fake pipe cannot say "nothing yet",
since `Ok("")` from `read_stdout` already means EOF. Where the OS
boundary is what is under test, a real subprocess remains the
instrument.

## Property checks

```kaikai
fn double(n: Int) : Int = n * 2

check "double of double is times 4" with n: Int {
  double(double(n)) == n * 4
}

fn main() : Int = 0
```

A `check` body is a **Bool expression**, not a statement block:
the runner generates inputs for the `with`-clause params, evaluates
the body, and treats `true` as the property holding for that
sample. Do not use `assert` inside `check` — `assert` is a statement
with no value, so the body has nothing to witness and the runner
records a counterexample on every iteration. Express the property
directly: `n + 1 == 1 + n`, `not p(x) or q(x)`, etc.

Shrinking is built in. On failure, the runner reports the minimal
counterexample.

## Benchmarks

```kaikai
fn fib(n: Int) : Int = if n < 2 { n } else { fib(n - 1) + fib(n - 2) }

bench "fib 10" {
  fib(10)
}

fn main() : Int = 0
```

The driver runs N iterations (default 1000, override `--iters` or
`KAI_BENCH_ITERS`) and reports median and MAD.

## Walking a workspace

`kai test ./...` walks every `kai.toml` under cwd and runs each
package's tests.

## `*_test.kai` files

In package mode (`kai test`, `kai test .`, `kai test ./<sub>`, and
each package `./...` visits), every `*_test.kai` file the package
owns runs as its own test binary — nothing needs to import it. Test
files are leaves by nature, so reachability from the entry point
plays no part in whether they run.

`kai check` and `kai bench` discover the same files: one convention
serves all three keywords, so a `*_test.kai` need not be split per
keyword to be found.

A package with no entry point — a library — runs its tests the same
way. Since reachability plays no part, an entry is not needed to
find them: `kai test`, `kai test .` and each package `./...` visits
run the suite, and only the entry binary is skipped. `kai build` and
`kai run` still require an entry, having nothing to build without
one.

The test files of one directory build as ONE binary that runs once
per file, so a package is compiled once rather than once per file.
Each file is first checked on its own, as the root it is when built
alone, and a file that does not check fails with its own error, after
the files before it ran. A file's run is exactly the blocks its own
build would run, in the same order. As in every test build, the runner
is the binary's entry point: a test file's own `main` stays a function
its blocks can call, typed as when the file is built as a program.
Files that each check alone but cannot build together fail the run
with the shared build's error before any test runs: two test files
declaring the same `impl`, for example. Move what they share into a
module both import.

`kai test` runs these builds in parallel — one per CPU by default
(at most one per 3 GiB of memory),
`-j <n>` (`--jobs <n>`) to bound it — and runs the binaries one at a
time, in order. A build that ends leaves its place to the next at once.
A file loads and types the modules it reaches, and what one build typed
the next ones read from the package's cache. Each file's check output prints right before its
results, so the output and the exit status are the same at any job
count.

`kai check` builds and runs the same way: files grouped by directory,
builds in parallel under `-j`, binaries one at a time, since a property
may touch a file or a port as a test may. `kai bench` also builds in
parallel, but each file is a binary of its own and the benches start
only when no build is in flight, so nothing else of the run takes the
CPU from them.

A file outside the import graph that declares blocks, is not named
`*_test.kai` and that no file of the package imports has nothing to run
it, so the driver warns, naming the file. A package with no blocks of the kind being run also
warns instead of passing silently — `0/0 checks passed` no longer
stands in for "found nothing to run".

## The `tests/` directory

When a package (a directory with `kai.toml`) carries a sibling
`tests/` directory, `kai test .` compiles and runs every `*.kai`
file under `tests/` in addition to the entry point. Each test file
becomes its own test binary; imports inside the file resolve to
the parent package's modules via sibling resolution — no extra
`kai.toml` inside `tests/`.

```text
mypkg/
  kai.toml             # name = "mypkg"
  main.kai
  mathlib/adder.kai    # pub fn add, pub fn double
  tests/
    test_adder.kai     # `import mypkg.mathlib.adder`
```

```sh
kai test .             # runs main.kai's blocks + tests/*.kai
```

Files inside `tests/` follow the same rules as a top-level test
file: at least one `test "..." { ... }` block plus an
`fn main() : Int = 0` placeholder (a test build starts the test
runner, not `main`, which a block may still call). Non-`*.kai` files
(fixtures, golden files) under `tests/` are ignored by the runner.

## Machine-readable results

`kai test --json` writes NDJSON to stdout — one record per block,
then a summary — instead of the human report. A block's own output
moves to stderr, so the stream stays parseable.

```text
{"type":"test","id":"tests/planner_test.kai:orders sites","file":"tests/planner_test.kai","line":18,"status":"pass","duration_ms":3}
{"type":"test","id":"tests/planner_test.kai:drops sites","file":"tests/planner_test.kai","line":31,"status":"fail","duration_ms":2,"message":"assertion failed"}
{"type":"summary","passed":41,"failed":1,"duration_ms":812}
```

An `id` is `<file>:<test name>`, the file relative to the directory
`kai test` runs in, and is stable across runs while the block's name
and file hold. Under `./...` that directory is where the walk starts,
so every package's ids carry its directory and stay distinct.

`--only <id>` runs just the named blocks, spelled as `--json` emits
them, and repeats to name several. A file that holds none of them is
neither checked nor built, so its errors do not reach the run. The exit code covers the selected
set; an `--only` that matches nothing is an error, not an empty pass.

```sh
kai test --json .
kai test --only 'tests/planner_test.kai:orders sites' .
kai test --json --only 'planner/tests/planner_test.kai:orders sites' ./...
```

`kai check` takes `--json` and `--only` too, with ids spelled the same
way. Its records have type `check`, and a failed one carries the
counterexample as its message:

```text
{"type":"check","id":"ops_test.kai:n is small","file":"ops_test.kai","line":3,"status":"fail","duration_ms":0,"message":"counterexample at iter 0: n=46, shrunk to n=23"}
```

A file's checks draw their values from one sequence, so a check selected
by `--only` without the ones before it is tried on other values than in
the whole run.

## Listing a suite and its sources

`kai test --json --list` prints the `test` records a run would report,
without building or running anything: each runner's file is parsed, not
compiled. The records carry `id`, `file` and `line` (no `status`), spelled
as a run spells them, so the two join on `id`. `--only` narrows the list;
one that matches nothing is exit 1.

`--deps` adds a `deps` record per test file: the files the compiler reads
to build it, from the same import resolution a build runs.

```text
{"type":"deps","file":"tests/planner_test.kai","sources":["kai.toml","src/listing.kai","src/planner.kai","tests/planner_test.kai"],"external":["/usr/local/share/kaikai/stdlib/encoding/json.kai"]}
{"type":"test","id":"tests/planner_test.kai:orders sites","file":"tests/planner_test.kai","line":18}
```

`sources` holds the package's own files (the test file, the manifest,
every module it imports transitively), sorted, spelled as a block `id`
spells its file. `external` holds the rest (stdlib modules, dependencies)
as absolute paths, so a consumer can fingerprint them or ignore them.
`--deps` alone adds the records to a normal run; with `--list` nothing
runs. Both need `--json` and work under `./...`.

`kai check` takes both. Its list holds `check` records, those of the law
checks a file's impls bring included.

```sh
kai test --json --list .
kai test --json --list --deps .
kai test --json --deps .
```

## Per-block coverage

`kai test --json --coverage` follows each block's record with the
source lines the block ran, under the same `id`:

```text
{"type":"test","id":"tests/a_test.kai:adds","file":"tests/a_test.kai","line":3,"status":"pass","duration_ms":0}
{"type":"coverage","id":"tests/a_test.kai:adds","lines":{"src/a.kai":[3,4,9]}}
```

Only the package's own sources count: its test files, the stdlib and
dependencies never appear. A file is spelled as a block id spells its
own, and a block that ran none of the package's lines reports
`"lines":{}`. The coverage build instruments the package code, so it
never shares a cached build with a plain run. It composes with `--only`
and with both backends; `--coverage` without `--json` is an error.

One more record per run lists the lines that could be reported, for
every source file of the package, spelled and numbered as above:

```text
{"type":"coverable","lines":{"src/a.kai":[3,4,9,12],"src/types.kai":[]}}
```

A file no test imports is listed too. The lines of a file that are in no
block's `coverage` record are the uncovered ones. Under `./...` the one
record spans every package of the walk. A source file that does not parse
fails the run, and no `coverable` record is written.

```sh
kai test --json --coverage .
kai test --json --coverage --only 'tests/a_test.kai:adds' .
```

A cancellation that escapes a block (`Cancel.raise` with no handler, or
a nursery re-raising a child's cancellation) fails that block like a
failed assertion: the next blocks run, the summary prints, the exit
status is 1, and `--json` records the block as `fail`.

## Exit codes

```text
0   all blocks passed (or none defined)
1   one or more failures, a compile error, or --only matched no block
```

## NOT IN KAIKAI

- xUnit-style fixtures (`setUp`, `tearDown`). Use a fn that
  returns the fixture; call it from each test.
- Async test wrappers. Use `Spawn` inside the test body.
- Mocking frameworks. Pass fakes explicitly or use handler
  substitution (replace the real `Logger` handler with a recording
  one in the test scope).
- Snapshot testing.

## See also

`kai info effects` (handler substitution for fakes),
`kai info holes` (typed holes for incremental TDD)
