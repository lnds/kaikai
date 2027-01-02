# vec

`Vec[t]` — the pure value vector: flat contiguous storage with
functional semantics.

## Description

A `Vec[t]` is an immutable *value* over one flat growable buffer.
Every operation is pure — nothing carries an effect, in particular no
`Mutable`. `set` and `push` return the resulting vector; aliasing two
bindings to one `Vec` is never observable.

Under the hood the runtime mutates in place whenever the buffer is
uniquely owned (refcount 1 — the same check behind Perceus
reuse-in-place) and copies on write when shared. Thread a `Vec`
linearly (accumulator style) and a build loop costs one allocation.

Element storage is unboxed when the element shape allows it:

```text
Vec[Int] / Vec[Real] / Vec[Bool] / Vec[Char] / Vec[Byte]
    raw 8-byte payloads, no per-element header

Vec[Point]   (small record, up to 8 all-scalar fields)
    fields inlined at n_fields * 8 bytes per element

anything else (String, variants, nested records, closures)
    boxed fallback — still value semantics via copy-on-write
```

Contrast with `Array[t]`, which stays: Array is the mutable
*reference* — aliased writes are observable and every write demands
`/ Mutable`. Reach for `Vec` when you want a collection that behaves
like a value.

## Literals and pipeline collect

