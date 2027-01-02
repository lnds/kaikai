# Run speed: idiomatic kaikai against Rust

How fast does everyday kaikai run, written the way a newcomer following the
docs would write it, next to the same program written the usual way in Rust?
Both toolchains are compared twice: as they come (`kai build` against
`cargo build`) and optimized (`kai build --release` against `rustc -O`).

```sh
benchmarks/run-speed/bench.py --kai bin/kai --work /tmp/run-speed
benchmarks/run-speed/bench.py --kai <prefix>/bin/kai --cases option,result --runs 9
```

Needs `rustc` on the path. `--cases`, `--tools` and `--runs` narrow the run;
`--build-runs` times each build more than once. The work directory keeps the
binaries and `results.json`. The whole suite takes several minutes. The
`run-speed` job of `daily.yml` runs it once a day and keeps the tables as the
`run-speed` artifact; no pull request runs it. Run it by hand to compare two
compilers, on a machine that is otherwise idle if wall times matter.

## What is reported

Each case is a pair, `programs/<case>.kai` and `programs/<case>.rs`, built four
ways: `kai build` (the default profile), `kai build --release`, `rustc -O` and
`rustc dev`. The last one calls `rustc` with the flags `cargo build` passes in
its dev profile (opt-level 0, debug info, incremental; debug assertions and
overflow checks follow from opt-level 0), so no cargo project is needed. All
four must print the same. A case that fails to build or to agree is listed at
the end and the run exits with an error, after measuring the rest.

- **Wall ms**: min and median of the runs; ratios are of the medians. Process
  start is included, so a case where Rust takes a few milliseconds understates
  the ratio.
- **Instructions retired**: one extra run under `/usr/bin/time -l` (macOS) or
  `perf stat` (Linux, when the kernel allows it), else valgrind if installed.
  Much steadier than wall time on a busy machine.
- **Allocations and increfs**: one extra run with `KAI_TRACE_RC=1`, the
  runtime's own ledger. It counts cells, not the bytes inside them.
- **Max RSS**.
- **Compile time**, wall and CPU, of one program from scratch. A kaikai build
  starts from the cache that building hello world leaves behind, and a Rust dev
  build from an empty incremental directory; nothing of the program is cached.
  "Compile + run" adds the run of the default pair: what `kai run` and
  `cargo run` cost after an edit, without cargo's own overhead.

Compare kaikai with itself across compilers by instructions; compare with Rust
by both. `rustc` removes work that the inputs do not force, so the Rust sources
hide their sizes behind `black_box`.

## The cases

| case | what it stands for |
|---|---|
| `append` | building a list with `xs ++ [x]` in a loop |
| `char_scan` | filtering the characters of a text |
| `closures` | a capturing closure passed to a higher-order function |
| `deep_recursion` | recursion over a list, not in tail position |
| `derive` | derived equality and hash of a record |
| `effect_op` | a user effect performed on every step |
| `fibers` | ten thousand concurrent tasks (Rust: OS threads) |
| `fibers_shared` | tasks reading the same list (Rust: scoped threads borrowing) |
| `generic` | generic functions bounded by a protocol |
| `hashmap` | `HashMap[Int, Int]` put and get |
| `index` | reading a sequence by position |
| `int_arith` | integer arithmetic in a tail-recursive loop |
| `interpolation` | many short strings made with `#{...}` |
| `interpreter` | a small evaluator over a sum type |
| `json_tree` | building, rendering and walking a JSON-like tree |
| `list_build` | prepending to a list, reversing and folding it |
| `list_records` | building a list of records and adding their fields |
| `map` | the ordered `Map[Int, Int]` (Rust: `BTreeMap`) |
| `option` | `Option[Int]` returned and defaulted with `??` |
| `pipeline` | filter, map and sum with pipes (Rust: lazy iterators) |
| `println` | one line per call (Rust's `println!` also locks and flushes) |
| `read_file` | reading a file and parsing its lines |
| `real_arith` | floating-point arithmetic |
| `record_update` | a record updated on every step of a loop |
| `recursion` | plain recursive calls |
| `result` | `Result` chained with `!` |
| `set` | `Set[Int]` insert and membership (Rust: `HashSet`) |
| `sieve` | writing through a mutable `Array[Bool]` |
| `sort` | sorting integers |
| `startup` | printing one line |
| `state_effect` | a running total in the `State` effect |
| `string_concat` | appending to a string in a loop |
| `string_literal` | a string literal evaluated on every step |
| `string_match` | `match` on string literals |
| `tuples` | a tuple returned and destructured |
| `var_while` | `var` and `while` |
| `vec_field` | updating a `Vec` held in a record field |
| `vec_records` | reading records out of a `Vec` |
| `word_count` | counting words in a `Map[String, Int]` (Rust: `HashMap`) |

The Rust side is what a Rust programmer would reach for, not a transliteration:
a `Vec` where kaikai uses a list, iterators where kaikai uses pipes. The kaikai
side is the first spelling, not the fastest one. A change that makes a faster
spelling the obvious one may update the program, and should say so.
