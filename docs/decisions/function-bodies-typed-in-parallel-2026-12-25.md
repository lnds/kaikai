# Decision: function bodies are typed in parallel over frozen tables

**Date:** 2026-12-25
**Issue:** #3684
**Status:** accepted

## Context

A body's inference reads signatures, not other bodies, and `infer_decl`
already returned one self-contained result per declaration: typed tree,
diagnostics, holes, call sites and op resolutions, with a substitution of its
own. What was missing is a way to let several threads read the environment.
Reference counts are not atomic, so a value never crosses a thread by pointer:
a fiber gets a copy of what it captures.

## What was compared

`kaic2 --check stage2/main.kai`, Apple M3 Max with 16 cores, 8 threads, on a
loaded machine.

| Way to share | Cost |
|---|---|
| A copy per worker (what `Spawn.spawn` does) | 1.2-1.4 s to copy what **one** body's task reaches, and a peak near 2 GB with that single copy made |
| Freeze: mark every reachable cell immortal | 98 ms once for 5.3 M cells; 0.03-3.4 ms for each later wave |
| A type table per body | not built: it removes sharing of types only, and the environment and the declarations would still need one of the two rows above |

An immortal cell's count is never written, so threads that read one do not
contend, and nothing in the 130 modules that use `Ty` changes. `Ty` stays a
tree, as [the note on its representation](type-representation-stays-a-tree-2026-12-22.md)
left it.

## Decision

- **`__par_map(xs, f)`** (`stage2/runtime/par_map.h`) freezes `xs` and `f`,
  runs `f` on every scheduler thread and returns the results in input order.
  The results are not copied: they are built by fibers that have ended when
  the caller reads them, so the caller is their only owner. At one thread it
  is `map`, and nothing is frozen.
- **Order.** The signatures of every module are folded first, in program
  order. Bodies then go in waves over all modules at once
  (`compiler.infer_waves`): a private fn that leaves its row out is typed
  after every such fn it calls, a recursive group is one task, and the other
  bodies of a module join the wave after its last one. A module that declares
  a default wrapper is typed during the fold, because its importers read the
  row its body gives.
- **Merging.** A result carries its declaration's position, so diagnostics,
  holes and call sites come out in source order. Bodies mint no symbol ids and
  request no instances: monomorphisation reads the merged call sites later.
- **Batches.** None. A worker claims the next task with one atomic add, so an
  expensive body holds up no other. Under 64 tasks a wave runs on the calling
  thread: starting the threads broke even at about 30 bodies and saved time
  from 60.

- **Stored groups.** A module that misses the typed cut looks each body up in
  its last build (`compiler.group_memo`). The keys read tables that fill as
  they are asked, so they are computed on the calling thread before each wave
  and the results are recorded there after it; the threads only read the old
  blob or type. The members of a recursive group change keys by round, so with
  stored groups they are typed on the calling thread.

The waves are the same at every thread count. `tools/check-threads-gate.sh`
holds the emitted C, the diagnostics and the holes equal at 1, 4 and 16.

## What it costs

Frozen values are never freed. A full compile of the compiler to C peaks at
1626 MB at one thread and 1765 MB at eight; the release before it, at 1785 MB.

An incremental build holds the old blobs and the results of every module it
types until all are typed. After a one-function edit of the compiler's own
package, at eight threads, it peaks at 2.6 GB, against 1.9 GB when modules were
typed and published one by one.

## What stays serial

Parsing, scoping and name resolution, which are now most of `--check`; within
inference, the fold of the signatures and the program-wide tables it starts
from.
