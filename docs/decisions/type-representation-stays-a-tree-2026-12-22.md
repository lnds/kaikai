# Decision: `Ty` stays a tree of heap cells

**Date:** 2026-12-22
**Issue:** #3683
**Status:** accepted; the flat type table is not built

## Context

Every inferred type is a tree of `Ty` cells and every expression points at one.
The proposal was to make a type an index into a flat table, to cut allocation
and reference counting across the compiler and to make a restored typed module
cheaper than inferring it. `Ty` appears in more than 130 compiler modules, so
the change was gated on one measurement: how many `Ty` cells a self-compile
allocates, and what share of the time they are.

## Measurement

`kaic2` compiling `stage2/main.kai` to C, `KAI_THREADS=1`, Apple M3 Max, built
with `-O1` from the C the 0.210.1 release emits for this tree. The counts come
from a copy of the runtime with a counter per constructor tag. Every probe
emitted the same C as the uninstrumented build.

| self-compile | types | whole program | share |
|---|---:|---:|---:|
| `Ty` cells allocated | 5.72 M | 587.4 M | 0.97 % |
| … plus list cells of types, `Some(Ty)`, `Row`, `Label` | 14.99 M | 587.4 M | 2.6 % |
| increments on `Ty` cells | 43.9 M | 4053.9 M | 1.1 % |
| … plus list cells of types and `Some(Ty)` | 78.1 M | 4053.9 M | 1.9 % |

On `tools/kai`, a mid-size program, `Ty` cells are 0.6 % of allocations.

Two measurements of cost:

- **Building every `Ty` cell twice** (allocate, fill, count its children, drop)
  raises the self-compile by **0.44 %**: 349.9 G to 351.5 G instructions, means
  of three alternating rounds of `tools/cost-ab.sh` whose ranges do not overlap.
  The empty program does not move.
- **Sampling** puts 6.3 % of the time in functions that take or return a type, a
  row or a label, or are named after one, everything they call in the runtime
  included. Allocating and freeing is 1.8 % of the total there, against 30.6 %
  for the whole program. The share is concentrated in inference: windows inside
  that pass reach 37–40 %, and the pass is 6.9 s of 46.3 s.

The 6.3 % is approximate. A `Ty` freed or counted while an expression is dropped
or rebuilt is charged to the expression's function; the allocation and increment
counts above bound that part. Nor would a table save all of the 6.3 %: those
functions would still walk, compare and substitute types.

The ticket's allocation figure is real, but it belongs to the rest of the
compiler: the expression tree, lists, records and strings.

## The typed-module cache

The other motive has moved since #2898 measured it. Same self-compile, run with
`--user-cache` and the core cache, one run each:

| self-compile | instructions | against no cache |
|---|---:|---:|
| no cache | 354 G | |
| cold | 385 G | about +9 % |
| warm | 306 G | about −13 % |

#2898 measured −2.9 % for the warm row. The warm run has every cache layer on
(core parse, user parse, typed cut), and the typed cut's part of the saving was
not isolated. What bears on types is the decoding: of the samples of the warm
run, decoding blobs of every kind is 3.9 % and decoding types is 1.0 %, so a
table that decoded for free would save about one point.

## Decision

`Ty` stays as it is. A rewrite across more than 130 modules cannot repay a cost
this size, and the table would add its own: an insert per type, a table to pass
to every reader, and rows to keep alive.

## What would reopen it

- Checking function bodies in parallel, where a table per body is a way to share
  nothing between threads. That is an argument about concurrency, not about the
  cost measured here. Bodies are now typed in parallel without it, over frozen
  tables: [the note](function-bodies-typed-in-parallel-2026-12-25.md).
- A profile in which the share of types is several times larger.

Nothing here measures a flat expression tree.
