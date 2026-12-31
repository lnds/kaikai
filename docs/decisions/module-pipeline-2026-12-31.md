# Decision: interfaces read per declaration, one pipeline per module

**Date:** 2026-12-31
**Status:** draft. Sections marked (unverified) rest on reading names and
signatures, not the whole pass.
**Builds on:** [one object and one interface per module](separate-compilation-2026-12-27.md)

## Goal

The default profile (`kai build --debug`, about to be the default) compiles at
least as fast as `go build`: from scratch, after a leaf edit and after an edit
in a module everything imports. `--release` keeps its compile time and the run
time of its programs.

## Where the time goes

Generated 100k line program (542 modules), one leaf edit, `kai build --debug`,
machine loaded (load 37), milliseconds from `KAI_PASS_CLOCK=1`:

| Stage | ms | Stage | ms |
|---|---:|---|---:|
| load.expand | 168 | lower | 35 |
| load.symtab | 16 | stamp | 27 |
| plan | 103 | infer | 78 |
| tables | 20 | check | 34 |
| scope | 32 | mono | 28 |
| kinds, alias | 39 | units | 217 |

Whole build 1.24 to 1.33 s; `go build` on the same program 0.51 s (quiet
machine). One module is dirty; every stage above still walks all 542.

From scratch: 4.94 s against 3.38 s, on about 5 of 16 cores. The passes run one
after the other over the whole program.

## Decisions

1. **The interface of a module is its declarations in parsed form, without the
   bodies, stored so that each one decodes alone.** It is not a set of typed
   or resolved tables.
2. **An importer decodes only the declarations its code reaches by name**, and
   runs the existing passes over "the dirty modules in full, plus the reached
   declarations of the clean ones".
3. **From scratch, all modules are dirty and the same code runs**: the tables
   are built once from interfaces, then each module runs its own chain on one
   thread.
4. **A build that finds any diagnostic in the reduced program starts over with
   every declaration loaded.** Only the error path pays, and messages,
   suggestions and their order are those of a full build by construction.
5. **Whole-program facts come from a small program index** (symbol rows and
   summaries) that every build loads for every module, never from declarations.

Why this form and not stored tables: public signatures are complete as written.
`fn_scheme_of_decl` (`infer_env_schemes.kai`) builds a scheme from a `DFn`
alone: parameters must be annotated, an omitted return is `Unit`, an omitted
row is empty. So nothing about an importer needs a body to be typed, and every
table a pass builds is built by the code that exists today, from less input.
Stored tables would need one codec and one invalidation rule per pass.

The exceptions, where a body is part of what a module shows, are the ones
`unit_surface.kai` already marks `open`: generic functions, functions that take
a function, contracts, forwarders, private functions whose type or row is read
off the body, and the members of a tail cycle. Effect default clauses and the
value of a literal constant stay in the declaration (`decl_iface.ifaces_of`).

## The interface file

It replaces the parse cache (`user_cache.kai`): same key, same directory, same
moment of writing, a different layout. The key is the content of one file under
its home, so it needs no invalidation of its own.

```text
header   KAB2 magic, format, payload digest   (cache.cache_blob)
summary  decoded whole on every build
           imports     each `import` line: path, intro, line, column
           exports     public names, unstable names
           rows        the parser's [NEnt] (class, name, home, exported, mint)
           aliases     (alias name, target name) for function types
           index       one entry per declaration:
                         names (as unit_surface.decl_names), proto, head,
                         flags, signature offset and length,
                         body offset and length
           facts       the program index entries of this module (below)
sigs     one blob per declaration: the Decl with its body replaced by EUnit
bodies   one blob per body that is not part of its signature
```

`flags`: `always` (decode in every build), `exported`, `is_type`, `is_impl`,
`is_fn`, `is_block`, `has_contract`.

- Decoding a module in full is `sigs` plus `bodies`; it must give the same
  `[Decl]` as parsing, and the cold against warm fixture of the parse cache
  holds that.
- Decoding it as a dependency is the summary, then the signatures of reached
  entries, then the bodies of reached entries whose function is `open` in the
  unit's `.front` record (`ModSurface.open`).
- No tree is built for a declaration nobody reaches. Reached ones are built
  node by node with `from_bytes`, as now. The typed cache failed because it
  decoded whole typed modules; here the input is signatures, and only the used
  ones. No runtime primitive is needed.

