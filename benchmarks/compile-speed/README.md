# Compile speed: kaikai, Rust and Go

How long does each toolchain take to build the same program, from scratch and
after an edit?

```sh
tools/install.sh <tree> <prefix>   # or any installed kaikai
benchmarks/compile-speed/bench.py --kai <prefix>/bin/kai --work /tmp/compile-speed
```

Needs `cargo`, `rustc` and `go` on the path. `--sizes`, `--runs` and `--tools`
narrow the run. The work directory keeps the generated sources and
`results.json`, which also has CPU seconds of the whole process tree.

## The program

`generate.py <out> <lines>` writes the same program three times. Modules of
about 200 lines import one to four earlier ones, and all import a `base` module.
Each has a record, a sum type, generic functions, closures over lists, string
work, loops and calls into the modules it imports. The three binaries must
print the same number after every build that is timed for an edit, or the run
fails.

Hello world is what a newcomer writes and builds without a warning. The larger
programs deliberately keep the deprecated `string_length`, so their modules
warn: they guard the cost of rebuilding a project that has warnings. Keep it
when you change the generator.

Where the languages differ, each gets its usual form:

| | kaikai | Rust | Go |
|---|---|---|---|
| module | a file | a file, all in one crate | a package |
| sum type | sum type | `enum` | interface and type switch |
| list work | `map`, `filter`, `foldl` on lists | iterators on `Vec` | generic helpers on slices |
| loop | tail recursion | `while` | `for` |

The same program takes about a quarter more lines in Rust and in Go, so the
line counts of all three are in the table.

## The cases

- **scratch**: toolchain and standard library warm (each cache has built hello
  world), nothing of the program built.
- **no change**: the same build again.
- **first leaf edit**: a string literal changes inside a function of a module
  that only `main` imports, right after a build from scratch.
- **leaf edit**: the edits of that module after the first one.
- **base edit**: the same in `base`, which every module imports.

The number in parentheses is billions of instructions retired by `kai` and
`kaic2` (macOS only); the C compiler that links is not in it. It comes from one
extra pass that is not timed, so no wrapper adds to kaikai's wall times.

## What the profiles mean

`kai build`, `cargo build` and `rustc` are the builds used while editing;
`kai build` is the debug profile, `kai build --optimized` the optimised one.
`go build` has a single profile, and it is an optimised one. Compare
`kai build --release` with `cargo build --release` and `rustc -O`. `rustc` has
no incremental state here: every build is a full one, so only scratch is timed.
