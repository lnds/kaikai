# Incremental rebuilds — per-user-module build avoidance (design)

Design for #1428. Today kaikai's rebuild-after-edit is **flat**: a 41-module
package recompiles all 41 modules regardless of what changed (measured 1.66 s
cold and 1.66 s after a one-line edit, vs GHC's 1.71 s → 0.28 s). Per-module
throughput already beats GHC; the missing piece is exclusively **build
avoidance**. This doc specifies the cache key, delta serialization, propagation
rule, and invalidation for that avoidance. It is **design only** — no compiler
change lands under it.

The lever is to extend the content-addressed pattern that already caches the
**core** (#1322/#1334) and **user post-parse** (#455) to a per-module *typed*
artifact, and to cut downstream recompiles when a module's typed interface is
byte-identical — GHC's `.hi`-hash recompilation avoidance.

## What already exists (the reused foundation)

The infrastructure #988 and #1298 left behind is exactly what this reuses; both
were parked because the return on the **cold-start floor** was small (~67 ms /
~4 % for the typer alone — #1298), which was correct then. The return on the
**incremental** loop is the 6–20× above, so the same foundation is now worth
building on:

- **Content-addressed cache keying** (`stage2/compiler/user_cache.kai`,
  `core_cache.kai`). The user cache already keys each root file by
  `content_hex = ck_hex(src)` (FNV-1a 64-bit over the source bytes, 16
  hex chars) **plus** `dep_hex`, a `string_hash` over the concatenated
  `content_hex` of every transitive import in discovery order. The blob filename
  embeds both, so any edit to the source, a direct import, or a transitive
  import changes the filename and the old entry is simply never read —
  invalidation is a property of the key, not a sweep. This is the exact keying
  shape the per-module typed cache needs; only the **payload** differs.
- **KAB2 codec** (`stage2/compiler/cache.kai`). The binary blob format:
  4-byte magic `"KAB2"`, `format_version` (u32 LE, `cache_format_version()`,
  bumped on any payload schema change), `kaikai_version` hash (u32 LE), 64-byte
  ASCII source SHA, then the payload. `cache_read_header` rejects a blob whose
  magic / format / version drifts — so a stale or foreign blob is a miss, never
  a mis-load.
- **No key-version stamp on the post-parse or core cache.** Their blob names
  carry only the hashes: `<content>-<dep>.kab` for a user module,
  `core-<content>.kab` for a core one. A compiler upgrade is caught by the KAB2
  header (`format_version` and `kaikai_version` hash), not by the key. A typed
  cache folds its own stamp into the key.

**The one gap the foundation does *not* close (blocking — see open questions):**
the KAB2 codec today serializes **surface `[Decl]` only**. There is no schema for
typed artifacts (`Scheme`s, effect-row solutions, `ModuleEnvDelta`). A new typed
codec is a prerequisite, not an arm on the existing one.

## Cache key

Per user module `M`, the typed-interface blob is keyed on the tuple:

```
typed_key(M) = ( content_hex(source(M)),
                 iface_dep_hex(M),
                 uc_typed_key_version,
                 kaikai_version, edition, flags_hash )
```

- `content_hex(source(M))` — FNV-1a over `M`'s own source bytes, via the existing
  `ck_hex`.
- `iface_dep_hex(M)` — `string_hash` over the concatenation, in stable
  discovery order, of each **direct** import's **interface hash** (see below).
  This replaces the post-parse cache's `dep_hex` (which hashes imports'
  *content*): the typed cache must key on imports' *interfaces*, so that a
  content edit to an import that leaves its interface unchanged does **not**
  invalidate `M` — that is the whole point (propagation rule below).
- `uc_typed_key_version` — stamp bumped on any change to typed-key
  derivation or typed-blob layout.
- `kaikai_version, edition, flags_hash` — folded into the key so an upgrade,
  edition bump, or flag change is a global miss (see Invalidation).

**Interface hash of `M`** = `content_hex` over the serialized `ModuleEnvDelta`
of `M` *restricted to its interface-affecting tables* (below), NOT over `M`'s
source. Two sources that produce byte-identical deltas share an interface hash;
that identity is what the propagation cut reads.

## Delta serialization — the `ModuleEnvDelta`

The typed interface a module contributes is `ModuleEnvDelta`
(`stage2/compiler/infer.kai`), the bounded struct the issue names. It has a
`name` field plus **8 tables**:

| # | Table | Interface-affecting? | Note |
|---|---|:---:|---|
| 1 | `ty_entries: [TyEntry]` | **yes** | The inferred `Scheme` of each exported binding. A changed signature ⇒ downstream must re-infer. |
| 2 | `unions: [UnionInfo]` | **yes** | Exported union declarations; a variant added/removed changes what importers resolve. |
| 3 | `op_eff_arities: [OpEffArity]` | **yes** | Effect-op arities visible across the boundary. |
| 4 | `recs: [RecInfo]` | **yes** | Record shapes referenced by importers. |
| 5 | `sums: [SumInfo]` | **yes** | Sum-type shapes referenced by importers. |
| 6 | `op_to_eff: [OpToEff]` | **yes** | Op→effect mapping consulted during importer inference. |
| 7 | `unit_aliases: [UAliasEntry]` | **yes** | `unit` aliases an importer may reference by name. |
| 8 | `constructors: [CtorEntry]` | **yes** | Exported constructors importers pattern-match / build against. |

Under the current scope-A shape **every one of the 8 tables is interface-visible**
— an importing module can, in principle, resolve against any of them
(`build_ty_env_inherited` seeds the importer's typer env from exactly these).
There is no purely-internal table in `ModuleEnvDelta` today: internal-only typer
state (local substitutions, holes, per-module diagnostics) lives *outside* the
delta, in `TypecheckedModule.typed` and the fold accumulators, and is never part
of the interface hash. So the serialization target is the whole delta, and the
interface hash covers all 8 tables.

The blob for `M` therefore carries:

1. `M`'s `ModuleEnvDelta` — the interface, serialized via the new typed KAB2
   payload schema.
2. `M`'s `TypedProgram` contribution (`TypecheckedModule.typed`) — the typed
   decls needed downstream for monomorph. This is internal (does not enter the
   interface hash) but must be persisted so a cache hit reconstructs exactly
   what a fresh infer produced.

The interface hash is computed over (1) only, in a **canonical serialization**
(stable table order, stable within-table order) so that logically-equal
interfaces hash equal regardless of inference order — the fold today does not
guarantee a stable order, so canonicalization is part of the serializer's
contract (open question).

## Propagation rule

Let `dirty(M)` mean `M`'s own source `content_hex` changed, or `M` has no valid
blob. The rebuild proceeds bottom-up over the import DAG:

1. **Recompile front-end only for dirty modules.** For each `M` with
   `dirty(M)` false and every direct import interface-hash-matching its recorded
   `iface_dep_hex(M)`, load `M`'s typed blob and **skip parse/resolve/infer**.
2. **Interface-cut.** When a dirty module `M` is re-inferred, compare its new
   interface hash against the one recorded in its old blob:
   - **unchanged** ⇒ `M`'s importers are **not** made dirty on account of `M`.
     Their `iface_dep_hex` still matches; they load from cache. This is the cut
     that kept 20 downstream modules untouched in the measurement.
   - **changed** ⇒ every direct importer of `M` is marked dirty and re-inferred;
     the rule applies transitively (an importer whose *own* interface then
     changes propagates one hop further, and stops as soon as an interface
     stabilizes).

**Rule, precisely:** *a module is re-inferred iff its own source changed, or at
least one direct import's interface hash changed. Interface equality — not source
equality — gates propagation.* Source-only edits (comments, function bodies that
don't alter a signature, private helpers) stop at the editing module.

## Invalidation (full rebuild)

Mirror the core cache's invalidation ingredients — a full front-end rebuild
(every typed blob a miss) is forced by any of:

- **Compiler version** — `kaikai_version` folded into `typed_key`; the KAB2
  header already validates a `kaikai_version` hash (`cache_kaikai_version_hash`).
- **Edition** — the `EDITION` file (`hanga-roa`) folded into `flags_hash`; an
  edition bump changes the language surface and must not reuse typed blobs.
- **Toolchain identity** — bin/kai already derives `--toolchain-id` from the
  `kaic2` binary's mtime+size and scopes the core cache under it
  (`resolve_core_cache_root()/<tid>`). The typed cache lives under the same
  toolchain-scoped root, so a rebuilt compiler is a clean namespace — never a
  reinterpretation of a foreign blob.
- **Key-version bump** — `uc_typed_key_version` bumped when the derivation or
  layout changes.
- **Flag change** — any flag that alters inferred output (optimization level,
  effect-checking mode, target) folded into `flags_hash`.
- **Stdlib / core change** — a core module edit already changes its
  `core_cache` content hash; because user modules import the core, the core's
  interface participates in each user module's `iface_dep_hex`, so a core
  interface change reinvalidates dependent user modules by the same cut.

Invalidation stays a **property of the key**, never a sweep: a key mismatch is a
miss, and a stale blob is simply never named.

## What is NOT avoided

The avoidance is **front-end only** (parse/resolve/infer, per module, plus the
unchanged-interface downstream cuts). Explicitly **not** avoided:

- **Whole-program monomorphization stays the codegen constraint.** Monomorph
  specializes each generic across the *whole* program; it cannot run per-module
  in isolation and this design does not attempt to make it. Even when every
  module's front-end loads from cache, monomorph re-runs whole-program.
- **Perceus, lowering, emit, and the `cc`/link step** likewise re-run. #1298
  measured the back-half + `cc` as the dominant cost of a warm rebuild; this
  design does **not** touch them (that is #1296's territory — per-module header
  slices / the `.o` cache). The front-end cut removes redundant parse+infer
  work; it does not remove codegen.

So the realistic ceiling here is "skip parse/resolve/infer for unchanged
modules and their unchanged-interface dependents", not "skip the build". The
6–20× the issue cites is the *edit-loop* delta this unlocks against today's flat
recompile — bounded below by the whole-program back-half that always runs.

## Open questions for the implementing lane

The KAB2 codec serializes **surface `[Decl]` only**; a **typed** payload schema
(`ModuleEnvDelta` + `TypedProgram` contribution) is the hard prerequisite and the
first blocking task — without it there is nothing to key an interface on. Three
things the lane must settle before the cut is sound: **(a)** a *canonical*
serialization of `ModuleEnvDelta` so logically-equal interfaces hash equal
regardless of inference order (the fold does not guarantee stable order today);
**(b)** whether the pre-typer cross-module tables threaded *around* the fold —
effect aliases, transparent type aliases, and `proto_impls` (`ProtoImplReg`),
which are **not** part of `ModuleEnvDelta` — must be folded into the interface
hash or a separate whole-program invalidation, since a change to any of them can
alter an importer's inference even when every module's delta is unchanged
(`core_cache.kai` already warns a sound post-typecheck cache "would have to cut
both paths" — the modular fold *and* `efn_resolve`); and **(c)** confirming the
`TypecheckedModule.typed` blob a cache hit restores is byte-identical to a fresh
infer's output, so the whole-program monomorph that always runs downstream sees
no skew (the #1298 byte-identical-C property is the test to preserve).

## Resolutions

The foundation lane settled all three. The load-bearing observation is that the
typed artifact is read two ways, with *opposite* serialization requirements:
as the input to the **interface hash** it must be canonical (logically-equal
interfaces must produce identical bytes), while as the input to **monomorph** it
only needs round-trip fidelity. Splitting those two treatments is what keeps the
canonicalization surface small enough to verify.

**(a) Canonical serialization — resolved.** The interface hash is taken over a
canonical rendering of the delta (`mdelta_canon_bytes`, `cache_delta.kai`):

- *Var renumbering.* `TyVarT` ids, row tails, and `TyShapeApp` heads are numbered
  by HM in inference-visit order, which is not stable across builds. Every var id
  is remapped to its first-appearance index under a fixed structural walk before
  hashing, so two schemes equal up to renaming render identically.
- *Table order.* Each of the 8 tables is rendered sorted by a stable name key, so
  insertion order never perturbs the hash. Compound keys (`op_to_eff`,
  `constructors`) length-prefix their first field so two different splits of the
  same characters cannot collide.
- *Spans stay in.* A predicate `Expr` carried by `TyRefineT` keeps its span in the
  canonical form. Including it can only *over*-invalidate — a needless miss, never
  a stale hit — which is the sound side of the trade.

Canonicalization applies to the hash **only**. A persisted typed blob keeps its
original ids, because round-trip fidelity and interface identity are different
properties and conflating them would put the harder proof obligation on both.

**(b) Cross-module tables — whole-program invalidation (the conservative cut).**
Effect aliases, transparent type aliases, and `proto_impls` stay *outside* the
interface hash; any change to them invalidates every module's typed entry
instead. They are threaded around the fold, so a fine-grained cut would have to
model how each one reaches an importer's inference — and a fine cut that misses
is a stale-interface hit, the one unsound failure mode. A coarse cut that never
misses is correct; the finer attribution is an optimization to earn later, gated
on the same hash contract. This makes the module key
`hash(source) + hash(dep interfaces) + hash(cross-module tables)`: dropping that
third term is exactly how a change to `proto_impls` would silently invalidate
nothing.

**(c) Byte-identity — the gate, not an assumption.** The property is a claim
about the *codec*, not about the key: a matching key proves the inputs are the
same, it does not prove that deserializing a blob reconstructs what a fresh
infer produced. So it is gated directly. `examples/cache/typedc_iface_hash_gates.sh`
runs the `Ty`/`TyScheme` round-trip plus the hash's determinism (order- and
renumber-invariance), sensitivity (a changed scheme moves the hash), and
idempotence. The end-to-end form of the gate — cold vs cache-hit emitting
byte-identical C for a whole package — lands with the module cut itself, since
there is no cache hit to compare until a hit exists.

### What the foundation lane shipped

The typed codec (`Ty` / `Row` / `TyScheme` / the 8 delta tables) and the canonical
interface hash with its gates — the prerequisite the whole design rests on.

### What the codec + cut lane shipped

The `TypecheckedModule` contribution serde (`compiler.cache_typed`,
`compiler.cache_typedprog`, `compiler.cache_delta_io`, `compiler.cache_module`)
and the per-module fold restructure that turns the interface hash into an actual
cut (`compiler.typed_cut`):

- **Full `TypedProgram` + `ModuleEnvDelta` round-trip.** The KAB2 codec was
  post-parse only; using it as a *typed*-artifact codec forced two changes. `Ty`
  and `Expr` are mutually recursive (`TyRefineT(Ty, Expr)` one way, `Expr.ty:
  Option[Ty]` the other), so their codecs were pulled into one module
  (`compiler.cache_ast`, split out of `compiler.cache`), and `Expr.ty` now rides
  the wire — a post-parse node encodes `None`, a typed node its inferred type.
  `format_version` bumped to 5. `--cache-typed-selftest` proves
  `serialize(deserialize(serialize(m)))` is byte-identical for a synthetic
  `TypecheckedModule`.
- **The fold + key.** `tcut_typecheck_program` mirrors `typecheck_program_loop`
  but looks each module up by key first — `hash(module decls) + hash(inherited
  interface) + hash(cross-module tables)`, per resolution (b) — inferring only on
  a miss. A build in which every module misses is byte-identical to the uncut
  fold. Verified: the restored `TypedProgram` and `ModuleEnvDelta` are
  byte-identical to a fresh infer's (17/17 modules of a multi-module package).

### What the codec-audit lane shipped, and what actually blocked activation

The hypothesis that a residual *lossy codec arm* rendered two distinct values to
the same bytes was **disproven**. The codec is faithful: `cache_tcmodule_to_hex`
of a restored module equals that of a fresh infer for **17/17 modules**, and the
`Ty` / `Row` / `TyScheme` / `Decl` codecs were audited symmetric byte-for-byte.
Two real defects were found and fixed on the way (both gated in
`--cache-typed-selftest`):

- **Stack overflow in the interface-hash canonicalizer.** The eight per-table
  `*_pairs` builders in `compiler.cache_delta` were non-tail-recursive; over the
  ~900-entry `ty_entries` table of a full-stdlib delta the stack overflowed,
  surfacing as a spurious `non-exhaustive match`. Rewritten accumulator-tail-
  recursive (order is irrelevant — `render_table` sorts by key).
- **Slot corruption in `canon_ty`.** A `[Ty]` list slot read from a *restored*
  `TyCon` / `TyUnion` / `TyFnT` / effect `Label` and handed straight into a
  `match`-driven walk is corrupted by the stage1 compiler; a concrete-effect-row
  or tycon-args scheme then mis-canonicalizes. Fixed with the `map(slot,(a)=>a)`
  copy idiom `canon_scheme` / `canon_unioninfo` already use.

The **residual** fault was neither the codec nor a heap-layout effect, though it
presented as one: consuming a restored module tripped a `non-exhaustive match`,
and the byte-identity of `hit` and `fresh` made the value look sound. It was a
**prelude-captured binder**. `TyCon(mo, nm, args)` names its type-argument slot
`args`, which collides with a nullary stage0 PRELUDE entry: under kaic1 the slot
binds correctly but every *read* of the name lowers to the builtin, so the
encoder serialized the builtin's value and the decoder stored it into the
restored `TyCon`. Byte-identity held precisely because both sides were equally
wrong. The capture reached fourteen other functions besides the codec; #1503
fixed them and made kaic1 reject a pattern binder that shadows a prelude name, so
the class cannot recur silently. What matters for this design is the negative
result: the cut's blocker was never the codec, the fold, or the heap.

The cut is therefore **active** under `--user-cache`. Cold, warm and post-edit
builds emit C byte-identical to a plain build, and a body-only edit re-infers
exactly its own module — guarded by
`examples/cache/typedc_cut_active_byte_identical.sh`.

### The cut is correct but does not yet pay

Correctness and speedup are separate claims, and only the first one holds today.
Measured on the native backend over a 12-module × 40-function package (3889
lines), serial A/B, front-end only (`--emit=c`, no link):

| scenario | front-end |
| --- | --- |
| plain, no cache | 1833 ms |
| `--user-cache`, cut off, warm | 1834 ms |
| `--user-cache`, cut on, cold | 3285 ms |
| `--user-cache`, cut on, warm after a one-body edit | 2751 ms |

The cut saves 16% against its own cold build and still loses ~900 ms against the
same warm build with the cut off. The cost is in the blob: 27 typed blobs total
**1.6 MB** for 3889 lines of source, because every `Decl` is serialized with its
typed body as hex (two chars per byte). Decoding ~1.5 MB of hex costs more than
re-inferring twelve small modules.

So the win is gated on the blob representation, not on the fold. Restoring a flat
IR instead of reconstructing nested `[Decl]` — the shape originally proposed as a
way around the (misdiagnosed) stage1 fault — is the promising direction, now for
a different reason: size and decode cost, not corruption. Until a representation
lands whose decode is cheaper than inference, `--user-cache` builds pay the cut
rather than profit from it.

On a self-compile, a warm run with every cache layer on takes about 13 % fewer
instructions than one without the cache; the typed cut's part of that was not
isolated. Decoding blobs is 3.9 % of the samples of the warm run and decoding
types 1.0 %, so a flat representation of types alone is not the lever; see
`docs/decisions/type-representation-stays-a-tree-2026-12-22.md`. The package
was measured again before the groups below were designed: the module cut
already paid after a one-body edit, and cost time after an edit that moved or
changed a type. See *Groups of declarations*.

### The derived codec

The hand-written codec (`compiler.cache_typed`, `compiler.cache_typedprog`,
`compiler.cache_delta_io` and the per-node helpers of `compiler.cache` /
`compiler.cache_ast`) is gone: `#[derive(BinSerialize)]` on the AST and
typed-artifact types encodes the payload, `compiler.cache` keeps only the 76-byte
header, and every blob is an `Array[Byte]` read and written with
`file_read_bytes` / `file_write_bytes`. `format_version` is 12. Declaration-level
`SymId`s are dropped before encoding, because the key hashes these bytes and the
ids are positions in the stamping build's symbol table; `ESym` and `EHandle` ids
ride the wire, covered by the key.

The derived encoding costs more than the string-carried one it replaced: the
runtime boxes every `Byte` of an `Array[Byte]`, where the old codec moved bytes
with `string_slice` / `int_to_le8`. Measured serial A/B on the 43-module
`tools/kai` package, `--user-cache` plus the core cache, front-end only: cold
1.87 → 2.52 s, warm 1.32 → 1.61 s, one-body edit 1.34 → 1.69 s, emitted C
byte-identical. The codec alone on the 118 KB `protocols.kai` blob: encode ~10×,
decode ~2.2× the old codec. The representation question above therefore stands,
now with a cheaper-to-maintain codec and a costlier decode.

## Groups of declarations

The module cut has two grains of loss: a one-body edit types the whole module
again, and any change to a type, an alias, an impl or a position in one of
them types every module again. Below the module there is now a second level,
used only when a module misses.

**A group is one declaration with a body.** A body is typed against what other
declarations say, never against their bodies, so nothing larger is needed. Two
kinds of function do say what their body does, and their readers see it: a
private function without a row takes it from its body (a recursive set of them
is typed in rounds, each round under its own key), and so does a default
wrapper.

**A module's blob holds its groups apart**, each under its own key
(`compiler.module_blob`). A module whose own key hits is read whole, as before.
One that misses reads its last blob, named by a small `tg-<slot>.kab` file, and
decodes only the groups whose keys still hold (`compiler.typed_store`,
`compiler.group_memo`). The functions of the core and the libraries that are
typed on demand are kept the same way, in one blob per program.

**The key of a group** (`compiler.decl_deps`) is a digest of its own text and
of everything that text reaches: the signature of each function it names, each
type, effect and protocol whole, the impls a type has, the unions it is part
of, and what all of those name in turn. A name the resolver left as text
reaches every declaration of that name, so adding one is seen. An impl belongs
to its target type, which is how a new impl, a changed alias or a changed
effect reaches the groups that read it and no other. What stays global is the
units and the kinds. A digest is of what a declaration says, so a group typed
again to the same signature leaves its readers' keys as they were.

**The key holds no position.** Lines count from the declaration's own and local
ids from the declaration's base, and a stored result is moved to where its
declaration now stands (`compiler.ast_sites`). Three things in the compiler
depended on place and no longer do: the base of a function's local ids comes
from its identity instead of its index in the program, the temporaries the
typer binds for `??` and for a call on a union are named by the declaration
and the place inside it, and an expanded type alias takes the position of its
use.

**What is typed again although nothing it reads changed:**

- a group that raised a warning, because typing it is what prints it;
- a group that reads a refinement type whose declaration moved, because the
  type carries its predicate with its positions;
- a `test`, `bench` or `check` block that moved, when it uses `??` or calls a
  protocol operation on a union.

`--core-cache-stats` prints a `kaic2: typed-cut: ran <module>: <groups>` line
for every module that typed something.

### In memory or on disk

On disk. A build is a process of its own, and the figures below show that
reading a result back is already cheaper than typing it. The store is one
interface (`typed_store`), so a session that keeps its blobs in memory would
replace that module and nothing above it.

### Measured

12 modules of 40 functions (4 873 lines), `kaic2` to C, core cache warm, best
of three, Apple silicon, 2026-12-25. Each row compares the cache on with the
same build with it off; the two emit the same bytes.

| edit | module cut | groups |
| --- | --- | --- |
| one body | 1060 → 920 ms, −8.6 % instructions | 1050 → 880 ms, −8.8 % |
| blank lines above a module's declarations | 1050 → 1100 ms, +4.3 % | 1010 → 960 ms, −1.5 % |
| a declaration added | 1050 → 1040 ms, −1.0 % | 970 → 940 ms, −4.6 % |
| a constructor added to the first module's type | 1080 → 1090 ms, +4.5 % | 1030 → 950 ms, −0.8 % |

Through `kai build` on the native backend the one-body edit takes 1.68 s with
the cache and 1.81 s with `KAI_CACHE=0` (best of five, link included).

A first build with an empty cache pays for the keys: about 16 % more
instructions than one without the cache, up from 10 %.

**What is left of an edit's time.** On a 60-module package of the same shape, sampled
with the module cut, a warm build spends 7 % of its samples in the typing
stage, restoring included, 55 % in lowering and emitting C, 12 % in Perceus and 6 % in
monomorphisation; those last three run in full. Finer typing has little left to
give; the next gain is in not lowering and emitting what did not change.

### The gate

`tools/random-edits.py` makes a package from a seed, applies random edits to
it and requires the cached build and a clean one to agree on exit code,
diagnostics and emitted C after each, and the list of what ran to stay within
what the edit can reach. `examples/cache/typedc_random_edits.sh` runs it in
`make -C stage2 test-user-cache` within 40 s, after the past failures kept in
`tests/random_edits/`. `typedc_group_reruns.sh` pins the exact list for one
edit of each kind.