**Invalidation does not change.** `unit_plan` decides which units are clean from
the text of each unit and the digest of what it can reach of the others
(`unit_surface`, `unit_reach`, the `asked` field of the `.front` record). A body
edit changes no row text of a function that is not open, so no importer moves.
In `--debug` nothing is inlined across units (`BackOpts.inline` is false), so
`moved_pasted` only concerns the default and release profiles.

**When the plan runs.** Today `load.expand` decodes every module and then `plan`
reads them. The order becomes: read and hash each file, read the summary (parse
the file when there is none), follow the imports it lists, plan from texts and
summaries, then decode: full for dirty units and the root, reached for the rest.
`fn_aliases` (`driver_plan.kai`) reads the summaries instead of declarations.

## What is reached

Start: every name spelled in a dirty unit (`ModSurface.writes`), the names the
compiler calls on its own (`core_reach.reach_minted_names`, the called and
pinned modules) and every `always` entry. Close over the `refs` of each reached
row, which is what `unit_reach.reach_of` and `unit_load.loads_of` do today.
Names are followed as spelled, so a homonym adds, never removes.

`always`: effects with default clauses, extern declarations and C exports (the
FFI header lists them all), kinds, theories, habitants and `use kind` lines,
`#[default]` sites, impls whose head is not a nominal type of some module, and
for a test, bench or check build the blocks it keeps.

An impl is reached when its head type is reached. The orphan rule puts `impl P
for T` in the home of `P`, `T` or an argument head, and no code forms or looks
at a value of `T` without reaching `T`. The run-time registry of impls does not
come from here: the program unit takes it from the unit records (`UnitTells.impls`).

## The program index

Loaded for every module on every build, flat, no trees. Each row below is a fact
that crosses modules that need not import each other.

| Fact | Read by today | Held as | Checked or applied in |
|---|---|---|---|
| Names declared twice (types, effects, constants, constructors) | `ts_collect`, `es_collect`, `nu_const_coll`, `spec_names.sym_contested`, `impl_symbol_renames` | the rows | `load.symtab`, `scope` |
| Two modules give one bare name to the root | `nr_report_program_tab` | rows and exports | `check` |
| A variant claimed by two unions | `validate_union_collisions_decls` | (variant, parent, home) | `alias`, over the index |
| Variant capacity, `#[constructor]` uniqueness | `validate_variant_capacity`, `validate_constructor_uniqueness_decls` | (type, count), (type, fn) (unverified: both may be per home) | `alias` |
| One extern type name, one signature per C symbol | `validate_extern_type_homes`, `validate_extern_fn_homes` | (symbol, home, signature digest) | `alias` |
| Two kinds with one name | `validate_kind_homes` | the decls, `always` | `kinds` |
| Coherence: one impl of a protocol for a head | `validate_impls` with `seen` | nothing: a duplicate needs an import cycle, which is one unit (unverified for `Into[A]`) | `lower`, per unit |
| Constructor numbers, type heads, impl table, runners, `main`'s defaults, reused constructors | `program_unit`, `driver_units.program_of` | unit records, which gain the type rows now taken from `mono_decls` | `units`, the program unit |
| Tail recursion through other units | `kt_recursive` | `UnitTells.graph`, `.misses` | `units` |
| Which parameters a generic settles (`handle`, `await`) | `instance_params` (program fixpoint) | per exported function, in its unit record | `mono` |
| What a generic sends to a fiber | `fiber_cross`, `spawn_cross` | per exported function | `check` (unverified) |

The last two are computed from bodies, so they are facts of a compiled unit: they
go in `UnitFront` and in the digest of what the unit shows.

## What each pass takes from other modules

"Reached decls" means the pass needs no change: its input for a clean module is
the reached part of the interface.

