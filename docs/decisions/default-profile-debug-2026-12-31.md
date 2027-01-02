# Decision: the debug profile is the default

**Date:** 2026-12-31
**Status:** accepted

## The three profiles

| Profile | Flag | Code | Debug info | Used for |
|---|---|---|---|---|
| debug | `--debug`, or none | `-O0`, few generic copies | DWARF to `.kai` lines | the edit loop |
| optimized | `--optimized` | `-O2` | none, symbols kept | running a program you still work on |
| release | `--release` | `-O2`, stripped, LTO on the C backend | none | shipping |

`kai build` and `kai run` default to debug, on both backends. Before, `kai
build` defaulted to the optimized profile and `kai run` to level 1.

## Why

The default build is the one in the edit loop, where compile speed matters
most. `go build` sets the expectation: it compiles fast without being asked.
Optimising a program costs several times the compile work of everything else
in a build. To ship, pass `--release`, which is unchanged.

## Choosing without a flag

- `KAI_PROFILE=debug|optimized|release` names the profile. The Makefiles and
  CI workflows export `optimized`, so the gates keep measuring optimised code.
- A `KAI_NATIVE_OPT` or `KAI_C_OPT` level above 0 asks for an optimised build.
- A `--target=wasm32-*` build stays optimised: module size and the host's own
  stack make unoptimised wasm a poor default.
- `kai install` and the builds of kai's own tools pass `--optimized`.

## Stack depth

Every profile reserves a main stack of 128 MiB, reserved and not committed.
The debug profile needs it because unoptimised frames are larger; giving the
optimised profiles less would let a recursion complete in the edit loop and
overflow in the shipped program, so the budget is one. An optimised build
then reaches at least as far as a debug one wherever its frames are no
larger. Spawned fibers keep 8 MiB, so recursion inside a fiber reaches less
far in a debug build. A function LLVM turns into a loop only when optimising
(`1 + count(n - 1)`) has bounded depth in a debug build.

## Cost, compiling

`benchmarks/compile-speed`, median of 3, Apple M3 Max, load average 13; wall
time and instructions retired by `kai` and `kaic2`.

| program | toolchain | scratch | leaf edit | base edit |
|---|---|---|---|---|
| hello | `kai build` | 204 ms (2.5 G) | 116 ms | - |
| hello | `kai build --optimized` | 163 ms (2.4 G) | 117 ms | - |
| hello | `kai build --release` | 186 ms (2.5 G) | 137 ms | - |
| hello | `go build` | 126 ms | 146 ms | - |
| 10k lines | `kai build` | 0.86 s (34 G) | 254 ms | 309 ms |
| 10k lines | `kai build --optimized` | 1.88 s (117 G) | 445 ms | 2.12 s |
| 10k lines | `kai build --release` | 2.07 s (117 G) | 589 ms | 2.10 s |
| 10k lines | `go build` | 611 ms | 251 ms | 534 ms |
| 100k lines | `kai build` | 5.36 s (309 G) | 1.11 s | 1.13 s |
| 100k lines | `kai build --optimized` | 15.96 s (1161 G) | 1.12 s | 16.26 s |
| 100k lines | `kai build --release` | 15.81 s (1161 G) | 1.39 s | 19.20 s |
| 100k lines | `go build` | 5.23 s | 602 ms | 4.89 s |

## Cost, running

Instructions retired by programs under `benchmarks/`, same machine.

| program | debug | optimized | release |
|---|---|---|---|
| `ghc/fib` | 0.90 G | 0.28 G | 0.28 G |
| `ghc/lists` | 6.54 G | 5.85 G | 5.85 G |
| `ghc/rbtree` | 6.24 G | 1.28 G | 1.28 G |
| `ghc/strings` | 0.64 G | 0.62 G | 0.62 G |
| `filter-acc` | 5.39 G | 4.08 G | 4.08 G |
| `string-builder` | 0.15 G | 0.12 G | 0.12 G |
| `hashmap` | 17.41 G | 4.65 G | 4.67 G |

## Known limits

On macOS two debug builds of the same sources differ in the link's UUID, which
follows the paths of the objects in the debug map. Byte identity across builds
is a property of the optimized and release profiles.

A debug build's core objects name the standard library's sources by path, so a
release's prepared files cannot supply them: the first debug build on a machine
compiles the core once.