A list literal in a `Vec`-typed position builds the vec directly —
one pre-sized buffer, no cons list. The annotation, the argument
position and a declared return type (`fn f(): Vec[t] = [...]`, or a
block's tail) mint, at any depth under them: a record field, a tuple
component, a constructor argument, an `if` branch, a lambda body; a BARE `[1, 2, 3]` still denotes the cons list.

```kaikai
import collections.vec

fn total(v: Vec[Int]): Int = vec.get(v, 0) + vec.get(v, 1)

fn main(): Unit / Stdout {
  let a: Vec[Int] = [10, 20, 30]        # annotation mints
  Stdout.print("#{total([1, 2])}")   # argument position mints
  Stdout.print("#{vec.length(a)}")
}
```

A `Vec`-typed map-pipe chain *collects*: with pure stages and a range
head it writes straight into one buffer sized from the range — no
range spine, no intermediate list. Any other chain (list source,
impure stage) keeps the ordinary pipeline and converts once at the
end.

```kaikai
import collections.vec

fn main(): Unit / Stdout {
  let squares: Vec[Int] = [1..1000] | (k => k * k)   # one allocation
  Stdout.print("#{vec.get(squares, 999)}")
}
```

## Indexed write on a `var`

When a `var` holds the vector, `v[i] := x` is `v := vec.set(v, i, x)`,
with the same in-place update when no other reference is alive:

```kaikai
import collections.vec

fn main(): Unit / Stdout {
  var v := vec.make(3, 0)
  let before = v
  v[1] := 5
  println("#{vec.to_list(v)} #{vec.to_list(before)}")
}
```

The base may be a path of fields and indexes, `m[i][j] := x` or
`s.rows[i].cells[j] := x`. Each `Vec` or record on the way is rebuilt
into the one holding it, up to an `Array` slot or the `var`; the indexes
and the value are evaluated once, first. A `Vec` held by a field, by
another `Vec` or by an `Array` is moved out while it is written, so an
unshared one is updated in place.

```kaikai
import collections.vec

type Board = { grid: Vec[Vec[Int]] }

fn main(): Unit / Stdout {
  var b := Board { grid: vec.make(3, vec.make(3, 0)) }
  b.grid[1][2] := 7
  println("#{b.grid[1][2]} #{b.grid[0][2]}")
}
```

## Slices — O(1) views

`xs[i]` reads an element; `xs[a..b]` (inclusive, like the range
literal) is an O(1) *view*: offset + length over the shared buffer,
no elements copied. Matching `[h, ...t]` binds `t` as the same view
form, so a head/tail descent walks N elements with a constant number
of allocations.

```kaikai
fn suma(v: Vec[Int], acc: Int): Int =
  match v {
    []        -> acc
    [h, ...t] -> suma(t, acc + h)      # t: O(1) view, re-sliced in place
  }

fn main(): Unit / Stdout {
  let v: Vec[Int] = [1, 2, 3, 4]
  Stdout.print("#{suma(v[1..3], 0)}")   # 9
}
```

Slice semantics, by design:

- a live slice **pins** the whole buffer (it holds a reference on it);
- sharing disables in-place: writing the source while a slice is live
  copies, and writing *through* a slice copies its elements out — the
  slice always keeps seeing the bytes it was cut from;
- once the last slice dies, in-place writes on the source resume.

Vec match arms support `[]`, `[a, b, ...rest]` with simple binders,
and a catch-all. A guard is read after the arm's names are bound, and a
guarded arm covers no length on its own. Nested element patterns are not
supported on Vec arms — bind the element and match it in the arm body:

```kaikai-neg
fn f(v: Vec[Int]): Int =
  match v {
    [0, ...t] -> vec_length(t)   # error: literal head on a Vec arm
    _         -> 0
  }
```

## Operations

Construction is by function (`import collections.vec`):

```kaikai
import collections.vec

fn demo(): Int {
  let v = vec.make(3, 0)              # [0, 0, 0]
  let w = vec.push(vec.set(v, 0, 10), 7)   # [10, 0, 0, 7]
  vec.get(w, 3) + vec.length(w)       # 7 + 4
}

fn main(): Unit / Stdout {
  Stdout.print("#{demo()}")
}
```

Transforms and conversion:

```kaikai
import collections.vec

fn main(): Unit / Stdout {
  let v = vec.from([1, 2, 3])
  let doubled = vec.map(v, x => x * 2)
  let total = vec.foldl(doubled, 0, (acc, x) => acc + x)   # 12
  Stdout.print("#{total}")
  Stdout.print("#{list.length(vec.to_list(doubled))}")
}
```

| op                     | type                                  | cost |
|------------------------|---------------------------------------|------|
| `vec.make(n, init)`    | `(Int, a): Vec[a]`                   | O(n) |
| `vec.empty()`          | `(): Vec[a]`                         | O(1) |
| `vec.reserve(n)`       | `(Int): Vec[a]`                      | O(1) |
| `vec.from_list(xs)`    | `([a]): Vec[a]`                      | O(n) |
| `vec.length(v)`        | `(Vec[a]): Int`                      | O(1) |
| `vec.is_empty(v)`      | `(Vec[a]): Bool`                     | O(1) |
| `vec.get(v, i)`        | `(Vec[a], Int): a`                   | O(1) |
| `vec.slice(v, i, n)`   | `(Vec[a], Int, Int): Vec[a]`         | O(1) view |
| `vec.set(v, i, x)`     | `(Vec[a], Int, a): Vec[a]`           | O(1) unique / O(n) shared |
| `vec.push(v, x)`       | `(Vec[a], a): Vec[a]`                | amortised O(1) unique / O(n) shared |
| `vec.map(v, f)`        | `(Vec[a], (a) -> b / e): Vec[b] / e` | O(n) |
| `vec.flat_map(v, f)`   | `(Vec[a], (a) -> Vec[b] / e): Vec[b] / e` | O(n + output) |
| `vec.filter(v, p)`     | `(Vec[a], (a) -> Bool / e): Vec[a] / e` | O(n) |
| `vec.foldl(v, z, f)`   | `(Vec[a], r, (r, a) -> r / e): r / e`| O(n) |
| `vec.to_list(v)`       | `(Vec[a]): [a]`                      | O(n) |

`get`, `set` and `slice` trap on an out-of-range index, like `Array`.

## Notes

- The bare literal default is unchanged: `[1, 2, 3]` with no `Vec`
  context is the cons list.
- Writes copy when the vector is shared — including while a slice is
  live. To stay on the in-place fast path, thread the vector linearly
  and let slices die before writing.
- Reading the vector to compute what it writes stays in place:
  `vec_set(v, i, vec_get(v, i) + 1)` copies nothing. A read that runs
  after the write sees the old vector, so that write copies.
- A `var` updated from its own value in a loop (`v := vec.set(v, i, x)`)
  stays in place, whether it starts from a literal, a `let`-bound
  vector or a qualified call (`var v := vec.make(n, 0)`).
  `KAI_TRACE_RC=1` prints the `vec_inplace` / `vec_cow` counts of a run.
- A `Ref[Vec[t]]` written from its own read (`r := vec.set(@r, i, x)`)
  stays in place when nothing evaluated after `@r` performs an effect:
  no later `@q`, no call whose row has effects, no closure over the
  cell passed in. A second `@r` in the arguments, or one after the
  write, copies.
- A vector stays in place however it reaches the write, as long as
  nothing else holds it: bound from a constructor field
  (`Box(v, n) -> Box(vec_set(v, i, x), n + 1)`), a record pattern
  (`St { buf, n } -> ..`, nested, or behind a guard that does not read
  the field), a tuple, the projection of a record that is dead
  afterwards (`St { buf: vec_set(s.buf, i, x), n: s.n + 1 }`,
  `{ ...s, buf: vec_set(s.buf, i, x) }`), a handler's state
  (`resume((), vec_set(state, i, x))`), or a vector a closure captured
  and that closure is dead before the write.
- A new element may read the field it is written into:
  `Grid { ...g, cells: vec.set(g.cells, i, g.cells[i] + 1) }` takes the
  field after the read.
- `let p = ps[i]` followed only by reads of scalar fields (`p.x + p.y`)
  reads those fields where the `let` stands and builds no element.
- Equality (`==`) is structural, element by element.
- `|`, `||`, `|?` and `|!` over a `Vec` dispatch to `vec.map`,
  `vec.flat_map`, `vec.filter` and `vec.each`.

## See also

- `kai info syntax` — the one-page quickref
- `kai info pipes` — pipe chains; a `Vec`-typed chain collects
- `kai info effects` — why `Vec` ops carry no row entry while
  `Array` writes ride `Mutable`
