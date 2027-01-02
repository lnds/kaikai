# Run speed: idiomatic kaikai against Rust

How fast does everyday kaikai run, written the way a newcomer following the
docs would write it, next to the same program written the usual way in Rust?

```sh
benchmarks/run-speed/bench.py --kai bin/kai --work /tmp/run-speed
benchmarks/run-speed/bench.py --kai <prefix>/bin/kai --cases option,result --runs 9
```

Needs `rustc` on the path. `--cases`, `--tools` and `--runs` narrow the run;
the work directory keeps the binaries and `results.json`. The whole suite takes
a few minutes. It is not part of CI: run it by hand to compare two compilers,
on a machine that is otherwise idle if wall times matter.

## What is reported

Each case is a pair, `programs/<case>.kai` and `programs/<case>.rs`, built with
`kai build` (the default profile), `kai build --release` and `rustc -O`. All
three must print the same, or the run fails.

- **Wall ms**: min and median of the runs; ratios are of the medians. Process
  start is included, so a case where Rust takes a few milliseconds understates
  the ratio.
- **Instructions retired**: one extra run under `/usr/bin/time -l` (macOS) or
  `perf stat` (Linux, when the kernel allows it). Much steadier than wall time
  on a busy machine.
- **Allocations and increfs**: one extra run with `KAI_TRACE_RC=1`, the
  runtime's own ledger. It counts cells, not the bytes inside them.
- **Max RSS**.

Compare kaikai with itself across compilers by instructions; compare with Rust
by both. `rustc` removes work that the inputs do not force, so the Rust sources
hide their sizes behind `black_box`.

## The cases

| case | what it stands for |
|---|---|
| `append` | building a list with `xs ++ [x]` in a loop |
| `char_scan` | filtering the characters of a text |
| `closures` | a capturing closure passed to a higher-order function |
| `fibers` | ten thousand concurrent tasks (Rust: OS threads) |
| `hashmap` | `HashMap[Int, Int]` put and get |
| `index` | reading a sequence by position |
| `int_arith` | integer arithmetic in a tail-recursive loop |
| `interpolation` | many short strings made with `#{...}` |
| `interpreter` | a small evaluator over a sum type |
| `json_tree` | building, rendering and walking a JSON-like tree |
| `map` | the ordered `Map[Int, Int]` (Rust: `BTreeMap`) |
| `option` | `Option[Int]` returned and defaulted with `??` |
| `pipeline` | filter, map and sum with pipes (Rust: lazy iterators) |
| `println` | one line per call (Rust's `println!` also locks and flushes) |
| `real_arith` | floating-point arithmetic |
| `record_update` | a record updated on every step of a loop |
| `recursion` | plain recursive calls |
| `result` | `Result` chained with `!` |
| `set` | `Set[Int]` insert and membership (Rust: `HashSet`) |
| `sort` | sorting integers |
| `startup` | printing one line |
| `string_concat` | appending to a string in a loop |
| `string_match` | `match` on string literals |
| `tuples` | a tuple returned and destructured |
| `var_while` | `var` and `while` |
| `vec_field` | updating a `Vec` held in a record field |
| `vec_records` | reading records out of a `Vec` |

The Rust side is what a Rust programmer would reach for, not a transliteration:
a `Vec` where kaikai uses a list, iterators where kaikai uses pipes. The kaikai
side is the first spelling, not the fastest one. A change that makes a faster
spelling the obvious one may update the program, and should say so.
