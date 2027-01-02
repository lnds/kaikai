# Borrow annotations — `^` on parameters (design)

**Status:** implemented; the surface is in `kai info syntax`. Consolidates
the 2026-07-08 design conversation. Part of the Orongo scope together with the kind
system (#1108). Prim-level borrowing already shipped (#1120); this document
covers the generalization to user function parameters.

## The problem, measured

Perceus' owned calling convention makes every argument consumed: the caller
dups, the callee drops. For a parameter that is only *read*, both operations
are provably unnecessary — the same tax Koka eliminates with its `^` borrow
marker. Measured on kaikai today (`KAI_TRACE_RC`, slope method):

| shape | RC ops today | with borrow |
|---|---|---|
| closure threaded through a tail-recursive loop (`go(n, acc, f)`) | 2 incref + 2 decref **per iteration** | ~0 |
| read-only descent over a *shared* tree (lookup shape) | ~1+1 **per level per call** | ~0 |
| `a[i]` / `array_length` container traffic | 0 since the prim borrow landed | — |

The first row is the big one: every user of `map`/`filter`/`fold` pays it per
element, invisibly. Annotating the stdlib HOFs once hands that win to all
existing code.

What borrowing is NOT for: rebuilding traversals. A function that consumes its
argument to reuse its cells (`insert`, `map`'s list spine) *wants* ownership;
Koka's own rb-tree bench uses no `^` at all, and kaikai's insert path is
already at Koka counter-parity. Borrow is a read-path and HOF lever, not a
reuse lever.

## Where it lives

The borrow map (`compiler/borrow_map.kai`) is keyed by function identity and
parameter position. `compiler/borrow_uses.kai` reads what each use in a body
says about a parameter and `compiler/borrow_infer.kai` settles the fixed point. The back half builds it unit by unit:
`compiler/call_facts.kai` infers what the functions of a unit borrow, and the
callers in later units receive those positions as facts. `compiler/perceus*.kai`
reads the map on both sides of a call. The builtins with a `_borrow` runtime
variant (`array_get`, `array_length`, `vec_get`, `vec_length`) seed it.

## Koka's mechanics (verified against the Koka source)

- Per-parameter `ParamInfo = Borrow | Own` on the *definition*
  (`Common/Syntax.hs`); a name → param-info map (`Core/Borrowed.hs`).
- At a call to a known borrowing function, borrowed arguments are let-floated
  and dropped **after** the call (`parcBorrowApp`, `Backend/C/Parc.hs`); the
  caller skips the dup; the callee neither consumes nor drops.
- **Sound by construction — no escape checker.** If the callee does consume a
  borrowed parameter (returns it, stores it), Parc inserts a dup at that point
  (dup-on-consume). A wrong annotation costs performance, never memory safety.
  The annotation is a calling-convention hint, not a contract.
- Borrow information attaches to *known top-level functions only*. A function
  value flowing through a variable is called with the owned convention — the
  annotation is not part of the function type.
- Koka has no borrow inference (annotation-only). Its stdlib uses `^` in two
  families: indexed-read prims (vector/string) and HOF closure parameters
  (`map(xs, ^f)`, `partition(xs, ^pred)`, `is-empty(^xs)`).

## The kaikai model: inferred everywhere, `^` as a statement of intent

1. **Every function is inferred**, `pub` or not: a parameter no use consumes is
   borrowed. Inference runs once per unit over a greatest fixed point, so a
   value passed on to a borrowed slot is not consumed by being passed.
2. **`^` states it in the signature.** A marked parameter is borrowed whatever
   its body does (dup-on-consume pays for the uses that need an owned value).
3. Only `extern` shims, runtime-backed declarations and protocol dispatchers
   are called as their signature says.

A parameter stays owned when a use consumes it: it is returned, stored,
captured, handed to an owned slot, matched by arms that rebuild what they take
apart (reuse in place needs ownership), or walked as a list whose rest is
bound. Two rules protect tail calls: a self tail call that would hand a
borrowed slot a value the caller owns keeps that slot owned, and the members
of a mutual tail cycle borrow nothing they did not write.

A capture consumes. The one exception is a non-`pub` function that has taken
nothing apart, whose closure body only reads: its parameter stays borrowed.

### Why a `pub` parameter may be inferred

Borrow-ness is a calling convention, and this design first kept it out of
inference for `pub` functions so that a body edit could not change another
module's object code unannounced. What bounds that cost:

- **No source-level contract changes.** The convention is a compiler internal
  (`docs/editions.md` lists the RC discipline among them) and kaikai has no
  binary interface between packages: every package is compiled from source.
  So there is no line at the package boundary.
- **Dependants rebuild only when the facts change.** A unit's object is keyed
  by the facts of the functions it names. An edit that leaves the borrowed
  positions alone rebuilds the edited unit, as before; one that flips a
  position also rebuilds the units that call that function.
- **Function values keep one convention.** A function used as a value, stored,
  or reached through a protocol table or an effect handler is entered through
  its thunk or adapter, which takes owned arguments and releases what the
  function only borrowed. Only direct calls see the borrowed entry.

The trade-off that remains is the one inference always has: a refactor can
turn a parameter back to owned without a diagnostic. `^` pins it.

## Surface

```kaikai
type Tree = Leaf | Node(Tree, Int, Int, Tree)

pub fn map[a, b](xs: [a], ^f: (a) -> b) : [b] = xs | (x) => f(x)

fn lookup(^t: Tree, k: Int) : Option[Int] = match t {
  Leaf -> None
  Node(l, key, v, r) ->
    if k == key { Some(v) } else if k < key { lookup(l, k) } else { lookup(r, k) }
}

fn main() : Int = match lookup(Node(Leaf, 1, 10, Leaf), 1) {
  Some(v) -> list.length(map([1, 2], (x) => x + v)) - 2
  None    -> 1
}
```

- `^` prefixes the parameter *name*, only inside a `fn` declaration's
  parameter list.
- **Grammar:** apart from `^`, the parameter-start position accepts only an
  identifier (`parse_fn_params`), a position no expression can begin —
  and no expression can begin with `^` (power is infix-only; the unit exponent lives inside `<...>`).
  The contexts are disjoint at every parse point; LL(1) is preserved with one
  token of lookahead. Precedent for positional glyph reuse: `<` (comparison
  vs `Real<m>`), `|` (variant separator vs map-pipe).
- **Grouped parameters:** `^` marks only the name it precedes and does not
  back-fill across a group — `^a, b: Tree` borrows `a` alone. Write
  `^a, ^b: Tree` for both.
- **Not on lambdas.** Lambda parameters are local; inference covers them.
- **Not in function types.** `(a) -> b` carries no borrow marker: calls
  through a function-typed value use the owned convention (matching where the
  information actually lives — see Koka mechanics above).

## Semantics

1. At a call to a known function with a borrowed position, the caller does
   not dup the argument and places any pending drop **after** the call
   (dropping before the call would be a use-after-free).
2. The callee neither consumes nor drops a borrowed parameter.
3. **Dup-on-consume fallback:** a borrowed parameter that is returned, stored,
   captured by an escaping closure, or passed to an owned position is dupped
   at that point. Never an error.
4. **Children of a borrowed parameter:** pattern-binding a field/child of a
   borrowed value binds it borrowed; a child flowing to an owned position dups
   there. This is the piece the current conservative inference lacks.
5. **Reuse exclusion:** a borrowed parameter is never a reuse-in-place
   candidate, never donated as a reuse token, and never participates in
   dup/drop fusion as a consumed value.
6. **TCO:** mandatory TCO is preserved. Borrow-through (passing one's own
   borrowed parameter on) needs no drop, so self-recursion stays tail. An
   owned value dying into a borrowed position of a tail call takes the
   dup-before + drop-before pair instead of a drop-after (one RC pair at the
   entry frame, O(1), tailness kept).
7. Effects are orthogonal: `^` changes no row, no type, no handler behavior.

## Staging

1. **Callee discipline + relaxed inference (no surface).** Implement rules
   1–6 for inferred borrows on non-`pub` functions. Measurable alone: the two
   probe shapes above drop to ~0 without any annotation.
2. **`^` surface + stdlib sweep.** Parse `^` in parameter
   position, annotate the stdlib HOFs and read-only
   container/inspection functions. `kai info syntax` gains one line; `kai fmt`
   normalizes `^` hugging the name.

The array *write*-path RC (`array_set` re-threading, ~4 ops/element measured
post-#1120) is a sibling concern tracked separately; it is a prim/runtime
matter, not part of this surface.

## What inference reaches

Boxed parameters of the compiler compiling itself (41,095; scalar and
capability slots not counted), by the first line that applies:

| why the parameter is owned | share |
|---|--:|
| passed to a function of another unit that consumes it | 26.6% |
| passed to a function of its own unit that consumes it | 25.7% |
| stored or returned | 14.6% |
| matched by arms that rebuild what they take apart, walked as a list, or a part matched again | 13.2% |
| captured by a closure or handler | 6.7% |
| handed to a closure or an effect operation | 0.4% |
| a self tail call would hand a borrowed slot a value it owns | 0.4% |
| unread, or a member of a mutual tail cycle | 0.1% |
| borrowed | 12.3% |

The first two rows are consequences of the others: a value passed along is
owned because something further down stores, returns or rebuilds it. Widening
past that point means changing what those uses cost (dup on store against
reuse in place), not seeing further through calls.

## References

- `docs/perceus-honesty-targets.md` — RC discipline tiers this extends.
- `stage2/compiler/borrow_uses.kai`, `borrow_infer.kai`, `borrow_map.kai` — the
  inference and the borrow map.
- `stage2/compiler/call_facts.kai` — how facts travel between units.
- Koka source: `src/Core/Borrowed.hs`, `src/Backend/C/Parc.hs`
  (`parcBorrowApp`), `lib/std/core/vector.kk` / `list.kk` (`^` usage).
- Issue #1120 — prim-level borrow (shipped); the measurement method
  (`KAI_TRACE_RC` slope) reused here.
