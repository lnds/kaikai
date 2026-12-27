# Decision: typed modules are not cached

**Date:** 2026-12-27
**Issue:** #3743
**Status:** accepted; the cache and its code are removed

## Context

Next to the parsed modules, a build stored each module's typed declarations
(`tm-*`) and the typed form of each of their groups (`tg-*`), and restored
them when neither the module nor an interface it read had changed. The aim was
a faster build after an edit.

Function bodies are now
[typed in parallel](function-bodies-typed-in-parallel-2026-12-25.md). Computing
the keys, restoring the blobs and writing new ones is serial.

## What was compared

`tools/edit-cost.py`: `kai build`, native, of generated packages, with a new
edit to one function body each round; the same builds with `KAI_CACHE=0`
alternate with them. Apple M3 Max, 16 cores, under heavy load from other work,
so the fastest round says more than the median. Before is 0.211.0; after is the
same tree without the typed cache.

| Package | | default, fastest | `KAI_CACHE=0`, fastest | difference |
|---|---|---:|---:|---:|
| 777 lines, 5 rounds | before | 0.39 s | 0.38 s | +2.7 % |
| | after | 0.36 s | 0.39 s | −8.2 % |
| 11 721 lines, 5 rounds | before | 2.58 s | 2.24 s | +15.3 % |
| | after | 2.27 s | 2.46 s | −7.5 % |
| 111 901 lines, 3 rounds | before | 30.26 s | 27.47 s | +10.2 % |
| | after | 43.39 s | 43.84 s | −1.0 % |

Compare across a row, not down a column: the load changed during the run.
Issue #3743 has the same loss on a 12-CPU Linux machine: 20.3 s against 19.4 s
on 95 000 lines, 50.7 s against 42.9 s on the compiler.

What each package left in the shared cache after those builds:

| Package | before | of it typed | after |
|---|---:|---:|---:|
| 777 lines | 3.5 MB | 0.5 MB | 3.0 MB |
| 11 721 lines | 10.2 MB | 4.1 MB | 6.1 MB |
| 111 901 lines | 63.0 MB | 35.5 MB | 27.5 MB |

## Decision

The typed cache won at no size, so there is no rule to keep for some packages:
it is gone, with its keys, its codec and its tests. The cache of parsed
modules, the object caches and the memo of linked binaries stay.

`tools/edit-cost.py` is the gate: a default build after an edit may not be
slower than one with `KAI_CACHE=0`. A new cache layer has to pass it.
