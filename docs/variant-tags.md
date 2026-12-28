# Constructor and head numbers

How a variant cell says which constructor built it, and how a value says which
type it has. Stages 0 and 1 are frozen and keep an older numbering of their own;
they share only the reserved ranges below.

## Two numbers per constructor

A cell's 8-byte header holds the reference count and the **constructor's word**,
32 bits that are stored and compared whole (`KAI_CTOR_WORD`):

| Bits | Field | Meaning |
| --- | --- | --- |
| 0–7 | `tag` | `KAI_VARIANT` |
| 8–15 | `sub` | the constructor's **place** in its type |
| 16–31 | `variant_tag` | its **number** in the program |

- The place is known where the type is declared: the constructor's index plus
  12, since places 0 to 11 are those of the reserved constructors. It is what a
  `match` switches on.
- The number is given where the program is linked. A module names it by a
  constant the program unit defines: `_kaiu_ctor_<home>__<name>` holds the word,
  `_kaiu_cell_<home>__<name>` is the cell of a constructor with no payload, and
  `_kaiu_head_<home>__<name>` is the head number of a record. No module's code
  depends on what else the program declares; `tools/unit-text-gate.py` checks it.
- A type with more constructors than the byte tells apart is matched by the
  number minus that of the type's first constructor.
- Places tell apart the constructors of one type only. A `match` uses them where
  the static type of the value declares every constructor that can build it. Over
  a union that lists other types, or where the type is not known (an element of a
  list pattern, a slot declared with a type parameter), it compares words.
- A payload slot of a type with no payload at all holds the word, not a pointer;
  a pattern on it reads the place, the second byte of the word.

The runtime finds the rest by number in `kai_ctors`, which the program hands
over as it starts (`kaix_link_ctors`): slot kinds, slot count, whether some
function rebuilds cells of the constructor in place, name and head.

## Reserved range — builtins (tags 0..11)

The reserved range is fixed and must agree across the stages and their
runtimes. A reserved constructor's place is its number.

| Tag | Constructor  | Sum type             | Arity |
| --- | ------------ | -------------------- | ----- |
| 0   | `Some`       | `Option[t]`          | 1     |
| 1   | `None`       | `Option[t]`          | 0     |
| 2   | `Ok`         | `Result[t, e]`       | 1     |
| 3   | `Err`        | `Result[t, e]`       | 1     |
| 4   | `SigInt`     | `Signal`             | 0     |
| 5   | `SigTerm`    | `Signal`             | 0     |
| 6   | `SigHup`     | `Signal`             | 0     |
| 7   | `SigUsr1`    | `Signal`             | 0     |
| 8   | `SigUsr2`    | `Signal`             | 0     |
| 9   | `Exited`     | `ProcessExit`        | 1     |
| 10  | `Signaled`   | `ProcessExit`        | 1     |
| 11  | `SigWinch`   | `Signal`             | 0     |

The reserved range is intentionally small and ordered by builtin sum
type, with each sum type's constructors contiguous. This keeps the
convention auditable by hand and avoids the temptation to inject
"convenience" tags later (e.g. literal Booleans — `True`/`False` are
not variants in kaikai; they are primitive `Bool`).

## Numbers of declared constructors

The program unit numbers the constructors of the program from 12, those of the
core first, so the core's numbers are the same in every program. The numbers are
not ABI: no compiled module may assume one.

## Invariants

1. **No two constructors of a program share a number**, and no two of a type
   share a place, unless the type is wide enough to be matched by number.
2. **The reserved numbers are stable within an edition.** A change to the table
   is a breaking change for compiled artefacts.
3. **`KAI_CTOR_FIXED_COUNT` and `fixed_ctor_count` are 12.** Extending the
   reserved range moves both.
4. **A C file from a compiler older than the words** numbers constructors itself
   and is compiled through `stage2/boot_compat/ctor_tags.h`.

## Head-type tags — protocol dispatch key

A constructor's number identifies a *constructor* (`Some`, `None`, `Ok`, …). Single-
dispatch protocols (`docs/protocols.md`) need a *head type* identifier
(`Option`, `Result`, `Foo`, `Int`, …) so the runtime impl-table lookup
`(proto_id, head_type_tag) → fn_ptr` collapses sibling constructors of the
same sum type to one entry. This section pins the head-type tag
convention used by the runtime impl-table.

### Primitive head tags (reserved 0..15)

| Tag | Head           | KaiTag mapping          |
| --- | -------------- | ----------------------- |
| 0   | (anonymous)    | structural / opaque     |
| 1   | `Unit`         | `KAI_UNIT`              |
| 2   | `Bool`         | `KAI_BOOL`              |
| 3   | `Int`          | `KAI_INT`               |
| 4   | `Real`         | `KAI_REAL`              |
| 5   | `Char`         | `KAI_CHAR`              |
| 6   | `String`       | `KAI_STR`               |
| 7   | `List`         | `KAI_NIL` ∪ `KAI_CONS`  |
| 8   | `Array`        | `KAI_ARRAY`             |
| 9   | `Byte`         | `KAI_BYTE`              |
| 10  | `Closure`      | `KAI_CLOSURE`           |
| 11  | `Fiber`        | `KAI_FIBER`             |
| 12  | `Pid`          | `KAI_PID`               |
| 13  | `Bytes`        | reserved                |
| 14  | reserved       |                         |
| 15  | reserved       |                         |

