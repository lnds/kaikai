# Decision: read only what a build reaches, one pipeline per module

**Date:** 2026-12-31
**Status:** design for implementation; slices S1 to B3 below. None is implemented.
**Builds on:** [one object and one interface per module](separate-compilation-2026-12-27.md)

## Goal

The default profile (`kai build --debug`, about to be the default) compiles at
least as fast as `go build`: from scratch, after a leaf edit and after an edit
in a module everything imports. `--release` keeps its compile time and the run
time of its programs.

## What a warm build does today

A warm build does not walk every declaration. `stage_plan` (`driver_plan.kai`),
right after `load.expand`, takes from every clean unit:

- the bodies of functions that are not `open` (`unit_strip.strip_bodies`);
- the functions no name reaches (`unit_load.loads_of` / `is_loaded`).

Everything else of a clean unit is kept: every type, constant, effect,
protocol and impl. The reach is by bare name over the whole program. Every
later stage, up to the program unit, runs on that reduced program. So a
reduced program is not new ground: validators, `instance_params`,
`fiber_cross`, the tail report and object names already work on one, and an
`open` body is what they read of a clean module.

## Measurements

Declarations of clean modules after `stage_plan`, leaf edit, `kai build --debug`
(counted by a temporary print in `plan_cut`):

| Program | Functions before / kept | Types before / kept | Core kept |
|---|---|---|---|
| generated 100k (542 modules) | 11,964 / 557 | 1,079 / 1,079 | 332 of 610 |
| bench/up, edit in `plant/item` | 8,781 / 1,560 | 1,002 / 1,002 | 394 of 610 |
| bench/up, edit in `plant/board` | 8,744 / 1,702 | 1,048 / 1,048 | |
| bench/up, edit in `door/voice` | 8,796 / 1,600 | 1,050 / 1,050 | |

Pass clock of those leaf edits, ms (load average 15 to 25):

| Program | load.expand | plan | tables to mono | units |
|---|---:|---:|---:|---:|
| hello | 0 | 4 | 28 | 8 |
| generated 100k | 164 | 99 | 285 | 165 |
| bench/up `item` | 212 | 71 | 653 | 178 |
| bench/up `voice` | 164 | 215 | 541 | 299 |

What the clean types cost, by experiment on the generated program with the root
cut to one block (38 clean functions left), with and without the 1,034 types of
modules nothing reaches:

| ms | tables | scope | kinds | alias | stamp | infer | check | mono | units |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| types kept | 17 | 25 | 23 | 12 | 15 | 64 | 26 | 17 | 155 |
| types dropped | 13 | 17 | 18 | 6 | 6 | 24 | 19 | 11 | 109 |

About 130 ms, more than the 500 clean functions cost (about 40 ms). The build
with types dropped fails at link: the program unit takes constructor rows from
the declarations (`driver_units.program_of`), so those must come from the unit
records.

## Decisions

1. **Types and constants are reached like functions.** A clean sum or record
   type or a constant nothing reaches leaves the program in `stage_plan`.
2. **The reach follows visibility, not the bare name alone.** A name spelled in a
   module resolves in that module, in what its file imports, in the core, or in
   a module it spells as a qualifier (`kai info packages`, Imports). Today one
   `name` or `render` pulls every homonym of the program.
3. **The same set is then what is decoded**: the module interface is its parsed
   declarations without bodies, each decodable alone.
4. **From scratch, all modules are dirty**: the passes run one closure per unit
   in parallel over shared frozen tables.

Stored typed or resolved tables stay rejected
([why the typed cache was removed](typed-cache-removed-2026-12-27.md)). A public
signature is complete as written: `fn_scheme_of_decl` (`infer_env_schemes.kai`)
builds a scheme from a `DFn` alone, so every table is built by the code that
exists, from less input.

## The reach

The graph is the one that already decides which units are clean: the rows of
`unit_surface` (`names`, with a type's constructors; `refs`, every identifier of
the head, the initialiser and the open bodies, including patterns and string
holes), joined in `unit_reach`. `core_reach` follows expression positions only
and `rc_type` drops type names, so it cannot prune types.

**Work items** are (referring module, name). A name reaches the rows of that
name in:

- the referring module;
- the modules of its `MScope` entries and opens (`EP_Mod`'s scopes);
- every module whose name the referring module spells (qualified access to a
  module another file loaded);
- the core.

**Seeds:** the text of the root and of every dirty module (`writes`), the minted
names (`core_reach.reach_minted_names`), and the `refs` of every row that is
never dropped.

**Widening, which keeps diagnostics identical:** a name a dirty module or the
root spells that no visible row answers reaches every homonym, as today, so
"`x` is not imported in this file" still finds its module. A name a dirty module
*declares* also reaches every homonym, so collision checks see both sides.

**Never dropped:** every declaration of a dirty module and of the root; the
core unit's types and constants; impls, protocols, effects, type and effect
aliases, kinds, theories, units, externs, C exports, `#[constructor]` functions;
a type under `#[derive]` (its impls are minted from the wrapper and have no row
of their own); the pinned and called core modules (`is_pinned`); a row with no
name (`Reach.loose`).

**Dropped when not reached:** functions, constants, sum and record types without
`derive`. On bench/up 372 of 1,064 types outside test files are derived and stay.

**Why visibility is enough.** There is no re-export. A package import is the
entries `load.expand` wrote in the importer's `MScope`. Calls the compiler
inserts are in `reach_minted_names` (which holds the pipe functions `map`,
`flat_map`, `filter`, `each`, dispatched by the head type and not by an import)
or in `reach_called_modules`. A minted name has no referring module, so it
reaches every homonym.

Counted offline on bench/up (a script over the sources that imitates the rule,
not the compiler), the clean functions plus types a leaf edit keeps go from about
2,600 to: 640 (`voice`), 1,180 (`item`), 1,430 (`board`). Without the widening:
400, 415 and 500. Widening is loose because local names spell functions of
unrelated modules; tightening it needs a restart on error and is left for later.

## Slice 1 in detail

**Rows say what may go.** `SurfaceRow` (`unit_surface.kai`) gains `kept: Bool`,
set by `decl_part`: false for functions, constants and underived sum or record
types; true for everything else, impls and `#[derive]` wrappers included.

**The names reached.** A breadth-first walk over the rows of every
`PlannedUnit.shown.mods`, indexed by each of `names`: a row reached by any name
adds its `refs`. Seeds: `writes` of the dirty units (the root among them),
`reach_minted_names`, the `refs` of every `kept` row, and the name of every clean
function `is_loaded` keeps (so its signature's types come in). It needs no
`Reach` value, which is absent on a memo hit. Function pruning does not change.

**What is filtered.** In `plan_cut` (`driver_plan.kai`), beside `loaded_mod`: a
`DConst`, or a `DType` with a `TBSum` or `TBRecord` body and no transparent
wrapper carrying `derive`, of a clean non-core module outside `is_pinned`, whose
name and constructor names are all unreached. `unread` lists the dropped type,
constructor and constant names too.

**Capacity.** `validate_variant_capacity` counts over the program. Count the
variants of the unpruned declarations in `plan_cut`; above
`variant_ctor_limit()`, drop no type.

**The program unit.** `UnitTells` (`unit_record.kai`) gains `types: [Decl]`, the
`DType` declarations of `BackUnit.decls`, filled where `tells_of` is called.
`program_of` (`driver_units.kai`) then takes its input as: the declarations of
`mono_decls` that are neither functions nor `DType`, then
`flat_map(tells, .types)`, then `flat_map(tells, .impls)`. Fresh and stored units
go through the same field, so a pruned and a full build give one program unit.
Constructor and head numbers follow that order; unit objects name both by symbol
(`ctor_num_linked`, `HnLinked`), so no object depends on it. A type wider than
the byte cap is numbered from its own declaration alone. `back_door` of a dirty
unit runs on the pruned declarations, which hold every type the unit reaches.
The core unit keeps its order, which matters for the declarations it holds twice.

**`KAI_FULL_LOAD`.** When set, `plan_cut` takes the cold branch (no function,
type or constant is filtered; bodies are still stripped). Add it to the
variables `shapes_object` (`object_env.kai`) ignores, so both builds name the
same objects.

## Whole-program facts

With the list above kept, what a dropped type or constant can change:

| Fact | Where | What the slice does |
|---|---|---|
| Constructor capacity of the program | `validate_variant_capacity` | no type is dropped above the limit |
| Constructor rows, type homes, constructor owners | `program_unit` through `register_variants`, `type_home_table`, `ctor_owners` | rows come from `UnitTells.types` |
| Union variant spelled like a type | `validate_union_collisions_decls`, root unions only | covered: the root declares the variant, so its homonyms are reached |
| Two declarations of one name | `ts_collect`, `es_collect`, `nu_const_coll`, the `*_name_collisions` checks | covered: a use of the name reaches what is visible, a declaration reaches all |
| Suggestions naming a dropped declaration | `unread` | lists them |

Coherence of impls, extern homes, kind homes, drop bindings and default effects
read declarations that are never dropped, and run where they run today. The tail
report and the recursion facts run over `UnitTells.nodes` at the end of the
build (`tail_lines`, `program_of`). Handlers that cross modules are reached
through effects, which are never dropped. Two clean modules that conflict were
rejected when the one that made them meet was dirty; this is already the rule
for dropped functions.

## The interface file

It replaces the parse cache (`user_cache.kai`): same key (content of one file
under its home), same directory, same moment of writing.

```text
header   KAB2 magic, format, payload digest   (cache.cache_blob)
summary  decoded on every build
           imports     each `import` line: path, intro, line, column
           exports     public names, unstable names
           rows        the parser's [NEnt]
           aliases     (alias name, target) for function types
           index       per declaration: names, class, never-dropped flag,
                       signature offset and length, body offset and length
sigs     one blob per declaration: the Decl with its body replaced by EUnit,
         as decl_iface.ifaces_of leaves it
bodies   one blob per body that is not part of its signature
```

A full decode (`sigs` plus `bodies`) gives the same `[Decl]` as parsing; the
cold against warm fixture of the parse cache holds that. A dependency decodes
the summary, the signatures of reached entries and the bodies of reached
functions that are `open` in the unit's `.front` record. No tree is built for
what nobody reaches, so no runtime primitive is needed.

Order of a build: read and hash each file; read the summary (parse when there
is none); follow its imports; plan from texts and records; compute the reach;
decode. A module whose file the store has never seen is parsed and is dirty.

A body edit changes no row of a function that is not open, so no importer is
invalidated (`unit_plan`, the `asked` field of the record). This does not change.

## What each pass takes from other modules

All of it is in the reached declarations; "rows" is the symbol table, built from
every summary.

| Pass | Takes from other modules |
|---|---|
| load.expand (`driver_imports.expand_imports`) | imports, paths, exports, unstable names, rows, names for the unused-import ledger |
| load.symtab (`st_program`) | rows |
| plan (`unit_plan`) | texts, import scopes, function-type aliases, `.front` records |
| precut (`core_cut`) | core bodies; the core is one unit |
| tables (`stage_tables`) | module entries, scopes and picks, constructors of picked types |
| scope, access (`driver_scope`) | contested types, effects and constants; private names of imported modules |
| kinds, alias (`driver_kinds`) | refinement ids, layouts, kind registry, aliases, record field order, program checks |
| region, lower (`driver_lower`) | effect defaults, protocols, derives and impls of reached types |
| stamp, infer (`driver_solve`, `typed_fold`) | signatures, type homes, unions; one `ModuleEnvDelta` per module |
| check | callee `requires`, signatures for needs, protocol registry |
| mono (`copy_front`) | `open` bodies of copied generics, forwarders |
| units (`driver_units`, `back_door`) | signatures of callees, unit records below, type and impl rows for the program unit |

What makes kaikai harder than Go here: effect rows are written on public
signatures; impls are never dropped (go has no orphan instances to find either,
but the cost here is one head type per impl); derives expand on reached types;
inlining across units is off in `--debug`; constants are literal in the
declaration or a getter in their own object; units of measure are never dropped;
the core is one unit shipped compiled, 28 ms of front end per build.

## One pipeline per module

For from scratch. **Unit:** a module or a whole import cycle (`unit_groups`;
cycles are legal inside a package, `report_import_cycle` rejects them across),
and the core. Interfaces come from parsing alone, so no unit waits for another
before typing:

1. **Parallel:** read, hash, lex, parse.
2. **One thread:** import graph, symbol table, plan, shared tables.
3. **Parallel, one closure per dirty unit:** scope, kinds, alias, region, lower,
   stamp, infer, check, copy, lower to KIR.
4. **In levels of the calls between units** (`driver_units.levels_of`):
   ownership, then emission.
5. **One thread:** program unit, tail report, link list.

Each `stage_*` splits in `tables(ifaces)` and `apply(tables, unit)`, from the
last stage backwards, one stage per step. Shared tables are frozen. A unit that
mints rows writes an overlay on the symbol table instead of `st_extend`, which
rehashes it all; `SymId` is derived from class, home and name, so no id depends
on order. A unit returns its diagnostics per stage; the driver prints by stage,
then by unit in program order, and stops after the first failing stage.
`--holes-json`, `kai check`, the dumps and every mode where `keeps_units` is
false run the whole program on the same code. One `__par_map` over unit
closures is the shape the runtime pays for; a ready queue only if levels idle.

## Generics

Instances are made by `copy_front` (stage mono) and `copy_units` in the back
half, where each unit defines the copies it reaches under a digest name the
linker merges (`linkonce_odr`, `weak` in C). Dropping duplicates at link is done.
What is left is buying per unit, inside step 3: `--debug` copies only generics of
the buyer's module, except those with `handle` or `await` on a type parameter and
`#[specialize]`, whose bodies are `open`. Debug line tables must name every
module whose body was decoded, as a copy of an imported generic does today. The
unit store needs no new record for a copy.

## Migration

**Gates of every slice**, run from the repo root with `stage2/kaic2` built from
the branch:

```sh
./tools/symid-names-gate.sh --static && ./tools/compiler-lint-ratchet.sh
./tools/core-early-cut-gate.sh
make -C stage2 test-unit-edits test-unit-read-store test-modules test-diagnostics
make -C stage2 selfhost
```

`bin/kai fmt --check` on each touched file, and `tools/gen-runtime-bc.sh --force`
if the runtime or stage0 changed.

The oracle for pruning is `tools/unit-edit-gate.py`: it compares each build over
a kept store with one over an empty store, where nothing is clean and so nothing
is pruned. On bench/up, copy a warm store twice, edit, build once with
`KAI_FULL_LOAD=1` and once without: same object names, same program unit, same
messages.

| # | Slice | Files (`stage2/compiler/` unless said) | Moves | Proof beyond the common gates |
|---|---|---|---|---|
| S1 | Type rows in unit records; drop unreached underived types and constants, by bare name | `unit_surface`, `unit_load`, `driver_plan`, `unit_record`, `driver_units`, `object_env`; `tools/unit-edit-gate.py` | generated 100k leaf edit: about 130 ms (experiment) | new `PARTS` entries in the gate: a type nothing names, a type named only inside a closed body, a constant nothing names, a derived type nothing names, a union member |
| S2 | The reach follows visibility, with the two widenings | `unit_reach` (rows gain their module), `unit_load`, `unit_plan`, `driver_plan`; the gate | bench/up leaf edit: clean declarations 2,600 to 640-1,430 (offline count, derived types not subtracted) | gate entries: a name not imported, a homonym in an unimported module, a qualified unimported module, a pipe on a type of an unimported module |
| S3 | Interface file in place of the parse cache; a full decode equals a parse | `user_cache`, `cache` | nothing alone; enables S4 | `make -C stage2 test-user-cache` with a cold against warm case for every declaration class |
| S4 | Summary first, reach before decoding, decode what is reached | `driver_imports`, `driver_front`, `driver_load`, `driver_plan`, `unit_plan` | `load.expand` plus `plan`: 260 to 380 ms today, target under 80 | same store contents as S3 on the generated program and bench/up |
| B1 | Per unit closure for check, copies, KIR | `driver_mono`, `copy_front`, `copy_inst`, `driver_units` | from scratch: `mono` leaves the serial path | `tools/check-threads-gate.sh`, `tools/copy-policies.py` |
| B2 | Infer and stamp join the closure | `typed_fold`, `driver_solve`, `resolve_program` | from scratch | `tools/check-threads-gate.sh` |
| B3 | Lower, alias, kinds, scope join it; symbol overlay | `driver_lower`, `driver_kinds`, `driver_scope`, `symtab` | from scratch under 3 s | `tools/check-threads-gate.sh`, `tools/unit-text-gate.py` |

**Order and lanes.** One lane does S1, S2, S4: they share `driver_plan` and
`unit_load`. S3 is a second lane, starting at once; S4 needs it. A third lane
does B1, B2, B3 after S1 merges, since both edit `driver_units`. Branch
`go/dag` also edits `driver_units` (`build_of`, `finish`) and the segmented
scope passes: S1, B1 and B3 start from a base that holds it.

## Risks and unknowns

- The visibility rule must match the resolver exactly. A path it misses (a
  desugar that mints a call to a library function no file imports, a package
  import that re-exports) drops a declaration that is used: a build error or a
  link error, not silent. The minted names and called modules are the known
  cases; the oracle run over the corpus and bench/up is how the rest is found.
- A type met only through inference has its name on some signature or field the
  reach follows; a type found by shape alone would break this. None is known.
- The bench/up figures after S2 are counts from a script, not timings.
- What S1 gains on bench/up is not measured; its derived types stay, so it is
  less than on the generated program.
- What a clean declaration costs on bench/up (about 130 us, against 40 on the
  generated program) is not broken down per stage.
- `plan` took 71 to 215 ms on bench/up in three runs; not explained.
- After S2 and S4 a leaf edit still pays the core (28 ms), the root, the dirty
  unit, the program unit and about 300 ms outside the compiler.
- Memory from scratch (2.9 GB) falls only if a unit's trees are dropped at the
  end of its closure.
- A root with 520 unused imports spends 3 s in `lower`, apparently rendering the
  warnings. Unrelated to this design.