| Pass | Takes from other modules | From the interface |
|---|---|---|
| load.expand (`driver_imports.expand_imports`) | import graph, file paths, exports, unstable, package, rows, names for the unused-import ledger (`rs_note_names`) | summary |
| load.symtab (`st_program`) | rows of every module | summary |
| plan (`unit_plan`) | texts, import scopes, function-type aliases, `.front` records | summary and records |
| precut (`core_cut`) | core bodies | unchanged: the core is one unit |
| tables (`stage_tables`) | `ME` entries, file scopes and picks, constructors of picked types (`sel_with_ctors`), `package_picks` over rows | summary and reached decls |
| scope (`stage_scope`) | contested effects, types, constants; alias candidates; effect ops by name (`rqc_collect_fx`) | rows for what is contested, reached decls for aliases and ops |
| access (`stage_access`) | private names of other modules (`validate_pub_access`) | rows |
| kinds (`stage_kinds`) | refinement alias ids, extern types and type homes for layouts, kind registry, unit aliases | reached decls; kind declarations `always` |
| alias (`stage_alias`) | effect and transparent aliases, record field order, program checks | reached decls and the program index |
| region (`stage_region`) | effect defaults (`default_sites_of`) | `always` decls |
| lower (`lower_protocols`) | protocols, derive generators, impls for derive and `Eq`/`Ord` judging, binser types | reached decls |
| stamp (`resolve_program`, `stamped_registry`) | every callable's name and arity, type homes, unions | reached decls |
| infer (`typed_fold`) | per module `ModuleEnvDelta` (schemes, sums, records, unions, op arities, constructors, must-use), `head_owners`, `carriers`, row kinds | computed from reached decls by `module_front` as today |
| check (`stage_check`) | callee `requires` (`call_site_diags`), signatures for needs (`program_needs`), protocol registry, FFI imports | reached decls; `open` bodies where the needs of a private function are read |
| mono (`copy_front`) | bodies of imported generics that are copied, forwarders (`inline_trivial_forwarders`), takers of known functions | `open` bodies; program index |
| units (`stage_units`, `back_door`) | signatures of every callee (conventions, constructors, slots), facts of units below | reached decls and unit records |

What makes kaikai harder than Go here, and where each is answered: effect rows
(written on public signatures, so in the interface), protocols and impls (reach
by head; program unit from records), derives (expand on the reached type;
`unit_strip.strip_derived` already removes their bodies), inlined small bodies
(off in `--debug`; open bodies otherwise), generic specialisation (below),
constants (literal in the declaration, else a getter in its own object), units
of measure (kind declarations are `always`), the core and its cut (one unit,
already shipped compiled; its interface is loaded the same way once it has one).

## One pipeline per module

**Unit:** a module, or a whole import cycle (`unit_groups`), and the core.
Cycles are allowed inside one package and an error across packages
(`driver_imports.report_import_cycle`); that stays.

Interfaces come from parsing alone, so no unit waits for another before typing:

1. **Parallel:** read, hash, lex and parse every file that has no interface.
2. **One thread:** import graph, symbol table from all rows, plan, decode, and
   the shared tables, built by running the passes' table halves over the
   interfaces.
3. **Parallel, one closure per dirty unit:** rewrite its declarations (scope,
   kinds, alias, region, lower, stamp), infer, check, copy, lower to KIR.
4. **In levels of the calls between units** (`driver_units.levels_of`, as now):
   ownership, which needs the facts of callees; then emission, unordered.
5. **One thread:** program unit, tail report, link list.

This needs each `stage_*` split in two: `tables(ifaces)` and
`apply(tables, unit)`. The split is the bulk of the work. It can be done from the
last stage backwards, each step moving one stage into the closure of step 3.

**Shared state.** Everything from step 2 is read-only and frozen. The symbol
table is the base; a unit that mints rows (lowering, derives, refinements)
writes them to its own overlay (`SymTab` lookup: overlay, then base), in place
of `st_extend`, which rehashes the whole table. `SymId` is derived from class,
home and name, so no id depends on the order or the thread. Instance numbers of
copies and any counter that names a lambda or a temporary must start per unit
(unverified: find them with the object comparison).

**Determinism.** A unit returns its diagnostics as a value, one list per stage.
The driver prints by stage, then by unit in program order, and stops after the
first stage at which any unit failed, which is today's order and today's cut.
`--holes-json`, `kai check`, the dumps and every mode for which `keeps_units` is
false use the full program on the same code.

**Threads.** `__par_map` maps a large stack per helper and freezes its inputs,
so it does not pay for short passes. One call per build over whole unit closures
is the shape that does. A runtime primitive for a ready queue is added only if
measuring shows idle cores between levels.

## Generics

Where instances are made today: `copy_front` (stage mono) over the whole typed
program, `copy_budget.buy` per function, and `copy_units` in the back half, where
each unit already defines every copy it reaches under a name that is a digest of
its code, which the linker merges (`linkonce_odr`, `weak` in C).

So dropping duplicates at link is done. What is left is to buy per unit:

- `--debug`: `copies_debug()` copies only generics of the buyer's own module.
  The exception is `always`: a generic with a `handle` or an `await` on its own
  type parameter, and `#[specialize]`. Those bodies are `open`, and their
  settled parameters are in the program index. Everything else imported runs as
  the shared copy with dictionaries, which needs its signature alone.