`HEAD_LIST` covers both `KAI_NIL` and `KAI_CONS` — single-dispatch on
`List` does not distinguish the empty from the cons case (the body
pattern-matches on the value as usual).

`head_type_tag = 0` is reserved for anonymous / structural records.
`impl P for { ... }` is not allowed in v1; the post-mono validator
rejects any impl whose target is anonymous.

### Stdlib nominal heads (reserved 16..22)

The stdlib sum types are pinned alongside the primitives so the runtime
and all three stages agree byte-for-byte:

| Tag | Head          | Constructors          |
| --- | ------------- | --------------------- |
| 16  | `Option`      | `Some`, `None`        |
| 17  | `Result`      | `Ok`, `Err`           |
| 18  | `Signal`      | `SigInt`…`SigWinch`   |
| 19  | `ProcessExit` | `Exited`, `Signaled`  |
| 20  | `Pair`        | tuple record          |
| 21  | `Triple`      | tuple record          |
| 22  | `Quad`        | tuple record          |

`KAI_USER_HEAD_TAG_BASE = 23`. Declared sum types and records are numbered from
23 by the program unit. A module that stamps a record reads the number from the
constant `_kaiu_head_<home>__<name>`.

### Runtime derivation — `kai_head_tag(KaiValue *v)`

The runtime helper maps any value to its head tag:

- **Immediates / boxed primitives** — switch on `v->tag` (the existing
  `KaiTag`) to the constant from the table above.
- **Variants** (`KAI_VARIANT`) — `kai_ctors.heads[v->variant_tag]`,
  one read of the table the program unit defines.
- **Records** (`KAI_RECORD`) — read the `int32_t head_type_tag` field
  on `as.rec`. `kai_record(…)` builds it as 0; the construction site of
  a record type with an `impl Ord` or a hand-written `impl Eq` (outside
  the core) wraps it in `kai_rec_stamp(v, tag)` (`kaix_rec_stamp` on
  native), so a comparison operator reaching that record dispatches to
  its impl. A derived `impl Eq` on a record stamps nothing and takes no
  row of the impl table: the structural compare is what that impl does,
  so a record with a head for `Ord` compares as one without. A reused
  cell is reset to 0 before its site stamps it.
- **`Eq.eq` reached at run time** — a generic impl called from the
  structural compare (`impl Eq for Option[t]` on a `Some` inside a
  list) compares what it holds through the `Eq.eq` dispatcher, and that
  dispatcher is the structural compare itself: it calls the impl of a
  value whose head has one and compares any other value member by
  member. The dispatchers of the other protocols have no structural
  reading and stop the program on a head with no impl.
- **Heads with an `Eq.eq` row** — `kai_register_impls` fills
  `kai_eq_heads`, one byte per head tag, as it loads the rows. The
  structural compare asks the impl table only for a head marked there,
  so a value whose type has no `impl Eq` costs it no probe, whether or
  not it carries a head.
- **Lists** — `KAI_NIL` and `KAI_CONS` both map to `HEAD_LIST = 7`.

`kai_head_tag` is `static inline` in `runtime.h`; the cost is one
load + small switch, predictable on hot paths.

### The program unit's tables

The constructor table and the impl table (`(proto_id, head) → fn`) are part of
the program unit. The program registers both before anything else runs; the impl
rows go into an open-addressing hashmap.

### Invariants

1. **One head number per nominal type** within a program.
2. **Every constructor's number has a head.** A missing one is a codegen bug.
3. **Primitive head numbers are stable within an edition.** Those of declared
   types are not stable across programs.
4. **`KAI_USER_HEAD_TAG_BASE = 23`.** If a new primitive or stdlib head is
   added, bump this constant and document it here.

### Protocol IDs

`(proto_id, head_type_tag)` is the dispatch key. The stdlib protocols
pin the first 16 IDs:

| ID  | Protocol       |
| --- | -------------- |
| 0   | `Show`         |
| 1   | `Eq`           |
| 2   | `Ord`          |
| 3   | `Hash`         |
| 4   | `Serialize`    |
| 5   | `BinSerialize` |
| 6   | `Default`      |
| 7   | `Add`          |
| 8   | `Sub`          |
| 9   | `Mul`          |
| 10  | `Div`          |
| 11  | `Rem`          |
| 12  | `Numeric`      |
| 13  | `Layout`       |
| 14  | `Json`         |
| 15  | `Neg`          |

`KAI_USER_PROTO_ID_BASE = 16`. User-declared protocols receive IDs
from 16 upward in declaration order. Like head tags, user proto IDs
are stable within a compilation but not across compilations.

### Where it is encoded

- **`stage2/runtime/types.h`**: the word, the reserved constructors, the table
  and `kai_head_tag`.
- **`stage2/compiler/ctor_num.kai`**: the numbers a module may know and the names
  of the constants. **`program_unit.kai`**: the numbering.
- **`stage0/`**, **`stage1/`**: frozen, with their own tables.