- Other profiles: the budget of a function depends only on what it reaches, so
  buying per unit gives the same copies. The bodies it reaches are `open` in the
  interfaces and decoded on demand.
- Needs: a public function states them; private ones are inferred inside their
  unit (`infer_needs` per unit, stated needs for imports).
- Debug information: a copy of an imported generic keeps the lines of its home
  file, as a copy does today (`DebugFiles` must name every module whose body
  was decoded). The unit store needs no new record: the copy is part of the
  unit's code digest (`unit_code.unit_code`).

## Migration

Every slice: objects and diagnostics identical to a build with the reduced
loading off (`KAI_FULL_LOAD=1`), which is the oracle while this lands; selfhost
fixed point; `tools/unit-edit-gate.py`; `tools/core-early-cut-gate.sh`; the cheap
gates. Figures are estimates from the table above, to be replaced by
measurements.

| # | Slice | Files | Moves (100k leaf edit unless said) | Gate added |
|---|---|---|---|---|
| A1 | Interface file: indexed layout in place of the parse cache; full decode equal to parse | `user_cache.kai`, `cache.kai` | none (enables) | cold against warm fixture |
| A2 | Summary first: plan before decoding; clean units decode signatures and open bodies | `driver_imports.kai`, `driver_front.kai` (`Ahead`, `ResolveState`), `driver_load.kai`, `driver_plan.kai`, `unit_plan.kai` | load.expand and plan, about 270 to 80 ms | same objects |
| A3 | Decode only reached entries; restart with full load on any diagnostic | `unit_load.kai`, `unit_reach.kai`, `driver_plan.kai`, `driver.kai`, the program index checks in `driver_kinds.kai` | tables to mono, about 330 to under 80 ms | negative corpus identical; new cases for each row of the program index |
| A4 | Back door and program unit from unit records and reached decls | `unit_record.kai`, `driver_units.kai`, `back_door.kai`, `program_unit.kai` | units, about 217 to 100 ms | program unit text identical |
| B1 | Per unit closure for KIR, copies and check (`apply` of mono, check) | `driver_mono.kai`, `copy_front.kai`, `copy_inst.kai`, `instance_params.kai`, `fiber_cross.kai`, `driver_units.kai` | 100k from scratch, mono 540 ms off the serial path | `tools/check-threads-gate.sh`, `tools/copy-policies.py` |
| B2 | Infer and stamp join the closure | `typed_fold.kai`, `driver_solve.kai`, `resolve_program.kai` | from scratch, stamp and infer | same |
| B3 | Lower, alias, kinds, scope join it; symbol overlay | `driver_lower.kai`, `driver_kinds.kai`, `driver_scope.kai`, `symtab.kai` | from scratch under 3 s | same |
| B4 | Ready queue, only if levels idle | runtime | from scratch | thread gate |

A1 and A2 are the first lane: most of the leaf edit front end for the least new
machinery. A3 depends on A2. A4 touches `driver_units.kai` like B1, so they are
one lane or go one after the other. B1 can start in parallel with A1 to A3: it
shares no file with them. B2 and B3 follow B1. `dsymutil` and the link are
another lane's.

Expected leaf edit after A4: about 250 ms in the compiler plus 300 ms outside,
0.55 s, and under 0.5 s with `dsymutil` off the build's path.

## Risks and unknowns

- The share of each stage that clean modules cost is not measured. Add counts of
  declarations per stage before A3; if the dirty unit and the core dominate, A3
  gains less than stated.
- A leaf's reach may be most of a real program (hub types with many fields, a
  `Show` impl on everything). The benchmark's modules share little. Measure on
  `bench/up`.
- A reduced program that accepts what the full one rejects raises no diagnostic,
  so the restart does not catch it. Only the program index rows stand between:
  round two must go through every `validate_*` and every `iface_decls(known)`.
- Orderings and counters that depend on the whole declaration list (tables built
  by fold, lambda numbering, `rk_table`, `head_owners` precedence) would change
  object bytes. The object comparison finds them; their number is unknown.
- `module_front` folds the delta of every earlier module in order. With a reduced
  program it folds less; a name that resolves only through a module nobody
  imports would now fail, which triggers the restart and would succeed there.
  Such a program makes every build of it pay twice.
- The tables half of step 2 is serial and, from scratch, covers every signature.
  Its cost after the split is unknown.
- Memory from scratch (2.9 GB against 0.37 GB) falls only if a unit's trees are
  dropped at the end of its closure; the whole-program lists the driver keeps
  in `cx` must go.
