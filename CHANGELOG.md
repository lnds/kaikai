# Changelog

All notable changes to kaikai are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).
This project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html);
prior to 1.0.0 minor versions may break backwards compatibility (see CLAUDE.md
"Backward compatibility — not promised until post-MVP").


Core language closed under the revised 3-level gate (`docs/stage2-design.md`
§"Update 2026-04-27 (post-REOPEN final)").

### Gate met

- **Level 1 (mechanical)**: `make selfhost` + `make -C stage2 selfhost-llvm`
  byte-identical fixed point; `make test` clean (incl. `test-demos-core`
  and `test-aspirational`).
- **Level 2 (audit + invariant verifier)**: every `_ -> k` wildcard in
  every AST walker pass justified or explicit (`7bd5a68`); rep invariant
  (b) — protocol-dispatcher references outside enclosing binders — runs
  on every compile via `validate_typer_invariants` (`0afc2a9`).
- **Level 3 (demo gate)**: `make demos-no-regression` baseline 18 OK
  + PASS demos in `demos/`; `make -C stage2 test-aspirational` runs
  `examples/aspirational/event_logger` (custom Logger effect + handler
  + effectful HOF callbacks + sum-type-with-payload `#derive(Show)`).

### Added (across the build-up to Core)

- Stages 0 / 1 / 2 (m1-m6), all with `selfhost-llvm` fixed-point green.
- Effects + handlers + parametric effects + per-instance dispatch
  (m7a / m7b / m7c).
- Ergonomic sugars: trailing lambdas, `@cap`, `var`, `a[i]`, aliases,
  `todo!`, record punning, `@` as-patterns, pipeline `_`, `++`,
  `!` postfix on `Option` / `Result` (m7b / m7d / m7e §13).
- Fibers, structured concurrency, actors with supervision (m8 v1 type
  surface; runtime is inline-eager — real scheduler is m8.x).
- Typed holes (m10).
- Perceus basic memory management (m5 rounds 1-3) + capture incref
  (m5.x #2). Linear-consumption runtime closed in v0.2.0.
- Units of measure (m12.5).
- Single-dispatch protocols + 5 stdlib protocols + `#derive(Show, Eq,
  Hash, Ord)` for records and sum types (m12.8 + m12.8.x + m12.8.z).
- Atomic per-stream effects (`Stdout` / `Stderr` / `Stdin`) with
  `Console` and `Io` aliases (m12.8 Phase 4b).
- Parametric `impl[u: Unit] Show for Real<u>` (m12.8 Phase 2).
- m12 self-host checkpoint: byte-identical fixed-point of
  `kaic2 stage2/compiler.kai`.
- Both backends (`--emit=c`, `--emit=llvm`) at parity for every shipped
  feature.

### Notes on remaining structural debt

The runtime still carries two of the three structural deficits audited
on 2026-04-28 (Linus + Eric). After v0.2.0 the third one (RC fictional)
is closed:

1. ~~RC fictional at runtime.~~ **Closed in v0.2.0 by R1 Phase 3.**
2. **Fibers do not suspend.** m8 v1 is inline-eager — `Spawn.spawn`
   runs the thunk synchronously, `await` is identity, `select` cannot
   interleave, `Cancel` cannot be delivered (no yield points). The
   BEAM-style structured-concurrency claim is type-check-only.
   Target of the **R2** lane (m8.x real fiber scheduler).
3. **m4c monomorphisation is an identity pass.** The
   `try_rewrite_show_dim_real` shortcut in m12.8 Phase 2 confirms it;
   polymorphics with `EHandle` in the body collide on `clause_fn_name`.

[Unreleased]: https://github.com/lnds/kaikai/compare/v0.8.0...HEAD
[0.8.0]: https://github.com/lnds/kaikai/compare/v0.7.2...v0.8.0
[0.7.2]: https://github.com/lnds/kaikai/compare/v0.7.1...v0.7.2
[0.7.1]: https://github.com/lnds/kaikai/compare/v0.7.0...v0.7.1
[0.7.0]: https://github.com/lnds/kaikai/compare/v0.6.0...v0.7.0
[0.6.0]: https://github.com/lnds/kaikai/compare/v0.5.1...v0.6.0
[0.5.1]: https://github.com/lnds/kaikai/compare/v0.5.0...v0.5.1
[0.5.0]: https://github.com/lnds/kaikai/compare/v0.4.1...v0.5.0
[0.4.1]: https://github.com/lnds/kaikai/compare/v0.4.0...v0.4.1
[0.4.0]: https://github.com/lnds/kaikai/compare/v0.3.0...v0.4.0
[0.3.0]: https://github.com/lnds/kaikai/compare/v0.2.2...v0.3.0
[0.2.2]: https://github.com/lnds/kaikai/compare/v0.2.1...v0.2.2
[0.2.1]: https://github.com/lnds/kaikai/compare/v0.2.0...v0.2.1
[0.2.0]: https://github.com/lnds/kaikai/compare/v0.1.3...v0.2.0
[0.1.3]: https://github.com/lnds/kaikai/compare/v0.1.2...v0.1.3
[0.1.2]: https://github.com/lnds/kaikai/compare/v0.1.1...v0.1.2
[0.1.1]: https://github.com/lnds/kaikai/compare/v0.1.0...v0.1.1
[0.1.0]: https://github.com/lnds/kaikai/releases/tag/v0.1.0

## v0.217.0 (2027-01-02)

### BREAKING CHANGE

- a let whose pattern some value would miss, such as
let Some(x) = e or let [a, b] = xs, is now a compile error; use match.

### Added

- **syntax**: one spelling for builtins, case functions and as-patterns (#3860)
- **lint**: suggest shorter spellings, and stage the formatter rewrites (#3861)
- **syntax**: labelled arguments for records, variants and calls (#3859)
- **patterns**: or-patterns, let-else, `is` and `..` in record patterns (#3857)
- **effects**: answer clauses `op() = v` and chained `with` (#3853)
- **syntax**: tuple indexes, exclusive ranges, Vec index writes, literal operands, import-free literals (#3856)
- **syntax**: typeless record update and variants qualified by type (#3855)
- **syntax**: local functions (#3858)
- **parser**: `##` doc comments (#3854)

### Fixed

- **compiler**: reuse the units that gave warnings (#3871)
- **parser**: reject a discarded statement that starts with - (#3850)
- **typer**: resolve a qualified call of a marked constructor (#3852)
- **typer**: reject a positional record literal that reads as a pun (#3847)
- **native**: keep the exit status of a failing exit taken while other threads run LLVM (#3849)
- **typer**: reject a refutable pattern in let (#3848)
- **stdlib**: give Decimal a Show impl (#3846)

### Changed

- **perceus**: cancel the dup/drop pair around a projection (#3851)

## v0.216.1 (2027-01-01)

### Fixed

- **compiler**: keep the outer scrutinee across a match nested in a reuse arm (#3844)

## v0.216.0 (2027-01-01)

### Added

- **cli**: make the debug profile the default of build and run (#3830)

### Changed

- go parity train 11 (#3842)
- go parity train 10 (#3841)
- go parity train 9 (#3839)
- go parity train 8 (#3838)
- go parity train 7 (#3837)
- go parity train 6 (#3835)
- go parity train 5 (#3834)
- go parity train 4 (#3833)
- go parity train 3 (#3832)

## v0.215.0 (2026-12-31)

### Changed

- compile speed train 9 (#3829)
- compile speed train 8 (#3828)
- compile speed train 7 (#3827)
- compile speed train 6 (#3826)
- compile speed train 5 (#3825)
- compile speed train 4 (#3824)
- compile speed train 3 (#3823)
- compile speed train 2 (#3822)
- compile speed train 1 (#3819)
- **cli**: link and strip without the xcrun shims, and skip nm when nothing names kai_worker (#3809)
- **cli**: read prepared digests in order and headers by their directives (#3804)

## v0.214.0 (2026-12-30)

### Added

- **compiler**: compile only what an edit reaches, with units kept on disk (#3796)

### Fixed

- **build**: build the native modular self-host natively, without the bridge macro

### Changed

- **native**: drop the llvm_emit_object primitive (#3803)

## v0.213.0 (2026-12-30)

### Added

- **compiler**: buy specialised copies from a budget, without the whole program

### Fixed

- **unwind**: read what a callee leaves from the call facts
- **tail**: ask the program which calls are recursive
- **compiler**: one name for a copy in every build, defined where it is used
- **perceus**: release a boxed scalar whose word is written into a vec
- **emit**: release the arguments a function passed by name does not take

### Changed

- **compiler**: reuse the interfaces the resolver read
- **compiler**: build the interfaces of the program once a pass
- **compiler**: collect the scoping tables from interfaces
- **compiler**: type and check one unit at a time
- **compiler**: resolve names one unit at a time
- **compiler**: lower protocols one unit at a time
- **compiler**: resolve kinds and aliases one unit at a time
- **compiler**: run each back-half pass over every unit before the next
- **emit**: look the fiber up once per frame
- **compiler**: take each unit alone from unboxing to KIR
- **unwind**: judge a call by the row of its callee alone
- **kir**: inline only small leaves across units
- **emit**: tell a core function by its home alone
- **emit**: write lifted bodies and thunks in the unit that uses them
- **compiler**: find a record by id in the lowering
- **cli**: poll the compile slots from one waiting process only

## v0.212.0 (2026-12-28)

### BREAKING CHANGE

- an exported function, an impl or a protocol operation
that uses a protocol on a type parameter without stating it no longer
compiles. `pub fn dbl[t](x: t) : String = show(x)` is written
`pub fn dbl[t: Show](x: t) : String = show(x)`. Run `kai migrate --write`
to add the missing bounds.

### Added

- **typer**: hand the shared copy of a generic function its dictionaries
- **cli**: use a runtime object and core entries shipped with the installation
- **typer**: state protocols in exported signatures

### Fixed

- **emit**: keep dispatcher parameters owned and cut impls no compare reaches
- **typer**: name the module of each stated bound in the bound to add
- **compiler**: match by place only where the type declares every constructor
- **compiler**: leave a perform on an uncontested effect to the resolver
- **runtime**: read the kind of a slot past the sixteenth without an undefined shift

### Changed

- **compiler**: number constructors and heads where the program is linked
- **perceus**: settle an exported function's conventions from its signature

## v0.211.2 (2026-12-27)

### Changed

- **test**: resolve the covered paths of a coverage build once per compile
- **emit**: index the functions the tail call report looks up

## v0.211.1 (2026-12-27)

### Fixed

- **typer**: let a constructor imported by name outrank a picked type's
- **native**: link held objects by file name, never by descriptor

### Changed

- **cache**: drop the cache of typed modules and limit the shared cache to 20 GB

## v0.211.0 (2026-12-27)

### Added

- **cli**: build kai check and kai bench as kai test does

### Changed

- **typer**: scan handlers once, index groups as they are met, read contested type names on demand
- **test**: build only what a run asks for, and check a package's files in linear time

## v0.210.8 (2026-12-27)

### Fixed

- **perceus**: close every unwind push when a `!` returns early
- **stage1**: reject int_to_le4 and int_to_le8 instead of emitting a call
- **stage0**: keep the arena allocator the region gate links against
- **stage1**: skip string literals when scanning an interpolation
- **stage0**: reject malformed unicode escapes in char literals
- **stage1**: decode unicode escapes, bind underscore names, fix zero-argument tail calls
- **stage0**: decode unicode escapes and reject constructors used as values
- **stage1**: reject interpolations with trailing tokens
- **stage0**: correct runtime leaks, char encoding and parse range checks
- **stage1**: repair kaic1 miscompiles, rejections and invalid C
- **stage0**: repair kaic0 miscompiles, crashes and invalid C

### Changed

- **stage0**: drop the bench and property-check harness from the frozen header
- **stage0**: drop the boxed-args variant reuse bridge
- **stage0**: drop runtime functions no emitter reaches

## v0.210.7 (2026-12-26)

### Fixed

- **perceus**: treat reads in a guard as lent, like those in an arm body
- **native**: fail the build when the core object cannot be emitted
- **compiler**: keep one copy of each stacked attribute and accept the core Json signatures
- **typer**: judge rows, literals, scopes and captures by their own declaration
- **driver**: report every declaration form and never cache a rejected run
- **fmt**: keep a case-block body under contract clauses
- **emit**: lower patterns, regions, FFI structs and specialisations correctly
- **perceus**: see borrowed arguments through unit coercions
- **refine**: check refined values in impls, constants, laws and powers
- **runtime**: read and write file chunks on hosts without a file pool

### Changed

- **native**: trim the runtime bitcode once, when it is built

## v0.210.6 (2026-12-26)

### Fixed

- **native**: build the wasm exception shim with LLVM 23

### Changed

- **monomorph**: walk instance discovery through the shared child enumeration
- remove unused runtime, tool and fixture code
- remove unreachable compiler code and empty wrappers

## v0.210.5 (2026-12-26)

### Fixed

- **pkg**: compare the manifest entries without a tail call the compiler warns about
- **lsp**: decode every JSON escape, echo string ids and say when the compiler fails
- **mutate**: find the sites inside surface forms, and document whole signatures
- **migrate**: rewrite the file as its author wrote it, and count every flip
- **fmt**: keep the bytes of a regex, the grouping of a unit and the place of a comment
- **cli**: never serve a stale build, drop an argument or call a failed write a success
- **runtime**: report a write that fails when the file is closed
- **pkg**: resolve each run on its own, see every ref change and keep the lock on failure
- **install**: replace only what a release ships, and undo a swap that fails
- **tools**: run prebuilt-kaic2.sh from a worktree of a bare repository
- **runtime**: wrong results at the edges of fibers, I/O, sockets and limits
- **runtime**: awaiting a fiber that ended without a value raises Cancel
- **stdlib**: wrong results in decimal, HTTP, TOML, JSON, text, time and path
- **runtime**: build the parallel map without fibers and keep thread-locals out of its frame
- **typer**: name the result when a return-dispatched call has no impl, and the type in a row-kind slot
- **demos**: name the input vectores cannot read without the platform's errno
- **demos**: report unreadable input, score an ace as 1 or 11 and play toquefama
- **demos**: break a poker flush tie by all five cards
- **runtime**: refuse a name with a NUL or past its buffer instead of cutting it

### Changed

- **typer**: type function bodies on every thread

## v0.210.4 (2026-12-25)

### Fixed

- **runtime**: read range-built lists in PBKDF2, scrypt and socket sends; keys derived from one before this fix are those of an empty input

### Changed

- **typer**: type a module again group by group after an edit

## v0.210.3 (2026-12-25)

### Fixed

- **native**: keep a --debug breakpoint inside a self-recursive loop

### Changed

- **native**: select instructions at the fast level in --debug builds
- **runtime**: keep only the common reference counts inline

## v0.210.2 (2026-12-24)

### Fixed

- **lower**: keep the source line of assert, todo! and hole panics
- **native**: keep the C entry of an exported fn in a whole-program object
- **native**: give every call in a function with debug info a location
- **cli**: ask kaic2 for its native backend, not for the shared core object
- **cli**: keep a build whose output's name appears in a source path

### Changed

- **native**: build the per-program tables once and declare only what a partition names

## v0.210.1 (2026-12-21)

### Fixed

- **runtime**: intern every nullary constructor by its tag

## v0.210.0 (2026-12-20)

### Added

- **stdlib**: add dir.remove_all for recursive removal
- **stdlib**: add \b and \B to regexp and reject unknown escapes

### Fixed

- **typer**: give arithmetic results the base type of their operands

### Changed

- **runtime**: share the Result constructors in recursive removal

## v0.209.0 (2026-12-20)

### Added

- **stdlib**: add PBKDF2-HMAC-SHA-256 and scrypt password derivation
- **test**: report the coverable lines of a package under --coverage
- **stdlib**: create files with a given mode and read or change permissions

### Fixed

- **cache**: trim the core store by blob inside a compiler's directory

## v0.208.0 (2026-12-19)

### Added

- **ffi**: check an extern struct against the C type it names at build time

### Fixed

- **runtime**: free finished fibers while their nursery is open (#3640)
- **ffi**: give kai_ffi.h a nested extern struct's real type, declared first

### Changed

- **runtime**: start child processes with posix_spawn instead of fork

## v0.207.0 (2026-12-13)

### Added

- **ffi**: free opaque handles with their C destructor and pass exports as callbacks

### Fixed

- **runtime**: release a finished fiber's closure before waking its awaiters

## v0.206.0 (2026-12-03)

### Added

- **lint**: flag tuples spelled as Pair records and stacked positional access

### Fixed

- **runtime**: keep the program's descriptors out of child processes

## v0.205.1 (2026-12-02)

### Fixed

- **cli**: rebuild native objects when an included file changes
- **ffi**: abort when C writes past an out slot or CPtr argument (#3621)

## v0.205.0 (2026-11-30)

### Added

- **stdlib**: add Array[Byte] send and receive ops to NetUnix (#3617)
- **stdlib**: sha256 and sha512 over String and Array[Byte] (#3616)

## v0.204.0 (2026-11-30)

### BREAKING CHANGE

- a name reached only because another module shared a
plain import's last segment is no longer in scope bare, and a pick binds
to the module its path names, which may differ from the one that
answered before.

### Fixed

- **typer**: bind a selective import to the module its path names (#3612)

## v0.203.0 (2026-11-30)

### BREAKING CHANGE

- `import m.{x}` where `m` does not export `x` is a compile
error, including a pick of a global builtin such as
`math.real.{real_sqrt}`. Drop the name from the list.
- where `import m.{x}` and `import n` both export `x`, a
bare `x` is now `m`'s; it silently was `n`'s.

### Fixed

- **typer**: reject unexported picks and let an imported module take `bit` (#3608)
- **typer**: resolve bare value names by the scope ladder alone (#3607)

## v0.202.0 (2026-11-29)

### BREAKING CHANGE

- a NULL `char *` returned by C as `String`, or passed by C to an exported `String` parameter, now traps instead of reading as "". To migrate an import, declare the return type `Option[String]` and handle `None` (`unwrap_or(f(), "")` keeps the old reading). An exported function takes no `Option`, so its C caller must pass "" instead of NULL.

### Added

- **ffi**: pass values through memory across extern "C" (#3602)
- **runtime**: scale program time with KAI_TIME_SCALE (#3599)

### Fixed

- **fmt**: format a broken ?? default in one pass (#3604)
- **fmt**: keep a comment above the sequence item it documents (#3605)
- **mono**: specialise functions that forward an effect instance
- **typer**: name rigid type variables in diagnostics

## v0.201.5 (2026-11-27)

### Fixed

- **runtime**: make links and monitors safe across scheduler threads
- **typer**: compare type variables by identity inside effect labels

## v0.201.4 (2026-11-26)

### Fixed

- **runtime**: classify the globals the shutdown path adds
- **runtime**: hand slabs over in an activation that never switches
- **runtime**: release per-thread and reactor allocations at shutdown

## v0.201.3 (2026-11-26)

### Fixed

- **emit**: report a tail call once when the build stores the core object
- **runtime**: end the frame chain at the top of every context stack

## v0.201.2 (2026-11-25)

### Fixed

- **parser**: accept the attributes of a declaration in any order

### Changed

- **compiler**: analyse only the registers a nullary constructor reaches

## v0.201.1 (2026-11-25)

### Changed

- **native**: nullary constructors are constant immortal cells with a static tag

## v0.201.0 (2026-11-25)

### BREAKING CHANGE

- error strings of NetTcp, NetUdp, NetUnix, NetDns, Process and
Env ops are now `<subject>: <strerror> (os error N)` instead of the bare
strerror text. `Process.start(cmd, args)` now returns `Result[Child, String]`
instead of `Child`; migrate `Process.start(...)` to a `match` on `Ok`/`Err` or
propagate with postfix `!`.

### Added

- **wasi**: build fiber programs through the native backend's stack-switching runtime

### Fixed

- **runtime**: file.read_range clamps to the file size and reads in bounded chunks
- **runtime**: net, process and env errors carry subject and os error code

## v0.200.2 (2026-11-25)

### Fixed

- **kir**: fold unboxed and raw Int compares of known ints in the linearity model

### Changed

- **kir**: join a Bool or Char match at a raw slot and read a raw join without unbox/drop
- **kir**: compare primitive literal patterns raw instead of through kai_eq_raw

## v0.200.1 (2026-11-25)

### Fixed

- **stdlib**: derive char boundaries from the lossy decoder's widths

## v0.200.0 (2026-11-24)

### Added

- **stdlib**: add Array[Byte] socket ops to NetTcp and route net.http through them
- **stdlib**: add fs.file.read_range to read a byte range without reading the bytes before it

## v0.199.4 (2026-11-24)

### Fixed

- **stdlib**: mask base64 and hex encoder inputs to a byte instead of indexing out of range
- **runtime**: report errno on chunk io failures, leave segments inline, check userdata allocs

### Changed

- **stdlib**: shrink the unicode case-mapping helpers in core.string
- **stdlib**: drop per-step copies and per-byte strings from text and encoding paths
- **stdlib**: move http bodies as Strings, not per-byte lists, through request and response
- **stdlib**: index crypto hash schedules and constants in Vec instead of rebuilding lists

## v0.199.3 (2026-11-24)

### Fixed

- **runtime**: decode invalid UTF-8 lossily so trim and is_blank ignore stray bytes

## v0.199.2 (2026-11-23)

### Fixed

- **runtime**: issue the ASan switch calls from the caller's frame
- **runtime**: release the root fiber's exit record at shutdown
- **runtime**: guard the worker cell-pool trim on the pool being active
- **runtime**: release a worker's cell pool and the root fiber's buffers at shutdown
- **runtime**: keep the KaiWorker layout identical with and without ASan
- **runtime**: annotate the M:N scheduler's stack switches for AddressSanitizer

## v0.199.1 (2026-11-23)

### Changed

- **stdlib**: keep the UTF-8 check primitive package-private
- **stdlib**: string prefix, byte and UTF-8 paths work on the buffer in place
- **stdlib**: last_index_of scans backwards in one runtime call

## v0.199.0 (2026-11-23)

### BREAKING CHANGE

- trim, trim_left, trim_right and is_blank previously
accepted only space, tab, \n and \r; they now also strip \v, \f and the
non-ASCII White_Space codepoints.

### Added

- **stdlib**: trim and is_blank use the Unicode White_Space set
- **stdlib**: add json_encode_pretty and short \b \f escapes in encoding.json

### Fixed

- **stdlib**: keep ASCII trim on byte loops and update tests to Unicode whitespace
- **stdlib**: every fs error carries the path, the OS reason and the errno
- **lint**: skip non_tail_list_recursion on a backtracking search

### Changed

- **stdlib**: restore the ASCII trim loop shape
- **runtime**: keep short string bytes inside the string cell

## v0.198.0 (2026-11-23)

### Added

- **stdlib**: file.canonicalize and lexical path.normalize

### Fixed

- **kir**: walk statement lists without non-tail recursion in the scalar-replacement passes
- **runtime**: keep record literals out of the caller's frame
- **runtime**: copy a record in place in deep copy
- **runtime**: keep records trimmable and test raw record fields by word
- **perceus**: pay destructured let binders and own scalar args in boxed slots
- **kir**: release a computed const's read like any owned call result
- **runtime**: retire a pinned constant's cells from the RC ledger as freed
- **lower**: test the inner pattern of an as-pattern over a record, tuple or literal
- **runtime**: keep the ASan switch bookkeeping thread-local and classify it
- **runtime**: emit noinline decls as plain static
- **runtime**: tell ASan about the native-stack call switch
- **runtime**: tell ASan about the switch onto the sized main stack
- **native**: build scalar-payload variants through a native-only constructor
- **runtime**: define kaix_variant_interned where the generated decls see it
- **build**: inject the field-by-name boot compat for a 0.197 boot
- **build**: read the boot-compat flags in the recipe shell, not at make parse time
- **lower**: resolve a record slot through a dimensioned record type
- **lower**: keep the resolved record type through closure specialization and extern structs

### Changed

- **kir**: scalar-replace non-escaping records and fold local Int boxes
- **runtime**: store record fields as raw Int/Real slots in a single inline cell
- **stdlib**: host path.normalize in fs.path, compiled only when imported
- **lower**: lower math.bits to raw Int instructions on both backends
- **compiler**: give each computed const its own once-cell instead of a hashed table
- **compiler**: evaluate a computed const once, lazily, and count const reads in the lint
- **native**: keep ?? joins raw and build scalar-payload variants without interning
- **lower**: read record and tuple fields by constant slot, never by name

## v0.197.0 (2026-11-22)

### Added

- **stdlib**: walk_with reports each unreadable directory
- **stdlib**: walk_with returns directory entries
- **stdlib**: link-aware fs metadata, typed directory entries and a pruning walk
- **migrate**: accept several paths in kai migrate
- **fmt**: accept several paths in kai fmt and kai fmt --check

### Fixed

- **stdlib**: join entry paths in fs.dir without importing path
- **typer**: accept a signed qualified op and name the declaring file in op-collision diagnostics

### Changed

- **stdlib**: lines without a list rebuild; byte loops for is_blank, trim and path

## v0.196.3 (2026-11-18)

### Fixed

- **native**: derive the target-init result at compile time
- **native**: register the LLVM targets and options once across emit workers
- **runtime**: route every errno access through kai_errno
- **runtime**: read errno through a call after a socket park
- **cache**: cut the program against the core object a cold build stores
- **cache**: make kai build output independent of cache state and package path
- **effects**: drop a handle's pending resume frames when a fn exit leaves its body
- **kir**: keep the argument type on a closure param bound once

## v0.196.2 (2026-11-17)

### Fixed

- **cache**: never derive a cache directory from the source location
- **cache**: verify a cache entry's key and content before trusting it
- **effects**: inherit defaults in every handle shape and reject uncovered bridged ops
- **typer**: keep the outer return frame for a return clause
- **typer**: check a ! in an op clause against the clause's result

## v0.196.1 (2026-11-17)

### Fixed

- **emit**: emit a run-time abort for FFI shims instead of failing the C printer
- **derive**: reject Json types sharing a lowercased decoder name; key raw arm binders by id
- **compiler**: key lifted lambdas by node id and keep mono names injective
- **compiler**: carry released params as a set, scope resume by lets, key brands by file, keep symbols injective
- **compiler**: build the loaded-file set with a tail-recursive fold
- **compiler**: tail-safe list walks in the new enumerations and drop the stale walker baseline entry
- **compiler**: lower a marker with no operand to unit and name every unsupported kind
- **compiler**: one exhaustive tree enumeration for every analysis, and a failing lowering channel

### Changed

- **compiler**: thread the binder counter through accumulators in unique_binders
- **compiler**: number cloned binders by a per-body ordinal, not their position
- **compiler**: key a closure specialisation by the lambda's node id
- **perceus**: identify reads by execution order, not source position
- **compiler**: carry a region block in the tree as ERegionBlk
- **effects**: name handler clauses by handler identity, not position
- delete the dead AST-to-C chain and dead planners, and clear stale comments
- **compiler**: hash the native register tables and share one register collection between backends
- **compiler**: index the loaded set, the ffi set and the builtin ids; drop the identity index pass
- **compiler**: index the poly fns, the package map, the prelude and the discarded evidence walk

## v0.196.0 (2026-11-16)

### BREAKING CHANGE

- an effect performed in a dispatching-pipe stage now
appears in the enclosing row and must be handled or declared.

### Fixed

- **refinements**: never trap the compiler when folding a predicate
- **lex**: keep the n-literal source lexeme in the AST and format the new fixtures
- **lex**: range-check every Int literal position and mint Decimal exponents and radixes
- **unbox**: give wide constructors one raw-slot layout on both sides
- **monomorph**: reject polymorphic recursion at a growing type
- **protocols**: give the dispatcher body its own node instead of a todo! marker
- **effects**: pop open handler frames before the exit drops the frame's locals
- **effects**: pop the handler frame on every exit from a handle body
- **typer**: join a dispatching pipe stage's effect row into the enclosing row

### Changed

- **unbox**: make the single-slot kind private; format the fixture

## v0.195.0 (2026-11-14)

### BREAKING CHANGE

- a handle that omits an op its effect's default gives a clause
for now inherits it instead of being rejected.

### Added

- **effects**: run kaikai-bodied default clauses through synthesised wrappers

### Fixed

- **kai**: hold every cached native object through the link
- **typer**: print an in-scope type parameter by its name in the handle-escape diagnostic
- **typer**: name the escaping type in the handle-escape diagnostic
- **parser**: accept a lambda body on the line after =>

## v0.194.0 (2026-11-12)

### BREAKING CHANGE

- reading or building a `priv` field of another module
in a lambda, a `const` or a `test` body, and spawning a thunk that
captures per-fiber state or runs an unresolvable effect in a `test`
body, are now the compile errors they already were in a fn body.

### Fixed

- **typer**: make the private-field and spawn-boundary checks see every body
- **cli**: reject an invalid package name in kai.toml

## v0.193.0 (2026-11-11)

### BREAKING CHANGE

- a partial handler inside a lambda, or in a `test`,
`bench`, `check` or `const` body, is now the compile error it already
was in a fn body. Add a clause for each missing op.

### Fixed

- **typer**: hold a handler in a lambda or a test body to the missing-clause rule (#3439)

## v0.192.7 (2026-11-10)

### Fixed

- **runtime**: park timer sleepers on a heap, not a sorted list (#3437)
- **runtime**: give a released fiber or segment stack's pages back on macOS (#3436)
- **pkg**: fail kai fetch when a dependency cannot be fetched (#3435)

## v0.192.6 (2026-11-10)

### Changed

- **native**: prefetch a child as it is read out of its cell (#3430)
- **runtime**: free a fully bound arm-taken shell without the outer call (#3429)
- **kir**: cancel a dup against its drop across other refcount ops (#3428)
- **kir**: join a scalar match at a raw slot (#3427)
- **perceus**: move a let read in several statements into its last reader (#3425)
- **native**: skip the words and header a reused cell already holds (#3424)
- **kir**: inline a donation-capable callee into a caller holding an arm token (#3423)
- **runtime**: take a variant block through one thread-local record (#3422)
- **perceus**: take an arm's scrutinee apart when its body matches on another value (#3421)
- **kir**: move a flat rebuild's matching cell into its unique scrutinee (#3420)
- **native**: build a rebuild's fresh cell inline when its token cannot host it (#3419)
- **native**: skip the slots a unique TRMC descent already holds (#3418)
- **kir**: settle a match's exit-drop register with an immediate (#3417)
- **native**: rebuild a proven-unique scrutinee in place without rechecking it (#3416)
- **runtime**: test a boxed Bool's truthiness by identity (#3415)
- **native**: test a reuse token captured at the rebuild's arity by presence alone (#3414)
- **native**: write reused cells in place and read a boxed Bool by identity (#3413)
- **kir**: write an enum slot as its tag and skip its RC in reuse rebuilds (#3412)

## v0.192.5 (2026-11-04)

### Fixed

- **typer**: read a type parameter forwarded to another type's row slot as a row

## v0.192.4 (2026-11-03)

### Fixed

- **resolver**: expand the nursery handle sugar in a function body completed on demand (#3409)

## v0.192.3 (2026-11-02)

### Fixed

- **runtime**: a captured var aborts when a spawned fiber touches it (#3408)
- **perceus**: keep the State handler for a var no closure captures
- **perceus**: give the var cell builtins no row, native thunks, and move gates off State vars

### Changed

- **perceus**: lower a captured var to a Ref cell so its writes take in place

## v0.192.2 (2026-11-02)

### Fixed

- **lint**: treat the right operand of or/and as tail position

### Changed

- **perceus**: take a Ref read only while no user Mutable handler is in effect
- **perceus**: a Ref read by its own write hands its value over
- **typer**: clear the last compiler-lint findings and split the files over the size cap
- **perceus**: clear compiler-lint findings in the RC and perceus pass files (#3400)
- **typer**: clear compiler-lint findings in the typer-area files (#3402)
- **compiler**: walk expression positions with tail loops instead of closures
- **compiler**: keep the or/and self-call shapes and drop the dead helpers
- **compiler**: clear the compiler-lint findings in the backend and frontend passes

## v0.192.1 (2026-11-02)

### Fixed

- **typer**: drop the import the resume scanner no longer uses

### Changed

- **typer**: drop name-based loop detection from the resume scanner

## v0.192.0 (2026-11-01)

### BREAKING CHANGE

- a spawned body whose row names an `Actor` instance it does
not handle is rejected. Delete the vestigial instance from the row (`send`
goes through the child's own mailbox), or give the child its own
`with_mailbox`.

### Fixed

- **typer**: match a spawned actor's Pid to its label by variable identity
- **typer**: cover only the label an unresolved Pid argument names
- **typer**: reject an Actor instance that crosses a spawn
- **typer**: compare spawned mailbox instances structurally, classify ops by label
- **typer**: defer the Actor instance choice and reject an unhandled mailbox at the spawn

## v0.191.0 (2026-11-01)

### Added

- **typer**: warn when a statement discards a #[must_use] value

### Fixed

- **typer**: fix diag tests and must_use doc block
- **typer**: keep every instance of a parametric effect in a function-type row

## v0.190.0 (2026-11-01)

### Added

- **kai**: cache loose files by default, in the shared cache
- **typer**: a handler closes the signature row variables of an inferred-row fn
- **wasi**: fibers, actors, Cancel and kept continuations through stack switching

### Fixed

- **kai**: build the compiler's modular C against the libLLVM stubs
- **diagnostics**: find the lambda hint body over the lexer's tokens
- **diagnostics**: cut the lambda hint body by a balanced, string-aware scan
- **diagnostics**: rebuild the lambda-ends-at-pipe hint from the AST
- **kai**: resolve test-discovery imports from the entry's directory and name impl-only files honestly
- **typer**: join a lambda's param tails once a record-field read settles
- **fmt**: move the goldens and gate scripts the reflow broke
- **audit**: read the formatted spelling in the diag-channel audit, re-pin the lint ratchet
- **symid**: read the formatted spelling in the census scanner
- **typer**: open a handled tail only when the enclosing lambda minted it
- **typer**: a handler inside a lambda discharges its labels from the row tails its body calls through
- **typer**: walk every Ty constructor when collecting a lambda's parameter-owned tails
- **typer**: a lambda's row follows the row tails its own parameters call through
- **fmt**: keep parentheses around `and` under `or`
- **cspec**: follow the id-keyed spec names in the goldens, the m4c gate and the ledger
- **kai**: replay the emit's stderr before linking on the pruned native path
- **kai**: hold native cache objects inside the cache, keep them marked used, test the modular link
- **kai**: hold cached native core objects for the link instead of checking them

### Changed

- **compiler**: index the trap-free fixed point by identity
- **compiler**: read a module's unused-import scan from the cache and lex only on a miss
- **diagnostics**: read the hint's source line with and_then
- **compiler**: drop the issue numbers from the record table comment
- **typer**: narrow the lambda-tail helpers to pub(pkg)
- **kai**: cap pinned descriptors at half the descriptor limit
- **kai**: pin cached native objects by descriptor instead of hard-linking each one
- **typer**: end a recursive group's rounds by monotonicity, not by fuel
- **typer**: settle a recursive group's rows by re-typing it, not by label sets
- **cspec**: key a spec by ids, not by spelled names
- **cspec**: terminate by construction, delete the fuel

## v0.189.0 (2026-10-31)

### Added

- **ffi**: run #[native_stack] extern calls on the thread's own OS stack

### Fixed

- **runtime**: print a trap's own message before the native-stack panic
- **runtime**: panic when a native-stack callback suspends or escapes, drop the parameter cap

## v0.188.0 (2026-10-31)

### BREAKING CHANGE

- `impl P for U` where U is a union of types is rejected; implement P for each component.

### Added

- **typer**: infer the effect row of a private fn that omits it
- **typer**: dispatch a union-typed receiver to the component it carries
- **parser**: record the name position on fn, type, effect, protocol, field and variant declarations
- **tco**: guarantee closure tail calls in donor, region, borrow and check functions
- **tco**: lift the arity limit of a tail call through a closure
- **tco**: guaranteed tail calls through closures

### Fixed

- **typer**: look up fns typed ahead by identity, not by list scan
- **typer**: keep rejected fixtures rejected under private-fn row inference
- **typer**: match the widened DFn arity in the row inference
- **typer**: settle a recursive group's row through the handlers around its calls
- **typer**: a type listing itself as a component is not a union of types; keep disp_op out of the name census
- **typer**: a one-variant sum named like its variant is not a union; use Option combinators
- **typer**: print union names through the registered display helpers
- **typer**: adapt the union dispatch to the new DFn arity, wire the new fixture goldens
- **typer**: one error for an operation with several Self on a union
- **typer**: report union impls from the typer, skip narrowing copies at the source
- **emit**: keep gcc from inlining a fn that holds a guaranteed tail call
- **emit**: brace the C tail call so gcc 15 accepts it
- **typer**: compare repeated fields and variants by name key, tail-recurse, split goldens
- **typer**: reject a repeated record field or sum variant within a type
- **tco**: report the calls a donor function leaves as calls
- **tco**: satisfy the compiler lint ratchet in the bounce plan
- **typer**: if/else and match type their result as the least upper bound of the branches
- **typer**: join of two fn types is covariant in the return and absorbs Nothing in the params
- **typer**: give every unify site an expected/actual order so Nothing flows one way
- **runtime**: a fiber body owns plain children only; actors spawned outside a nursery stay with the root scope
- **runtime**: a cancelled fiber ends its children before its handlers' cleanup runs
- **runtime**: every fiber body is a scope that joins its children
- **runtime**: install fiber stack guards with MADV_GUARD_INSTALL; bound PROT_NONE guards by vm.max_map_count
- **runtime**: pool fiber stacks in shared chunks so live fibers are not capped by vm.max_map_count
- **typer**: abort ops in stream fixtures no longer resume; drop fixed lint baselines
- **typer**: a pid is contravariant in its message type, so Pid[Nothing] takes any pid
- **typer**: make Nothing bottom directional: below the top of a type it equals only itself
- **runtime**: the root scope drops terminated children as it grows
- **build**: the native shim and the selfhost link of the compiler opt into the libLLVM bridge
- **runtime**: an actor spawned outside any scope joins the root scope; the root join drains late registrations
- **runtime**: mark root actors on the fiber; deterministic fixtures; yielding-actor fixture
- **runtime**: main's return cancels and joins the actors still alive
- **runtime**: keep the 64 KiB fiber stack on wasm
- **runtime**: the root scope joins Spawn.spawn children only and contains their faults; classify the pool globals
- **runtime**: a root child that fails fails the program; share the nursery join with scope_exit
- **runtime**: root nursery joins its children at every thread count; start the worker pool on first demand
- **runtime**: keep test-evf-passthrough phony; reflow stack-size comment; pin 20K live fibers
- **runtime**: reserve 8 MiB per fiber and segment stack; makecontext zeroes only a 32 KiB window
- **monomorph**: binding extraction is exhaustive over Ty and rejects shape mismatches; no cascaded exhaustiveness error after an unresolved arm pattern; resolver no longer imports migrate

### Changed

- **typer**: discharge a recursive group's labels by the typer's own handler rule
- **typer**: type private row-less fns once, callee-first, with a generalised row
- **tco**: use option combinators in the exit scan and the check site
- **typer**: use option combinators where the unify rewrite touched them; drop fixed lint pins
- **typer**: give Nothing its own Ty constructor so TyAny only means unknown
- **build**: the libLLVM bridge is an explicit opt-in set only by builds of the compiler
- **build**: move the compiler's libLLVM C-API glue out of the user runtime into stage2/llvm

## v0.187.0 (2026-10-29)

### BREAKING CHANGE

- lowercase `const` names and uppercase type parameters are parse errors; `kai migrate` respells both (`const max_n` -> `MAX_N`, `[T]` -> `[t]`).
- Random.int_range(lo, hi) includes hi; callers that relied on the half-open bound must pass hi - 1.

### Added

- **migrate**: respell type parameters, parse legacy modules for the whole run, audit binder sites
- **parse**: one binder-case table for the naming conventions
- **typer**: an impl for a refinement alias keys on the alias itself
- **mutate**: add the return operator
- **stdlib**: Random.int_range is inclusive; read_lines leaves its row open

### Fixed

- **migrate**: respell selectors of dotted module paths; correct kaikai sources embedded in scripts and Makefiles; respell constants imported by selector in three examples
- **migrate**: lint-ratchet unwrap_or on the const home reads; native-modular body edit spells its type parameter lowercase and fails loudly
- **migrate**: a recorded position names the exact identifier, with no segment search or fixed-size slice; claim the imported tparam fixture in the matrix
- **migrate**: locate every site by the recorded position and abort on one it cannot; keep DConst's position and add the name's; respell import selectors, units and impl headers
- **parse**: region and check-with binders go through the case table
- **typer**: decide a spawn crossing from the row instantiation the typer records at every read of a function
- **typer**: a unitless scalar unifies with a dimension over an open base
- **typer**: keep unit-name type arguments out of the written-name readers
- **typer**: Shape-generic ops, dimensioned refinements, Measure-parameterised records
- **typer**: Any equals Any in label-argument shape comparison
- **typer**: fn named as a value opens its row; Pid[Nothing] in rows; union-component diagnostics; full pattern-hole remainder
- **mutate**: satisfy the symid and lint gates for the return operator
- **migrate**: flip Result only for a tongariki source, leave Ok-first hanga-roa alone
- **build**: KAIC_BOOT=seed fetches the bootstrap-seed tags before picking one
- **tooling**: init writes main.kai, user-facing help and --version, kai doc core effects, LSP prefix filter, clearer parse diagnostics
- **ci**: check out the cost-ab base before the PR tree so the root checkout does not wipe it
- **typer**: a payload variant is its own union component, not the type spelled like it

### Changed

- **migrate**: an import selector is bound to the module its path resolved to, by SymId, not by the module's spelling
- **migrate**: respell consts and type parameters at the positions the resolver recorded
- **parse**: re-reads of an already checked file skip the binder pass
- **parse**: the shipped core skips the binder pass; a gate holds the stdlib to the table
- **parse**: scan binder positions without building facts unless one is wrong
- **ast**: a type parameter keeps the position of its name
- **parse**: one post-parse pass applies the naming table; migrate respells type parameters by binding
- respell constants UPPER_SNAKE and type parameters lowercase

## v0.186.0 (2026-10-29)

### Added

- **stdlib**: Show for Triple and Quad

### Fixed

- **typer**: check spawn arguments over the whole program

## v0.185.0 (2026-10-29)

### BREAKING CHANGE

- the eight bare file operations no longer exist; use
the `fs.file` operations (`kai migrate` rewrites them).
- string.slice takes byte offsets; callers that counted
codepoints move to string.char_slice.
- string.slice takes byte offsets; callers that counted
codepoints move to string.char_slice.
- json.get and json.at return Option[JsonValue]
instead of JsonValue. Chain them with `||` into the as_* extractors.
- fs.file read/write/append returned String/Unit and panicked on I/O failure; they now return Result[String, String] / Result[Unit, String] like read_bytes, delete and rename. Callers unwrap with ! or match.

### Added

- **stdlib**: one public name per file operation, fs.file

### Fixed

- **migrate**: decide each file-operation call by the resolver, not by spelling
- **migrate**: leave a function the file declares or imports under a core file operation name alone
- restore the files a directory checkout reverted
- keep the compiler on the core file operations
- **stdlib**: move codepoint-indexed slice callers in tests to char_slice
- **stdlib**: slice counts bytes; codepoint slicing is char_slice
- **test**: keep fs_file_result to the Err cases that run on wasm
- **stdlib**: json.get and json.at return Option instead of JNull
- **stdlib**: file.read, file.write and file.append return Result

### Changed

- **stdlib**: add internal __file_* file operations and use them in core
- call the file operations through fs.file

## v0.184.0 (2026-10-29)

### BREAKING CHANGE

- userdata calls need `Ffi` in the caller's row (exported
callbacks list `/ Ffi`) and `Userdata` is written `Userdata[T]`.

### Added

- **stdlib**: type FFI userdata and require Ffi

### Fixed

- **test**: restore the numeric div-by-zero native gate row
- **runtime**: trap when a userdata index no longer fits the handle
- **runtime**: classify the userdata table globals for the global audit
- **runtime**: pin the fiber during exported callbacks and chain the previous SIGSEGV handler

## v0.183.0 (2026-10-28)

### Added

- **typer**: check the expected type through every nested position

### Fixed

- **perceus**: release an arm binder read in sibling branches that the last read does not reach
- **kai**: rebuild over the whole core when a cached native core object is trimmed before the link
- **modules**: drop the import the unstable walker no longer uses
- **diags**: route every printed warning through the diagnostic channel
- **diags**: route every printed error through the diagnostic channel
- **runtime**: classify the cell-pool idle stamp for the global and TLS-hoist audits
- **pkg**: walk the manifest deps by recursion in the stale-lock check
- **pkg**: keep the stale-lock check out of tail position so kai-pkg builds silently
- **pkg**: a lock entry the manifest disagrees with no longer joins the build
- **diag**: list main's default-handler effects with the predicate that decides them
- **diag**: name the var assignment, derive the main default-handler list, list protocols in documentSymbol
- **emit**: name user symbols kaiu_ in KIR so both backends print the same one
- **tools**: tell the modular C stream by its file markers in prebuilt-kaic2

### Changed

- **runtime**: trim the cell pool of a lone main thread and foreign callers, release pages
- **runtime**: give an idle worker's cell pool back to libc
- **driver**: carry each stage's outputs as one shared record, not a copy per field
- **driver**: every --dump-* reads a stage of the real pipeline
- **driver**: derive the root name and entry from the request, not the stage contexts
- **driver**: flat stage contexts instead of the .prev chain
- **mono**: check mode runs the same call-site rewrite as build
- **emit**: derive thunk, lambda and clause symbols from the unprefixed user stem

## v0.182.0 (2026-10-28)

### Added

- **emit**: print the C backend from KIR and delete the AST to C lowering (#3276)

### Fixed

- **wasm**: build the wasm runtime with tail calls enabled
- **wasm**: enable tail calls on the WebAssembly targets

## v0.181.0 (2026-10-27)

### Added

- **tco**: guaranteed tail jumps between declared functions on the C backend
- **kir**: walk each dispatch state of a fused group in the linearity check

### Fixed

- **tco**: keep purity and the C output of fns whose tail call stays a call
- **tco**: a call is bracketed only when its unwind site holds a name
- **kir**: the linearity check models field untake as returning an immediate
- **perceus**: a lending builtin's first argument is not a taken use of a reuse donor's child
- **perceus**: move only on proven paths, skip scalar takes, keep the spread type check and cut the passes' scans
- **perceus**: keep field names off the id-bearing read type and list the spread name read
- **perceus**: order field takes by traversal and gate five owned-projection shapes
- **kir**: bind a list arm's nested head binders after every test has passed
- **typer**: keep an extern's marker through the library cut so conflicting declarations are rejected

### Changed

- **kir**: classify unit-dimensioned scalars like their carrier
- **perceus**: decide arm reuse sites once for both backends
- **kir**: build the linearity check's canonical key with an accumulator
- **perceus**: resolve a field take by slot at compile time and inline it
- **perceus**: take nested record patterns and guarded arms, and state only when nothing can exit
- **perceus**: let a dead captured closure release its captured vector before the write
- **perceus**: take handler state into resume and keep field takes behind their dup
- **perceus**: take projected fields of owned records so Vec writes stay in place
- **kir**: collect handled effects through xp_positions
- **kir**: index inline templates, handled effects and declared builtins

## v0.180.0 (2026-10-27)

### BREAKING CHANGE

- callers of spawn, spawn_actor and spawn_actor_policy
whose thunk performs effects now see them in their own row; a main that
spawns a child declaring Cancel must declare Cancel.

### Added

- **tco**: name what the user wrote in tail-call warnings and pin them in fixtures
- **tco**: report tail calls through closures and protocol dispatch, split the shaping report
- **tco**: guarantee tail calls on the native backend and read tail position once

### Fixed

- **resolver**: lower var and check cell escapes in every mode that resolves
- **typer**: scope effect aliases by declaration id
- **typer**: dedupe the type-id dump by declaration ids
- **typer**: keep alias ops reachable and the capture check reporting
- **typer**: check spawn parameters once per import-cycle unit
- **typer**: check a callable's effects at every boundary it crosses
- **runtime**: give main one 32 MiB stack on every host, command and thread count
- **tco**: rewrite every function that tail-calls itself so a let read back by the tail still loops
- **tco**: drop the tail_pos import tailgraph no longer uses
- **tco**: warn about unfused tail cycles after protocol calls resolve to their implementations
- **tco**: report every unguaranteed tail call on a cycle instead of skipping some callees
- **tco**: normalise tail calls only on cycles and tail call only between identical signatures
- **protocols**: blame a check-only run's unrewritten call by symbol
- **protocols**: drop an unused import from the dispatch passes
- **protocols**: name the blamed impl without keeping text beside an id
- **protocols**: blame the nearest call in the user's package, not the root file
- **protocols**: report a dispatch error found in a template at the user call that instantiates it
- **protocols**: reject a protocol operation left on an unsettled receiver after monomorphisation
- **protocols**: report a protocol operation used as a value at a type with no impl
- **ci**: run prune-differential fixtures at their pinned thread count and keep their exit code
- **cli**: keep fenced lines out of kai info --json and list every lint rule
- **typer**: judge mailbox and fiber-result types, not send call shapes
- **typer**: reject fiber-bound values crossing a spawn or actor message through type parameters

### Changed

- **resolver**: decide cells, loops and var by identity after the resolver
- **resolver**: restore a block's opened effects without leaving the module
- **resolver**: restore the opened effects without a list comparison
- **resolver**: run the nursery rewrite only for a program that calls nursery
- **resolver**: skip the opened-effect lookup when nothing is open
- **resolver**: keep the opened effects in the resolution state
- **resolver**: walk the nursery rewrite over non-core declarations only
- **resolver**: open effects in the resolver instead of rewriting names by text
- **nursery**: bind capabilities by resolved id after the resolver
- **compiler**: package identity is an id fixed at load
- **typer**: write the alias walks tail-recursively
- **typer**: structural type dedupe and one FFI type display
- **typer**: one Ty display printer
- **runtime**: resolve fiber-local builtins on a stack segment through its own slots
- **runtime**: keep fiber-local slot lookup O(1) inside a clause in dispatch
- **runtime**: resolve fiber-local builtins through per-fiber slots in O(1)
- **typer**: read the spawn boundary of each function in one walk
- **typer**: skip functions without a spawn in the spawn-parameter scan
- **tests**: one file per baseline entry for the high-churn gates
- **tests**: generate the remaining duplicated native/asan gates from rows
- **tests**: fixture metadata beside the fixture, backend gates generated from declared rows
- **tco**: read tail self-calls behind or/and/pipe without a second call graph
- **native**: drop the unused tail calling convention prims and pin the signature-mismatch warning
- **protocols**: use map where the blame lookup wrapped an option by hand
- **protocols**: ask the package definition the resolver uses when blaming a module

## v0.179.0 (2026-10-26)

### Added

- **native**: prims to give tail-call functions the tail calling convention

### Fixed

- **ci**: warm the native test core too when kaic2 has the native backend
- **ci**: warm the light shard's caches at its opt level before the timed targets
- **ci**: budget a cold build in the kai test targets and name a timeout in the log
- **ci**: let the daily failure alarm file its issue without a checkout
- **cli**: build without a slot when the jobs directory cannot be locked
- **parse**: name a reserved word written where a field, function or operation name is expected

## v0.178.0 (2026-10-25)

### BREAKING CHANGE

- uuid.v4 and v4_bytes perform SecureRandom instead of Random; declare SecureRandom in the caller's row.

### Fixed

- **tco**: settle user types in effect-row label arguments of a fused signature
- **tco**: fuse mutual tail groups whose members have type or effect-row parameters
- **perceus**: leave tail-group fusion to the identity comparison; fixture stays at one million hops
- **perceus**: move a branch-only param passed to a tail call instead of dup and drop
- **perceus**: stop dup-then-drop around calls that keep a Vec unique or fuse a record-returning tail group
- **tco**: compare written user types in the fusion gate by spelling, not by Written equality
- **cspec**: stop a cycle of higher-order specs at its first repetition
- **cspec**: stop a cycle of higher-order specs at its first repetition
- **cspec**: leave a runaway cycle of higher-order specs indirect
- **cspec**: close the spec cycle of mutually recursive higher-order functions
- **tco**: fuse mutual tail groups whose signatures name a user type or a function type
- **wasm**: implement random_get in the browser host
- **stdlib**: uuid.v4 draws from SecureRandom; Random is seeded from the OS; cycle members typed against the whole cycle
- **typer**: a constructor holds a local like a record literal in the escape walk
- **typer**: expand effect aliases in fn-typed rows, mint const Vec literals, keep locals held by a let-bound literal local

## v0.177.1 (2026-10-25)

### Fixed

- **ffi**: keep an exported extern "C" fn from an imported module through the core cut

## v0.177.0 (2026-10-25)

### Added

- **fs**: `file.metadata(path)` returns a `FileMetadata` with `size`, `modified` (a `WallTime`), `is_dir` and `is_file`. `dir.current()` returns the working directory, and `dir.temp_dir()` returns `$TMPDIR`, or `/tmp` when it is unset.
- **date.rfc3339**: a new module. `rfc3339.format(t)` renders a `WallTime` as an RFC 3339 UTC timestamp (`2026-10-24T21:00:00Z`, with fractional seconds only when present). `rfc3339.parse(s)` reads one, converting a `±hh:mm` offset to UTC, and its errors name the byte offset.

### Fixed

- **runtime**: a fiber blocked in `Stdin.read_line()` no longer holds back the output of other fibers when the program runs on more than one worker. The last worker to go idle flushes stdout, and stdout stays block-buffered. This was a regression in 0.171.0 (#3151).
- **typer**: a lambda that performs a concrete effect and calls a rigid-row parameter is accepted again for a `Label + ?e` parameter. The flexible tail takes the extra label; the rigid row variable still gains none. The diagnostic no longer mentions a pure function type when none is involved. This was a regression in 0.167.0 (#3156).
- **kai test**: a test block that lets a cancellation escape now fails that block, and the remaining blocks still run. Before, the run stopped and exited 0. The same holds for a nursery that re-raises a child's cancellation, and `--json` reports every block. `kai mutate --oracle` now counts an unwinding mutant as killed (#3157).
- **compiler**: a library module with a pair of mutually tail-recursive functions compiles the same way with the early core cut as without it, so the pair is fused in both cases.

### Changed

- **stdlib**: `Period` and `Duration` derive `Eq` (and `Duration` derives `Ord`) instead of hand-written impls with the same behaviour. Every public protocol in `protocols` now has API documentation.

## v0.176.0 (2026-10-24)

### BREAKING CHANGE

- **net.http**: `RedirectPolicy.preserve_method_307_308` is removed. It had no effect: a 307 or 308 redirect always keeps the method and body, as RFC 9110 requires. Delete the field from any `RedirectPolicy { … }` literal.

### Added

- **core string search**: `string.contains`, `string.count` (non-overlapping), `string.last_index_of` (byte offset, pairs with `byte_slice`), `string.char_last_index_of` (codepoint index, pairs with `slice`) and `string.split_once`, which returns `Option[(String, String)]`.
- **net.url**: a new RFC 3986 module. It provides the `Url` record, `parse` (errors name the byte offset), `to_string`, `resolve` (reference resolution), `percent_encode` / `percent_decode`, and `query_pairs` / `query_string`. `net.http` keeps its own lenient `parse_url`, so HTTP programs neither pay for this module nor change behaviour.
- **encoding.utf8**: a new module. `decode` validates `[Byte]` and returns `Err(offset)` at the first ill-formed sequence (overlongs, surrogates, codepoints above U+10FFFF, truncation). `decode_lossy` substitutes U+FFFD for each maximal ill-formed subpart. `is_valid` and `encode` complete it. `string.from_bytes` stays unchecked.
- **encoding.json**: `json_decode_report` returns `Result[JsonValue, JsonParseError]`, where the error carries the byte offset, the 1-based line, the 1-based column in characters, and the reason. `json_decode` accepts and rejects exactly what it did before.
- **crypto.legacy**: `sha1` and `md5`, for interoperability: the WebSocket handshake, git object ids, UUID v3/v5, ETags. Both are broken for security, and they live in their own module so that the import flags the legacy use.

### Changed

- The core string search functions add a small fixed compile cost to every program, measured under 0.5 % on an empty program.

## v0.175.0 (2026-10-24)

### BREAKING CHANGE

- **regexp**: `find`, `find_all`, `replace` and `split` follow Perl/RE2 leftmost-first semantics: the first alternative that matches wins (`a|ab` matches `a` in `ab`), and a group takes what its greedy branch prefers (`(a*)(a*)` on `aa` gives the whole run to group 1). `matches` still requires the whole string.
- **regexp**: matching is by codepoint instead of by byte, so `.` and negated classes take a whole character and `replace`/`split` never emit invalid UTF-8; match offsets are still byte offsets. `split` with a pattern that can match empty now cuts at every empty match (`"abc"` split by `x*` gives `["", "a", "b", "c", ""]`, as in Python and Rust).
- **regexp**: a repeat count above 1000, a pattern larger than 1,000,000 nodes after its repeats are expanded (such as `(a{1000}){1000}`), and an inverted class range such as `[z-a]` are compile errors.
- **regexp**: the debugging surface moved to two new modules. `parse_pattern`, `ast_show` and the pattern AST types are in `regexp.syntax`; `compile_nfa`, `nfa_show` and the NFA types are in `regexp.engine`. Add `import regexp.syntax` or `import regexp.engine` and call `syntax.parse_pattern`, `engine.compile_nfa`, and so on. `compile`, `find`, `find_all`, `replace`, `split`, `matches` and `Regex`/`Match`/`Capture` are unchanged.

### Fixed

- **json**: decoding follows RFC 8259 strictly: numbers with leading zeros and strings with raw control characters yield `None`. The most negative 64-bit integer decodes, a `JReal` always encodes with a fraction so it decodes back as a `JReal`, and a missing tuple element is reported at its own index.
- **toml**: the most negative 64-bit integer decodes, a key repeated inside an inline table is rejected, `encode` keeps an empty array instead of dropping it, and `encode` quotes keys that are not bare (`"b.c" = ...`).
- **http**: an invalid or out-of-range port is an error instead of becoming 80, an empty header name is rejected, a URL with only a query (`h?q=1`) keeps `h` as its host, `Transfer-Encoding: Chunked` is decoded whatever its case, and `read_request` reports a body cut short by the peer instead of returning it as complete.

### Changed

- **stdlib**: `regexp`, `encoding.json`, `encoding.toml` and `net.http` were rewritten into small functions behind contract tests and mutation sweeps, with no other change in behaviour; compile time is unchanged within measurement noise.

## v0.174.0 (2026-10-23)

### Added

- **wasm**: the native backend builds WebAssembly modules for `wasm32-wasi` and `wasm32-browser`, with no C emitted for user code, and it is now the default backend for both targets when `kai` was built with the WebAssembly LLVM target (released builds are). `extern "js"` and the web stdlib work on it; `--backend=c` or `KAI_BACKEND=c` selects the C path.
- **kai**: one compile-job budget shared by every `kai` process on the machine, so parallel builds (a test harness, `make -j`, two terminals) no longer multiply into more compiler processes than the machine can hold. It holds one slot per CPU, capped at one per GiB of RAM; `KAI_JOBS` overrides it, and under `make -j` `kai` follows make's jobserver instead.

### Fixed

- **typer**: a function with an open row variable is no longer charged an effect it does not perform — passing a function value through a pure function, or a later handler clause touching a local `var`, compiles again (a regression since 0.167.0).

## v0.173.0 (2026-10-23)

### Added

- **wasm**: `kai build --target=wasm32-wasi app.kai -o app.wasm` builds a single WebAssembly module for a WASI runtime, and `kai run --target=wasm32-wasi app.kai` runs it through `wasmtime` found on `PATH`. `File`, `Env`, `Clock`, `Random`, stdin and the exit status work on real WASI calls; the current directory is preopened, and `KAI_WASI_DIRS` (a `:`-separated list) chooses other directories. Fibers are not available on this target: a `main` that needs `Spawn`, `Actor`, `Cancel`, `Link`, `Monitor`, `Signal`, a network effect or `Js` is refused at build time, and a kept continuation stops at run time with a message naming the target.

## v0.172.0 (2026-10-22)

### BREAKING CHANGE

- A record field or a parameter (including a lambda parameter) whose name starts with an uppercase letter no longer compiles: rename it to `snake_case`. Fields of an `extern "C" type` keep their C spelling.

### Added

- **wasm**: `kai build --target=wasm32-browser app.kai -o out/app` builds a WebAssembly module and the page that loads it. A program whose `main` needs an effect the browser cannot run (signals, sockets, files on disk, stdin) is refused at build time.
- **wasm**: fibers, actors, `Clock.sleep` and `receive_timeout` run in the page. They suspend through JavaScript Promise Integration, so the page stays responsive. A page that suspends needs Chrome/Edge 137, Firefox 153 or Safari 27; a page that never suspends runs on any engine with WebAssembly exception handling.
- **ffi**: `extern "js"("path") fn … / Js` calls JavaScript. It covers functions, methods on the first argument, property reads and writes, and opaque handles that Perceus releases. A package lists its JavaScript modules under `[js]` in `kai.toml`.
- **stdlib**: `web.dom`, `web.timer`, `web.fetch` and `web.storage` are effects for the browser, installed by `web.run { … }`. DOM events arrive as values through `Dom.next_event()`, and `Dom.put_pixels` draws a whole frame with one call.
- **ffi**: `extern "C" fn` with a body exports a kaikai function to C, callable as a callback or from a foreign thread. `extern "C"("sym")` names the exported symbol.

### Fixed

- **parser**: a lowercase effect name is rejected at its declaration, instead of failing later as an unhandled row variable.
- **parser**: an interpolation hole `#{…}` holding more than one expression is a parse error; the extra tokens used to be dropped silently.
- **parser**: `_` as a lambda parameter says what is wrong and suggests `(x) =>` or `(_x) =>`.
- **typer**: a function whose declared return type is `Vec` accepts a list-shaped body, as a `let` annotation does.
- **cli**: a read-only build cache stays warm; an entry older than an hour no longer turns into a miss when its timestamp cannot be refreshed.
- **emit**: an unfilled hole's panic names the expected type on the native backend, as it does on C.
- **runtime**: `Process.exit` flushes stdout before exiting.

## v0.171.1 (2026-10-22)

### Fixed

- **typer**: a generator that relays another generator typechecks again when the inner generator is passed inline inside an outer `gen.generate` (a repeated effect label in a row is kept once; a regression from an earlier release)

## v0.171.0 (2026-10-22)

### BREAKING CHANGE

- **typer**: a closure that captures a capability now carries that capability's effect in its row, so code that let the closure outlive its handler (returned, stored, sent or spawned) stops compiling; it was a use-after-scope. A closure built from a capability parameter and called inside the same handler is also rejected; capture the handler's own alias instead.

### Fixed

- **typer**: carry a captured capability's effect in the closure's row
- **runtime**: keep the check runtime in a unit that only names the check summary
- **runtime**: serve ASCII Char strings from a static table
- **stdlib**: measure emoji clusters in text.display_width
- **test**: record the definition line of a const a test reads under coverage
- **parser**: name a reserved word written where a binder is expected
- **cli**: map the build directory out of modular C objects
- **cli**: compile modular C and the LTO probe by relative name so cold release builds are deterministic
- **typer**: identify the ordering containers by symbol, not by spelling
- **typer**: report an unordered tuple, Option or Result element at the comparison
- **runtime**: keep the forwarders the emitter reaches and the names tests rely on
- **runtime**: KAI_MAX_HEAP caps live bytes process-wide
- **emit**: a lambda capturing a capability no longer corrupts the evidence node
- **typer**: an effect operation named without a call is the lambda that performs it
- **typer**: order lists through the primitive Ord impls and give Bool one
- **cli**: report diagnostic paths as given in typecheck and the hole reports
- **mono**: key and name a generic's instances by the unit of a dimensioned type

### Changed

- **emit**: call a declared scalar builtin through its raw entry with the string borrowed
- **runtime**: keep the stderr wrappers out of line
- **runtime**: buffered stdin and block-buffered stdout flushed before the process waits
- **runtime**: keep the libLLVM bridge and the bench and check runtime out of programs that do not call them
- **runtime**: split runtime.h into cohesive headers under stage2/runtime
- **emit**: keep the donor-identity rule in the shared arm-top plan
- **stdlib**: list.length and list.reverse use the runtime builtins
- **emit**: one back-edge drop, slot-class and donor-identity decision
- **emit**: one callee classification and held-binder set for unwinding exits
- **core**: declare the console, file, collection and list-combinator builtins in the core
- **stdlib**: drop the private trim and zero-pad copies
- **stdlib**: join and replace through the runtime string join
- **stdlib**: render Char through the runtime UTF-8 encoder
- **stdlib**: fold ASCII case in one byte-map allocation
- **typer**: leave an unorderable container comparison builtin instead of walking for it
- **typer**: complete pruned bodies through the stream's pre-typing chain
- **runtime**: keep the capped heap paths out of line
- **runtime**: declare the allocator size query instead of including its header
- **runtime**: read a line with getc_unlocked under one lock
- **runtime**: find a substring with memchr on its first byte
- **runtime**: count RC alloc/free only when the trace is on
- **runtime**: share one FNV-1a helper between the string hash and the intern table
- **runtime**: delete code no production path reaches
- **emit**: one arm-top reuse plan for both backends

## v0.170.1 (2026-10-21)

### Fixed

- **typer**: a stdlib aggregate and an operator on a united value in one program no longer lose the scalar's `Add`/`Mul` impl to core pruning (fixed by demanding impls per receiver; regression in 0.170.0)
- **test**: `kai test --coverage` reports the lines of library functions again on native (regression in 0.170.0)
- **typer**: say a primitive head has no pipe op instead of blaming a missing module
- **cli**: create the missing parent directory of -o before compiling
- **test**: probe a library function the core cut completes late
- **cli**: fail at once when the kai-pkg helper's build lock cannot be created
- **cli**: key the cached runtime object and the binary memo by the C compiler's identity
- **compiler**: drop two imports the selfhost warning gate rejects
- **core**: mint char conversions by declaration id and keep the asan gate off declared names

### Changed

- **typer**: demand only the impls that serve a dispatcher's receiver
- **native**: parse the runtime bitcode while the front end runs
- **cache**: key a parsed user module by its own text
- **native**: leave large runtime helpers out of each modular partition
- **cli**: hash through a Sha value instead of one global state
- **runtime**: drop the raw-text evidence entries
- **unbox**: bind a raw Int let and run loops in place on native, releasing the box it takes
- **cli**: scan objects for the scheduler thread-local with the toolchain's own nm
- **core**: list the new CoreFn variants among the names the compiler writes
- **driver**: ask once per file whether it may declare a builtin
- **core**: declared core builtins ride the runtime value thunk
- **core**: declare 79 runtime builtins in the core with extern "kai"
- **typer**: say a pruned-core miss is a compiler bug
- **typer**: keep did-you-mean candidates and hoisted names independent of the left-out core
- **typer**: leave unreached core functions out before the front end walks them
- **cli**: link the modular C build with ThinLTO only for --release

## v0.170.0 (2026-10-21)

### BREAKING CHANGE

- a thunk handed to spawn must not carry Mutable; let one
fiber own the state and message it.
- several statements on one line need `;` between them.
- a unit annotation on an imported alias of a non-numeric
scalar (`pub type Tag = String` used as `Tag<m>`) is now rejected, like the
same annotation on a local alias.

### Added

- **tools**: print the monotonic clock after each driver pass under KAI_PASS_CLOCK
- **stdlib**: add array.same for Array identity

### Fixed

- **unbox**: keep native's let binding as it was
- **emit**: dead-strip the modular C link so an uncalled extern fn does not need its symbol
- **compiler**: drop an unused import that fails the selfhost warning gate
- **typer**: resolve a return-dispatched protocol op used as a value, reject it when unfixed
- **cli**: keep a fresh object dir out of the cache trim's reach
- **compiler**: drop an unused import that fails the selfhost warning gate
- **driver**: a core module compiled as the root is that module, so its test blocks run
- **tools**: key a stored kaic2 build by its boot release and store it at the fixed point
- **emit**: keep native label slots in the user symbol namespace
- **perceus**: drop an arm binder a nested lambda captures at the arm's exit
- **derive**: bound derived Json recursion through a nested record by memory
- **typer**: check nursery brands after the resolver, keyed by id
- **diag**: point call diagnostics at the offending argument and name the row variable
- **derive**: count a library name a derive mints by id as a mention of its import
- **derive**: mint the core and library names a derived BinSerialize body mentions by id
- **derive**: mint the core and library names a derived Json/Layout body mentions by id
- **typer**: reject a spawned thunk with Mutable in its effect row
- **parser**: reject a second expression on the same line with no separator
- **typer**: follow an imported alias to its scalar when judging a unit-annotated head
- **typer**: a qualified written type never falls back to the core type of its spelling
- **emit**: name a dispatcher's protocol by id so a user Eq is not the core Eq
- **typer**: diagnose a constant cycle inside one module
- **tools**: seed cost-ab builds from the stored base build, one temp dir per run
- **tools**: store prebuilt builds as a runnable dev layout

### Changed

- **driver**: prune the core on every native-modular compile
- **unbox**: bind a boxed scalar let raw and keep it raw inside in-place loops
- **emit**: link the modular C build with ThinLTO when the linker keeps an LTO cache
- **derive**: call a nested record's Json impl through its dispatcher by id
- **test**: keep the compiler and core digests of a kai test run in the memo directory
- **compiler**: name modules after their layer
- **runtime**: classify the interned label table in the runtime global audit
- **runtime**: compare interned effect labels in the evidence walk
- **perceus**: hoist the Vec fields of let-, arm- and lambda-bound records
- **perceus**: hand on the binders a lambda declares instead of dup'ing every read
- **typer**: collect diagnostics and render them once at the end of the phase
- **native**: test list cells through inline i32 predicates
- **native**: seed the Int binders of a destructuring let raw by binder identity
- **typer**: empty the bodies of core impl methods before the front end walks them
- separate statements with ; in the sources embedded in scripts and docs
- separate statements written on one line with ;
- **typer**: hold the bodies of core impl functions until the program asks for them
- **typer**: resolve a type name over declared and foreign types through one helper
- **emit**: decide a native mono instance by its function identity, not its symbol text
- **emit**: drop the dead Numeric add/mul operation numbering
- **typer**: lower var cells by binder identity, not by the text n.get() / n.set(v)

## v0.169.0 (2026-10-20)

### BREAKING CHANGE

- receiver.f(args) no longer calls f(receiver, args), and method sections (.f(args)) are gone; write receiver |> f(args).
- comparing functions, or values that hold functions, with `==`
or `!=` no longer compiles.

### Added

- **typer**: remove UFCS
- **typer**: data types are Eq structurally, functions are not, tuples order lexicographically

### Fixed

- write the pipes in the kaikai sources embedded in scripts and drop an unused import
- **typer**: resolve a core-qualified eq over data to the structural comparison

### Changed

- **typer**: read and write a Ref by its type, not by method name
- **examples**: write method calls as pipes
- write method calls as pipes in tools, demos, tests and the compiler
- **stdlib**: write method calls as pipes
- **typer**: express the structural eq rewrite with and_then
- **stdlib**: order tuples without helper functions
- **typer**: skip core types when collecting those that hold functions
- **typer**: keep the structural Eq decision in an existing module
- **typer**: resolve each type's field heads once when deciding structural Eq
- **typer**: decide structural Eq from a precomputed set of types holding functions
- **compiler**: write the one method call in driver_imports as a pipe

## v0.168.0 (2026-10-20)

### BREAKING CHANGE

- (h => h |> twice) is the lambda h => (h |> twice), no
longer twice(h => h). The corpus has no such site outside three
negative diagnostic fixtures, rewritten to the bare-stage form.

### Added

- **stdlib**: Option and Result ride the pipes
- **parser**: a lambda in parentheses or an argument spans the pipes
- **parser**: add the ?? default operator for Option

### Fixed

- **typer**: drop two unused imports that fail the selfhost warning gate
- **typer**: a function argument may perform fewer effects than its parameter's row allows
- **typer**: keep the |> hint for a stage lambda that wants the whole container
- **typer**: seed every pipe stage lambda with the element type

### Changed

- **typer**: keep the call-argument widening in infer_unify_rows

## v0.167.1 (2026-10-20)

### Fixed

- **typer**: a bare homonym under a pipe waits for a headless receiver instead of guessing
- **compiler**: builtins lowered in place usable as function values
- **native**: classify a lifted body by the declaration it is lifted out of

### Changed

- **compiler**: merge leaf modules into the modules that own their concept
- **compiler**: merge the typer, pattern, tail, resolver and cli leftovers into cohesive modules
- **compiler**: split compile_source into staged driver modules
- **compiler**: move the ast dump, command line and import loading out of driver.kai
- **compiler**: split desugar.kai into cohesive modules
- **compiler**: split refinements.kai into predicate algebra, entailment and contracts
- **compiler**: split ast.kai along its type-family seams into four modules
- **compiler**: split the kir_lower state from its signature and layout helpers
- **compiler**: split emit_shared into cohesive modules and fold emit_ffi_c, emit_slices into their homes
- **compiler**: fold the emit_native, emit_reuse and emit_seq dwarf modules into cohesive homes
- **compiler**: split the emit_c expression core into a declared import cycle of six modules
- **compiler**: split the kir_lower_walk recursive core into five declared-cycle modules
- **compiler**: merge the scattered home, scope, pipe, record, mutation, layout and builtin dwarf modules by cohesion
- **compiler**: merge the effect, handler, unwind, infer and driver dwarf modules by cohesion
- **fmt**: split the type and pattern forms out of fmt_expr
- **compiler**: move the leaf helpers out of kir_lower_walk into cohesive modules
- **compiler**: decompose the extreme-complexity emit_c helpers the split carries
- **compiler**: split the emit_c layers around the expression core into cohesive modules
- **compiler**: merge the monomorph and mono dwarf modules by cohesion
- **compiler**: merge the kir core, closure_spec, cache and naming dwarf modules by cohesion
- **compiler**: merge the kir linearity and lowering dwarf modules by cohesion
- **compiler**: fold the remaining dwarf modules into acyclic homes
- **compiler**: absorb the lex, fmt and migrate entry modules into their satellites
- **compiler**: merge the fmt, lint, migrate and mutate dwarf modules by cohesion
- **compiler**: merge the scope, name, pub, symtab, modules, type and kind dwarf modules by cohesion
- **compiler**: merge the core, lex and resolve dwarf modules by cohesion

## v0.167.0 (2026-10-19)

### BREAKING CHANGE

- code that passes an effectful closure where a pure
function type is expected is now rejected. Widen the expected function
type's row (`/ e`) or handle the effect before the call.
- the Stream constructor now wraps `() -> Unit / Emit[t] + e`
instead of `((t) -> Bool / e) -> Unit / e`. Code that built or matched
`Stream(...)` directly must produce through `Emit.emit` and consume through
a handler; from_list, read_lines, write_lines and the pipe stages are
unchanged for their users.

### Added

- **stdlib**: stream is a generator over the Emit effect

### Fixed

- **typer**: drop an unused import that fails the selfhost warning gate
- **native**: keep --native-obj-dir out of the core pre-key
- **cli**: native builds compile the entry from its own path
- **native**: give the whole target file one module and one object
- **typer**: take a module's union rows by identity, not by position
- **stdlib**: allocate the policy mailbox without a Pid-returning helper
- **typer**: a declared row variable is rigid in its function body
- **typer**: resolve an extern type from its own module when another module declares the same name
- **fmt**: keep trailing comments on clause-block arms; parse a punned last field before a newline-then-brace
- **perceus**: a call through a dup'd closure read is an owned rvalue in a borrowed slot
- **perceus**: a handler clause registers its op arguments for unwind on C
- **perceus**: a closure body pasted as a block keeps its type

### Changed

- **compiler**: merge the desugar, refine and interp dwarf modules by cohesion
- **compiler**: merge the protos, proto and derive dwarf modules by cohesion
- **perceus**: merge the borrow-strip, linearity, core and reuse dwarf modules by cohesion
- **typer**: map a surface form's children without a pure callback
- **perceus**: merge the read, payer, lend and drop dwarf modules by cohesion
- **effects**: resolve the fiber once per evidence lookup and test Cancel by its first byte
- **compiler**: merge the unbox, resume and borrow dwarf modules by cohesion

## v0.166.0 (2026-10-19)

### BREAKING CHANGE

- an `extern "C" type` or `opaque` is private unless
declared `pub`. Add `pub` (`extern "C" pub type T = ...`) to any extern
type that other modules import or that a `pub` signature names.

### Added

- **resolver**: add pub(pkg), a declaration exported to its own package
- **resolver**: allow import cycles between modules of one package

### Fixed

- **typer**: keep the declares-but-does-not-export wording for non-core heads
- **stdlib**: keep only each in array; point |, || and |? over Array at array.to_list
- **typer**: give Array the canonical pipe functions and report a missing one accurately
- **ffi**: extern fns as values, pub extern types with record spread
- **effects**: an op performed in a handler clause reaches the next outer handler
- **typer**: a generic body's protocol operations resolve at compile time or are rejected
- **kir**: a `++` operand without a type is an internal error, not a string concat

### Changed

- **typer**: print the callee of a rejected operator from its id, drop the census row
- **stdlib**: fold a nested field's rebase into one library call
- **stdlib**: fold a nested field's rebase into the tower's error arm
- **stdlib**: rebase a nested decode failure without string_length
- **stdlib**: rebase a nested decode failure through a non-generic helper
- **stdlib**: decode derived Json in memory linear in nesting depth

## v0.165.4 (2026-10-19)

### Fixed

- **typer**: a function the cut emptied joins the pool whichever view says it feeds the unwind analysis
- **typer**: key the candidates' signatures by identity, not spelling

### Changed

- **typer**: drop the retry wording the early cut no longer has
- **typer**: empty every core body and complete it when the program asks for it
- **front**: pass a core function through the front end on its own
- **resolve**: number locals from the declaration's place in the stream
- **typer**: delete the type-blind core reach, keep the cut's predicates
- **precut**: seed the pipe fusion helpers only when a pipe fires them
- **typer**: type core bodies only when the typed program asks for them
- **typer**: split typecheck_module into a declaration front and a body half

## v0.165.3 (2026-10-18)

### Fixed

- **perceus**: keep the operand type when a lambda take strips a param's dup
- **driver**: drop the unused derive_mint import that fails the selfhost warning gate
- **driver**: a stdlib copy at another path is the same core, not a second module

### Changed

- **typer**: group the walker into five cohesive modules
- **typer**: flatten the walker modules and split calls, pipes and match along their seams
- **typer**: update InferState with a spread so a unique state is reused in place
- **typer**: split the inference walker by construct behind a walker record
- **emit**: resolve a thunk's evidence frame in one pass and share one closure per capture-free fn
- **typer**: build the effect default-ops table once per program, not once per module
- **typer**: extend the handle-holding marks per module instead of closing over every earlier type
- **compile**: prune the JSON bind library unless a Json derive needs it
- **typer**: count a module's new env entries as they are added instead of re-walking the env per module
- **typer**: keep infer_decl and the coverage walker allocation-free per decl and per node
- **typer**: rewrite the infer modules' heaviest functions flat
- **typer**: repoint ledgers and lint baseline at the infer modules
- **typer**: split infer.kai into layered modules
- **core-reach**: type the Eq/Ord impl groups only when the typed program needs them

## v0.165.2 (2026-10-18)

### Fixed

- **stdlib**: bound derived Json recursion depth by memory, not by the fiber stack
- **tools**: write the KIR verify report for test fixtures in the leak gate
- **perceus**: keep a param read ahead of a block whose tail has a base path from moving raw
- **runtime**: walk a list's spine iteratively in structural equality
- **derive**: keep a decoded field's binder from shadowing the reader's parameters
- **mutate**: elide a call whose receiver is parenthesised, and widen negate over leading groups

### Changed

- **perceus**: write a Vec in place through a fold lambda, an arm binder and a record field
- **perceus**: build the read table once in perceus_decl_b
- **perceus**: give test and bench bodies the full paramless Perceus rewrite

## v0.165.1 (2026-10-18)

### Fixed

- **driver**: keep the whole-core retry from repeating the branded-fiber warning

## v0.165.0 (2026-10-18)

### BREAKING CHANGE

- a function whose return type holds a Fiber[T] or Pid[Msg]
through a record field no longer compiles.
- programs that annotated a String, Bool, Char or Unit
with a unit no longer compile.
- a function that writes a parameter array inside a loop
body, or passes a local array to a user effect operation and then
mutates it, was accepted without `/ Mutable` and is now rejected.

### Added

- **kai**: list a suite and its sources with kai test --list / --deps

### Fixed

- **typer**: name no field in the record escape note and pin the census
- **typer**: reject a Fiber or Pid held by a record field in a return type
- **runtime**: drain nurseries and restore the dispatch mask on every handle exit
- **runtime**: leave no stale state when a cancel lands in a user handler
- **runtime**: deliver a linked peer's cancel to the main fiber
- **tools**: seed a worktree only from its base commit's kaic2
- **kai**: write kai_ffi.h during the normal compile instead of a second pass
- **kai**: decide the kai_ffi.h include path from the program, not from a scan of C sources
- **kai**: put the generated kai_ffi.h on the include path of hand-written C sources
- **typer**: judge the unit-annotated head through aliases, not the expanded carrier
- **typer**: decide the unit-annotation head by the resolved scalar, not its spelling
- **typer**: reject a unit annotation on a non-numeric builtin head
- **typer**: count one scope in both hole reports and report pattern holes
- **typer**: report one error for an undeclared effect in main
- **typer**: anchor 'effect not handled' at the escaping call and name the real scope
- **typer**: walk loop bodies and operation arguments in the Mutable masking rule
- **typer**: eta-expand a constructor read as a function value
- **fmt**: keep the unit under .N and count codepoints for a width

### Changed

- **typer**: read a sum's payload types from its resolved constructor schemes
- **typer**: one fixed point for the handle table and a gate on the resolved return type
- **typer**: resolve each declaration's mentioned types once for the carrier table
- **typer**: answer the Cont and Seq crossing checks from the per-program carrier table
- **typer**: answer the return-type handle check from a per-program carrier table

## v0.164.0 (2026-10-17)

### Added

- **kai**: bound the shared build caches by recency and add kai clean

### Fixed

- **kai**: refresh the cached runtime object before linking it
- **kai**: a trim can never fail a build that reuses a cached entry

### Changed

- **compile**: prune the core of a c-modular build against a cached core TU set

## v0.163.0 (2026-10-17)

### Added

- **syntax**: format specs after a top-level colon in interpolation holes
- **kai**: kai run builds at optimisation level 1 on both backends

### Fixed

- **stdlib**: regexp, json_encode and toml walk nested data in constant stack
- **syntax**: cut an interpolation body at its spec by index, not through a record
- **stdlib**: string.fixed rounds the exact binary value like printf
- **tools**: cost-ab points each kaic2 at its own tree's core

### Changed

- **compile**: keep the core variant sort and the TU lookup in tail position
- **compile**: prune the core of a c-modular build against a cached core TU set
- **stdlib**: regexp walks nested patterns on the work stack only
- **stdlib**: recurse plainly to a depth bound, switch to the work stack past it
- **syntax**: move the width pads that only specs use out of core
- **syntax**: load the format library only for files that use a precision spec
- **native**: key the shared core object by opt level

## v0.162.0 (2026-10-17)

### Added

- **lint**: non_tail_list_recursion flags a self-call on a destructured list tail outside tail position

### Fixed

- **lint**: list non_tail_list_recursion's message names in the written-readers ledger
- **lint**: non_tail_list_recursion keeps names out of identity; complete the doc blocks
- **lint**: non_tail_list_recursion exempts modulo-cons sites the compiler loops
- **mutate**: resolve a call elision by the call's own span
- **mutate**: list a call elision once when the call sits under a method call
- **stdlib**: keep open-row list walks, regexp dumps and toml headers in constant stack
- **stdlib**: run list-shaped stdlib walks in constant stack

### Changed

- **compile**: keep the modules the compiler writes calls into whole
- **compile**: prune unreached functions of imported library modules before infer

## v0.161.0 (2026-10-17)

### BREAKING CHANGE

- == on Array[t] compares contents; code relying on
identity must wait for array.same.

### Added

- **stdlib**: Vec rides the map, flat_map, filter and each pipes
- **stdlib**: Duration operators and real.to_fixed
- **runtime**: compare Array contents with ==

### Fixed

- **stdlib**: string.join runs in constant stack
- **typer**: pin a pipe lambda's parameter when its body calls a method on a field of it
- **tools**: cost-ab builds both sides with one recipe and reads each side's stdlib
- **stdlib**: json_decode keeps a NUL decoded from \u0000
- **kai**: run every file's blocks as the root of its own runner
- **resolve**: keep a root file named like a core module distinct from it
- **typer**: resolve a synthesised law check in its impl's own module
- **kai**: run a module's test blocks once, under its own file
- **emit**: unit_name no longer interns its string
- **resolve**: nested stateful handlers no longer warn that the outer state wins
- **typer**: say how to fix a stranded zero()
- **typer**: reject an effectful const initialiser

### Changed

- **ci**: build native fixtures at O0 in the tier1-native shards and under kai test

## v0.160.1 (2026-10-16)

### Fixed

- **typer**: decide the List alias by declaration ids, not spelling
- **typer**: decide List[T] per reference inside the qualified-type walk
- **typer**: make List[T] and [T] the same type in every type position
- **runtime**: publish interned variants race-free under M:N
- **runtime**: wake a cancelled await or nursery join and cancel the children of an unwound scope
- **runtime**: unlink the receive waiter and release the pid on a cancel inside receive_timeout
- **kir**: model heap literals and fixed-width boxes as owned references in the linearity check
- **driver**: keep the whole-core retry from repeating warnings the first pass printed
- **typer**: type a named pipe-stage parameter at the element when its body calls a method on it
- **diag**: report a qualified pattern of a missing module under --diags-json
- **runtime**: wake a sender parked on a full BlockSender mailbox when it is cancelled

### Changed

- **typer**: skip the per-module List lookup when no type List is declared
- **typer**: match the List head as a guard arm so other types pay nothing
- **build**: compile fixture C at -O0 by default under kai test and the tier gates
- **diag**: read the pattern diagnostic file only when a diagnostic is made

## v0.160.0 (2026-10-16)

### BREAKING CHANGE

- Queue is now { front, back, len } and Stack is
{ items, len }, where len is the number of elements. Code that builds or
destructures these records by field must supply len (the length of front
plus back, or of items); code that goes through queue.empty, push, pop,
from_list and the other functions is unaffected.

### Fixed

- **runtime**: keep the variant-head table reachable when nothing reads it
- **core-reach**: ignore impls an earlier cut dropped when the typed cut selects by runtime head
- **lint**: decide core by module identity, keep a single-file lint to its unit
- **lint**: keep a combinator-shaped match that tail-calls its function or defines the combinator
- **typer**: hint that a leading dot starts a new statement when the tail section mismatches
- **derive**: derive BinSerialize for a Byte field as one raw byte
- **diag**: report unit, shape and variant-capacity errors under --diags-json
- **emit**: keep a region's arena inside a closure body
- **lint**: lint a package module the entry never imports as its own root
- **stdlib**: trim list show's RC traffic and run the RC budget gate in CI

### Changed

- **parse**: keep every regrouped parser file at B or better
- **parse**: regroup the 25 parser modules into 9 cohesive files
- **emit**: emit the variant-head table as a constant instead of building it at startup
- **core-reach**: walk the typed program without allocating positions for the common nodes
- **core-reach**: cut the core by reachability after monomorphisation
- **stdlib**: keep core off the combinator rewrite and derive Byte without new helpers
- **stdlib**: write non-looping Option matches as combinators
- **stdlib**: multiply, divide and convert BigInt in subquadratic time
- **parse**: flatten and split the parser into layered A-grade modules
- **parse**: add the parser's token-eat and located-node helpers
- **parse**: split the recursive core into layered modules behind an expression entry in the parser
- **stdlib**: keep an element count in Queue and Stack so size is O(1)

## v0.159.0 (2026-10-16)

### Added

- **stdlib**: make math.real rounding generic over Real<u> and add round_to

### Fixed

- **stdlib**: show a list with a tail loop so a long list does not overflow the stack
- **diag**: keep the point-free section diagnostic as it was
- **typer**: leave external_demand's loop bodies unjudged; register the namespace fixtures in the matrix
- **runtime**: compare containers holding a NaN structurally and wake a peer a link cancels
- **diag**: hint at a leading dot after an expression and name the reason of a failed interpolation body
- **refinements**: substitute self through every expression form of a predicate
- **typer**: descend into intrinsic and surface nodes in the Mutable masking walks
- **driver**: fail a batch output write with a message and a nonzero exit
- **runtime**: real_to_int of exactly 2^63 is out of range instead of an undefined cast
- **unbox**: restrict the raw unit coercion to a Real carrier

### Changed

- **stdlib**: render list show as a piece list joined once
- **stdlib**: show lists, maps and sets in linear time and size maps in O(1)
- **parse**: list the parser's literal tests under their new functions
- **parse**: merge the small modules and rewrite the core parse functions as shared stage helpers
- **parse**: carry the interpolation failure doc forward
- **parse**: flatten the heavy parse functions of the new modules into per-stage helpers
- **parse**: split the parser into state, literal, operator, declaration and helper modules
- **parse**: dispatch declarations, handlers, fn and effect heads through per-stage functions
- **parse**: compare token kinds by a flat case code instead of a nested match
- **stdlib**: append to a file by writing only the new bytes
- **core-reach**: a comparison operator no longer keeps the primitive Int and Real impls of Eq and Ord
- **core-reach**: a field read that is not a call's callee no longer reaches core functions by name
- **compiler**: index the import check's file, origin and name lookups
- **stdlib**: accumulate the Writer log in linear time
- **stdlib**: parse and render BigInt decimal text with nine digits per step
- **stdlib**: fold single-use regexp helpers into their callers
- **stdlib**: search, replace, split and compile regexes in linear time
- **stdlib**: encode hex and base64, decode chunked bodies and drain children in linear time
- **stdlib**: inline single-use helpers in the TOML module
- **stdlib**: decode and encode TOML in linear time
- **core**: read decl_bodies in the core reach and precut walks
- **emit**: match every KIR op and statement when keying the native cache
- **unbox**: a variant Int binder read only by int_to_real stays raw on native
- **unbox**: int_to_real and real_to_int lower to raw conversions instead of boxing
- **stdlib**: shrink the JSON module's compile cost
- **stdlib**: decode and encode JSON strings in linear time
- **unbox**: a unit coercion over a raw Real stays raw instead of boxing at its border
- **runtime**: derive the Real printer's powers of ten from 26 base entries
- **runtime**: print a Real's shortest round-trip digits without retrying %.*g
- **kai**: hash the runtime headers once and keep the digest across builds
- **emit**: a constructor `let` destructure reads raw Int slots and takes its cell apart like a match arm

## v0.158.1 (2026-10-15)

### Fixed

- **typer**: blame the Mutable demand that broke the masking, not the first use
- **imports**: text inside a string literal is not a use of an import

### Changed

- **core-reach**: an arithmetic operator no longer keeps the primitive impls of its protocol
- **imports**: walk a string literal by byte and stop once nothing is pending

## v0.158.0 (2026-10-15)

### Added

- **kai**: [native.<module>] tables link only for builds that import the module
- **kai**: [native] libdirs and pkg-config locate libraries off the search path

## v0.157.0 (2026-10-15)

### BREAKING CHANGE

- a `.` inside a call argument on the right side of a
`|`, `||` or `|?` stage now refers to the stage's element instead of
wrapping that argument in a lambda: `xs | f(g(.))` means
`xs | (x) => f(g(x))`, and `xs | .map(.length())` means
`xs | (x) => x.map(x.length())`.

### Added

- **parse**: the |! pipe runs a stage for its effect on every element
- **parse**: a pipe stage owns the `.` inside `#{...}` bodies
- **parse**: a pipe stage owns every `.` on its right side
- **stdlib**: export the canonical each from every strict collection
- **lint**: flag every discarded non-Unit value, effectful or not
- **stdlib**: add core ignore as the explicit discard

### Fixed

- **parse**: an interpolated string pattern keeps its parsed bodies
- **fmt**: keep the parentheses around a placeholder pipe used as an operand
- **resolve**: explain a lambda parameter cut off by a pipe

### Changed

- **compiler**: one dispatch-pipe node for map, flat-map and filter
- **parse**: scan an interpolated literal once, in the parser

## v0.156.0 (2026-10-14)

### BREAKING CHANGE

- `encoding.hex.to_int` and `encoding.hex.from_int` are
removed. Use `to_int_radix(s, 16)` and `int_to_string_radix(n, 16)`;
the latter returns `Option[String]` and renders a negative with a
leading `-` where `hex.from_int` returned "0".

### Added

- **stdlib**: parse and render integers in a radix in core; hex keeps only bytes

### Fixed

- **desugar**: lower record spreads and positional literals in const initializers

### Removed

- **resolve**: the same-type import shadow check added in 0.155.0 is
reverted. A bare name an opened import declares shadows the core one in
the files that import it, whatever the two functions' types, as
`kai info packages` documents; code that 0.155.0 rejected compiles again.

## v0.155.0 (2026-10-14)

### BREAKING CHANGE

- a bare call of an opened import's function that has the
same type as the core function of its name no longer compiles; write it
qualified (`hex.to_int`), pick it (`import encoding.hex.{to_int}`), or
import the module under a qualifier so the bare name means the core one.

### Fixed

- **resolve**: reject a bare use of an import that shadows a core fn of the same type
- **runtime**: set the feature-test macros once per translation unit

### Changed

- **resolve**: take a shadowed builtin's signature while the resolver holds its name

## v0.154.0 (2026-10-14)

### Added

- **test**: per-block line coverage with kai test --json --coverage

### Fixed

- **runtime**: give the poolless modes the slab teardown hook
- **cli**: name a relative entry in native diagnostics as the C path does
- **runtime**: free the slabs after the exit reports read them
- **driver**: compose --emit=kir with --test, --bench and --prop-check
- **kai**: set the runtime's feature-test macros ahead of a CFLAGS -include
- **emit**: a self tail call's goto value has the fn's raw return type
- **typer**: a minted DecimalBig literal types its BigInt call
- **native**: a boxed call to a program fn spelled kai_* keeps its own symbol
- **region**: one region-brand predicate for the signature and the ctor
- **typer**: one concreteness predicate, so a lambda waits on a unit variable
- **typer**: the spawn-capture check rejects a captured sum that stores an Array or a Ref
- **runtime**: unary minus on a boxed Byte wraps like the raw one
- **runtime**: a NaN Real compared with itself through one binder is unequal
- **cli**: go straight to the C backend when kaic2 has no libLLVM
- **check**: run the law checks of the build's own impls only
- **cli**: take the macOS stack flag from the C compiler's target, not the host
- **runtime**: cache kai_fiber_stack_size in a relaxed atomic

### Changed

- **typer**: scan only the mutating shapes for the cell carriers
- **cli**: ask a kaic2 for its native backend once per binary

## v0.153.0 (2026-10-14)

### BREAKING CHANGE

- a root module's `main` whose result is neither `Int`
nor `Unit` (annotated or inferred) no longer compiles.
- a real literal that overflows `Real` (`1.0e999`) no
longer compiles to `0.0`; it is a compile error.

### Fixed

- **cli**: kai lint fails on a type-rejected program; fmt and help cleanups
- **typer**: the entry `main` returns Int or Unit
- **typer**: mint a negated literal to the annotated type
- **parse**: accept a module-qualified label in an effect alias
- **parse**: reject a real literal past the Real range
- **tools**: script, CI and install hygiene from the debt audit (#2814)

## v0.152.3 (2026-10-14)

### Fixed

- **perceus**: a pub loop that hands its own ^ slot an owned value runs in a worker that owns the slot (#2812)
- **perceus**: a loop that hands a borrowed slot a value it owns owns that slot (#2811)
- **perceus**: a self tail call that passes a borrowed parameter on releases the binders its arguments read (#2810)

## v0.152.2 (2026-10-14)

### Fixed

- **perceus**: a borrowed slot releases what it is handed, in order, and a ^ parameter survives the reads that consume their operand (#2803)

## v0.152.1 (2026-10-14)

### Fixed

- **perceus**: a mutual tail call releases the binders its arguments read (#2809)
- **diag**: the checks that printed and counted hand their diagnostics to --diags-json (#2806)

## v0.152.0 (2026-10-13)

### BREAKING CHANGE

- a program whose interpolation named an undeclared type, built an undeclared record or qualified a name with a module it does not import compiled before and is rejected now; an interpolation inside a type's `where` predicate is an error with its own message.

### Fixed

- **runtime**: a send that lands as receive_timeout parks wakes the receiver (#2808)
- **parse**: an interpolation body is an ordinary expression from surface lowering on (#2801)
- **lint**: a lint reports on the package's own files, not on the modules they import (#2807)

## v0.151.0 (2026-10-13)

### BREAKING CHANGE

- `add(x, zero())` and `let z = zero()` used only as such
an argument no longer compile: the right operand of `Add[a]` is the
protocol's own parameter and fixes no type for it. They panicked at run
time before. Annotate the value: `let z : T = zero()`.

### Fixed

- **perceus**: the jump releases a boxed scalar parked in a tail-argument slot (#2802)
- **resolve**: a refinement predicate resolves module-qualified names (#2800)
- **emit**: a raw binder takes its scalar whatever the form of its initialiser (#2799)
- **monomorph**: a const initialiser's calls reach their specialisations (#2797)
- **typer**: a nullary protocol operation whose type nothing fixes is a compile error (#2798)

## v0.150.0 (2026-10-13)

### BREAKING CHANGE

- inside a const initialiser, `m.x` with `m` an imported
module now names the module's `x`, as in a function body. A const that
shares the module's name no longer wins there.

### Added

- **stdlib**: Process.uid returns the effective uid of the running process (#2793)

### Fixed

- **resolve**: a const initialiser resolves module-qualified names as a function body does (#2794)
- **resolve**: a suffixed literal inside an interpolation needs its import like one outside it (#2796)
- **emit**: a comparison reaches a member's impl through Option, Result and generic impls (#2792)
- **emit**: a native partition's cached object is keyed on everything it is emitted from (#2791)

### Changed

- **emit**: a native partition emits the thunks of its own functions, and only those taken as values (#2795)

## v0.149.0 (2026-10-13)

### BREAKING CHANGE

- `kai test`, `kai bench` and `kai check` no longer run
the blocks of a stdlib module or of a dependency the package imports,
so the count a package reports drops by those blocks. A raw
`kaic2 --test` runs the root's blocks alone unless `--test-own` names
more.

### Fixed

- **cli**: a test run holds the blocks of the package under test, not of the modules it imports (#2787)

## v0.148.0 (2026-10-13)

### BREAKING CHANGE

- unary `-` on a type with no negation is a compile
error. `-"abc"` and `-true` used to compile and abort at run time; on
the C backend `-true` evaluated as true.
- a printed Real that six digits did not name now shows
more digits: `0.1 + 0.2` prints `0.30000000000000004`, `1234567.0`
prints `1234567`, `123456789.125` prints `123456789.125`. Output that
relied on the six-digit rounding changes; round the value first
(`real.round(x * 100.0) / 100.0`) to print fewer.

### Added

- **typer**: unary minus dispatches through the Neg protocol (#2784)

### Fixed

- **runtime**: a Real prints as the shortest text that reads back as the same number (#2779)

### Changed

- **runtime**: host facilities sit behind capability macros (#2783)
- **compiler**: the resolver moves home only when the next declaration is in another module (#2785)
- **compiler**: the ids of the core protocols and effects are tabulated (#2782)

## v0.147.0 (2026-10-13)

### BREAKING CHANGE

- on the C backend a Real literal with more than six
significant digits is now the number the source wrote. A program built with
`KAI_BACKEND=c` that printed or compared the rounded value changes its
output; the native backend's first build of a program is unchanged.
- a field read on a record under a unit or a refinement,
or on an `extern "C"` struct, has the field's declared type. A program
that used such a value at another type no longer typechecks; for
example `int_to_string(d.raw)` with `d : Decimal<USD>`, whose `raw` is
an `Int128`.

### Added

- **install**: a release that does not start on the system is refused (#2778)
- **release**: publish a linux-aarch64 tarball (#2776)

### Fixed

- **runtime**: the stack-segment switch is compiled by GCC on aarch64 (#2774)
- **emit**: a Real literal keeps every digit on the C backend and across a cached build (#2777)
- **typer**: a field read on a type with no fields is a type error (#2773)
- **typer**: a field read on a record under a unit, a refinement or an extern struct is typed (#2768)

## v0.146.2 (2026-10-12)

### Fixed

- **typer**: a mixed-operand operator is typed as what its impl returns (#2767)
- **runtime**: a chain of shared filter stages deeper than a fiber's stack is read over further stack segments (#2764)
- **typer**: a field access on a sum type is a type error (#2762)
- **runtime**: a chain of lazy stages deeper than a fiber's stack is read over further stack segments (#2758)

### Changed

- **runtime**: a closure's captures do not reach libc (#2761)
- **build**: the bootstrap's one-use binaries are compiled without optimisation (#2765)

## v0.146.1 (2026-10-12)

### Fixed

- **typer**: a call settles its earlier arguments before a later lambda argument is walked (#2757)
- **resolve**: a handler-state alias yields only to a binding the clause reaches (#2763)
- **runtime**: a NaN `Real` compares unordered under every operator (#2760)
- **typer**: a lambda's parameters take the expected domains before its body is walked (#2753)
- **desugar**: a multi-column match lowers each arm once (#2759)
- **native**: a build whose cache cannot be written emits its core object beside the program (#2754)
- **lint**: redundant_match_catchall judges only a match the source spells (#2752)
- **kai**: mutate names a module as it is imported when the entry sits in a subdirectory (#2751)

### Changed

- **stdlib**: a filter stage of a lazy sequence is read in a loop, and stacked stages merge into one (#2756)

## v0.146.0 (2026-10-12)

### Added

- **typer**: a lazy range walks Chars as well as Ints (#2745)

### Fixed

- **kai**: a build finds the cached core object again, so it builds against a read-only cache (#2749)
- **runtime**: the variant name and slot-mask table spans the tag space and never grows (#2735)

## v0.145.0 (2026-10-12)

### Added

- **stdlib**: a const holding a Seq is evaluated once per fiber (#2731)

### Changed

- **typer**: the identity of a stdlib type is tabulated, not derived at every test (#2732)

## v0.144.0 (2026-10-12)

### BREAKING CHANGE

- `lazy` is a reserved word. A binding, function or field
named `lazy` must be renamed.

### Added

- **parse**: `lazy [...]` writes a `Seq`, and list patterns read one (#2727)
- **stdlib**: seq, lazy sequences over a runtime cell evaluated at most once (#2726)

### Fixed

- **kai**: the binary memo keys on the sources the compile read, and no lookup starts the compiler (#2729)
- **kai**: a package that depends on one whose entry sits in a subdirectory resolves its modules (#2730)
- **kai**: evicting memo entries leaves the digests kept beside them (#2725)

### Changed

- **kai**: a kai build with nothing changed builds nothing (#2729)

## v0.143.0 (2026-10-12)

### Added

- **typer**: a range walks Chars as well as Ints (#2722)

### Fixed

- **kai**: a package whose entry sits in a subdirectory resolves its modules for its tests too (#2724)
- **kai**: a damaged memo entry is replaced by the next build (#2720)

### Changed

- **compiler**: split driver.kai into 14 modules (#2721)
- **kai**: a warm kai run asks the compiler nothing and reads no core source or runtime header (#2720)

## v0.142.0 (2026-10-12)

### BREAKING CHANGE

- `[from..to..step]` no longer parses. Write the first
two elements instead: `[from, from + step..to]`.

### Added

- **parse**: a stepped range is written `[first, second..last]` (#2718)

### Fixed

- **typer**: a fused pipe over a stepped range honours the sign of its step (#2718)

### Changed

- **compiler**: a core function the program cannot name is emptied before the front end walks it (#2719)

## v0.141.0 (2026-10-12)

### BREAKING CHANGE

- a file that reads Decimal or writes a d literal without importing decimal no longer compiles; add import decimal.

### Fixed

- **typer**: Decimal takes an import like BigInt, and a suffix without its import says which one (#2717)

### Changed

- **resolve**: the walkers dispatch to one function per node shape (#2715)
- **desugar**: the call rules of the cell, nursery and spread walkers are named functions (#2714)
- **protos**: impl validation and impl lookup read as one step per function (#2713)
- **monomorph**: the leak walker, type equality and bound check share small helpers (#2711)

## v0.140.3 (2026-10-11)

### Fixed

- **imports**: an import a derive's expansion needs is not reported as unused (#2706)
- **runtime**: a cancel wakes a fiber parked in Actor.receive (#2703)
- **effects**: an effect with no operations can be handled, and an effect alias takes parameterised labels (#2702)

### Changed

- **lex**: keywords and punctuation read as one case per function (#2710)
- **compiler**: patterns and the unbox passes find a constructor's row by its id (#2709)
- **perceus**: the read-role predicates share their tests (#2708)
- **compiler**: a typecheck-only run cuts the core like a build does (#2704)
- **compiler**: per-function lookups go through an id index (#2707)
- **modules**: the qualified-name rule of rqc_kind is its own functions (#2705)
- **unbox**: decide_mode_aware reads as one function per node shape (#2701)
- **compiler**: delete 228 unreachable declarations (#2699)
- **compiler**: split desugar.kai into 22 modules (#2692)
- **compiler**: split perceus.kai into 23 modules (#2692)
- **compiler**: split emit_native_ops.kai into 8 modules (#2692)
- **compiler**: split lex.kai into 7 modules (#2692)
- **compiler**: split unbox.kai into 5 modules (#2692)
- **compiler**: split resolve.kai into 7 modules (#2692)
- **compiler**: split modules.kai into 11 modules (#2692)
- **compiler**: split monomorph.kai into 14 modules (#2692)
- **compiler**: split protos.kai into 27 modules (#2692)

## v0.140.2 (2026-10-11)

### Changed

- **compiler**: each module's qualifier table is built once per program (#2695)
- **compiler**: a module's scope context is built once, not per declaration (#2694)
- **compiler**: the unused-import scan looks a word up in a name index (#2693)

## v0.140.1 (2026-10-11)

### Fixed

- **typer**: a constructor claim and a type's habitant slots are keyed by the type's declaration
- **typer**: the expected type reaches a record head wherever it is in hand
- **typer**: a stored refinement predicate holds identities, and is compared by them
- **typer**: Decimal is read without an import again (#2687)
- **perceus**: a moved arm binder passed to an unboxed parameter is released after the call (#2689)
- **kir**: a handler alias, a clause capture and the Ffi slot are found by id (#2688)

### Changed

- **compiler**: no decision by a name's text after the resolver; names gate final in tier0 (#2690)
- **typer**: a constructor claim's site is a value of its own

## v0.140.0 (2026-10-10)

### BREAKING CHANGE

- names that resolved only by spelling now resolve by id or are rejected.
- A type that nothing declares is an error (`type E = X` is an alias, and its target must exist).
- A bare name exported by two imports at the same rung is an ambiguity error.
- A `derive` of a non-core protocol is chosen structurally, by the protocol's operations.
- `Decimal` currently needs `import decimal`; this is being reverted.

### Changed

- **compiler**: identity by declaration id only, names confined to the resolver and diagnostics (#2682)

## v0.139.7 (2026-10-10)

### Fixed

- **closure_spec**: keep a pasted closure's names on their binders (#2679)
- **parse**: an `if` with no `else` ends at its closing brace (#2678)
- **perceus**: a holder releases its reference before the write that replaces it (#2676)
- **perceus**: keep a container unique across a lend that ends before its write (#2672)
- **perceus**: fused Vec accesses release what they own (#2673)

### Changed

- **perceus**: a flat arm takes its scrutinee apart (#2681)
- **perceus**: look up a callee's borrowed slots only for a call that takes the binder (#2675)
- **native**: link LLVM 22 (#2671)

## v0.139.6 (2026-10-10)

### Changed

- **native**: move Int and Real Vec payloads as bare words (#2670)

## v0.139.5 (2026-10-09)

## v0.139.4 (2026-10-09)

### Fixed

- **typer**: a package type named like a core declaration is one type (#2668)

## v0.139.3 (2026-10-09)

### Fixed

- **resolve**: a file with only test blocks sees its own imports (#2662)
- **emit**: compound == calls a record field type's Eq (#2663)
- **typer**: a priv field cannot be destructured outside its module (#2664)
- **perceus**: a modulo-cons step releases a param a resolved callee borrows (#2661)
- **native**: landing pads release the operand values in flight (#2659)
- **typer**: core types carry stable ids (#2660)
- **perceus**: a runtime-dispatched impl's params are not inferred borrowed (#2657)
- **resolve**: an import makes names visible only in the file that writes it (#2654)
- **native**: key unwind sites by node identity (#2653)

### Changed

- **emit**: direct calls keep an impl's inferred borrows (#2658)
- **resolve**: gather homonyms once and only when a use can be hidden (#2655)

## v0.139.2 (2026-10-09)

### Fixed

- **native**: bind each handler-state alias to its own register (#2652)
- **build**: declare the compiler's libLLVM shim in its [native] table (#2650)
- **compiler**: import holes find a pub fn under any attribute wrapper (#2648)
- **perceus**: settle the inner cells a native flat reuse rebuild drops (#2645)
- **emit**: bind and settle every inner cell a C variant reuse arm deconstructs (#2644)
- **effects**: key an effect instance by the declarations its type arguments name (#2639)
- **compiler**: written type names carry the declaration they denote (#2636)

### Changed

- **typer**: index records and type homes by name (#2649)
- **compiler**: one shared Decl mapper through the annotation wrappers (#2647)
- **effects**: read a clause's scalar arguments and state raw in its arithmetic (#2643)
- **effects**: dispatch a perform on one fiber read, inline on native (#2642)
- **unbox**: give effectful functions raw scalar signatures (#2638)
- **compiler**: a promoted var cell's intrinsic carries its binder, not its name (#2640)

## v0.139.1 (2026-10-08)

### Changed

- **runtime**: count RC traffic only in a traced run (#2637)

## v0.139.0 (2026-10-08)

### BREAKING CHANGE

- tuple sugar `(a, b)` and its patterns always mean the
core tuple type; a file that declares its own `Pair` and passes it where
tuple sugar is expected must annotate explicitly or drop its declaration.

### Added

- **effects**: stateful segment handles, k(v, s) (#2634)
- **effects**: effectful segment bodies, Cont[T, S, e] (#2633)

### Fixed

- **runtime**: reach scheduler state through the running fiber's worker (#2631)
- **compiler**: tuple sugar and a qualified type name the core declaration beside a root homonym (#2628)

### Changed

- **native**: resolve runtime helpers from the owner instead of re-codegenning them per partition (#2635)
- **runtime**: compile the runtime owner at -O2, gated on its thread-locals (#2632)
- **compiler**: decide TyCon readers by identity (#2630)

## v0.138.0 (2026-10-08)

### BREAKING CHANGE

- a file that imports a module exporting `map`, `filter`,
`each` or `reduce` and calls that name bare now calls the module's
function. Write the pipe (`xs | f`) or the qualified call (`list.map`)
to reach the list builtin. examples/stdlib/jwt_encoder.kai moves to
pipes.

### Added

- **stdlib**: add gen, pull generators on the Yield effect (#2627)

### Fixed

- **resolve**: an imported function outranks a builtin of the same name (#2624)
- **emit**: a specialised higher-order call keeps its callee's effects (#2622)
- **resolve**: a selective import shadows a builtin of the same name (#2622)
- **compiler**: report a qualified read of a missing export once, as a diagnostic (#2623)
- **compiler**: report the typer's remaining printed errors and the op/name collision reports in --diags-json (#2621)
- **compiler**: report module-loading errors as positioned diagnostics (#2619)
- **perceus**: an arm-top reuse arm owns its nested binders on native (#2618)
- **compiler**: report resolver, duplicate-decl and FFI-layout errors in --diags-json (#2617)

### Changed

- **compiler**: give TyName a home slot (#2626)

## v0.137.0 (2026-10-08)

### BREAKING CHANGE

- an op that two declared instances of one effect could both
serve, with nothing pinning which, is now a compile error instead of
dispatching to whichever handler is innermost.

### Added

- **effects**: lower segment handles on the native backend (#2616)
- **effects**: run a handle that keeps its continuation on a stack segment (#2610)
- **runtime**: add stack segments with one-shot continuations (#2595)
- **runtime**: add the stack-segment switch primitive (#2593)

### Fixed

- **compiler**: report effect-alias and doc-strip errors in --diags-json (#2615)
- **perceus**: a reuse rebuild in a TRMC fn is a cctx step (#2614)
- **compiler**: collect derive and spawn-boundary errors as diagnostics (#2613)
- **effects**: dispatch each op to the handler of the instance it was typed at (#2603)
- **typer**: collect the typer's printed errors as diagnostics (#2612)
- **runtime**: build data-derived strings without interning them (#2609)
- **perceus**: release a region's value after copying it out (#2607)
- **perceus**: keep a reuse arm's moved children out of its registered cell (#2602)
- **native**: dispatch a protocol op without allocating its names (#2606)
- **fmt**: keep layout search linear in nesting depth (#2604)
- **emit**: bound the C nesting of nested matches, blocks, lists and tuples (#2598)
- **native**: bind a raw block's value raw in a `let` (#2601)
- **perceus**: release a builtin passed by value to a borrowed parameter (#2599)
- **effects**: release operands and pattern binders an abandon jumps over (#2596)
- **compiler**: loop a TRMC function's bare self-call instead of recursing (#2594)

### Changed

- **kai**: key kai test's per-file checks on imported modules' interfaces (#2608)
- **runtime**: enter handles with _setjmp, not the mask-saving setjmp (#2600)
- **stdlib**: search string.index_of through a core-declared builtin (#2597)

## v0.136.0 (2026-10-08)

### BREAKING CHANGE

- code after a non-tail resume now runs once the handled
body is done and sees the handle's result, so a clause that relied on
resume returning its argument changes output; a second resume on one
path, and the shapes above, are compile errors.
- a function that applies a row-polymorphic function out
of a sum or record must declare that row variable, and a function with
a declared open row must also declare every concrete effect its body
performs.
- a handler clause that fixes an op's own type parameter
or lets it escape, and a body performing ops of one effect instance at
two different types, are now compile errors; a `send` clause sees the
message as its own type parameter.

### Added

- **compiler**: declare a core builtin in core with extern "kai" (#2589)
- **stdlib**: give Actor.send its own message type, closing three typer soundness holes on the way (#2585)

### Fixed

- **native**: end a body whose only exit is a self tail call in unreachable (#2592)
- **compiler**: keep shadowed var cells and handler-clause cell reads on their own slots (#2591)
- **emit**: emit a call's arguments once (#2590)
- **effects**: run the rest of the body on a non-tail resume (#2586)
- **typer**: a row variable the body performs must appear in the declared row (#2584)
- **emit**: bound the C nesting of deep call, operator and pipe chains (#2587)

## v0.135.0 (2026-10-07)

### BREAKING CHANGE

- a function that applies a field of `Hook[E]` must now
declare `E` in its row. `fn go(h: Hook[Stdout]) : Unit = h.run(1)`
compiled before because the field looked pure; it now reports
`effect not handled: Stdout`, as the sum-typed equivalent does.
- an op clause's value is checked against the handle's
type, so a clause that abandons with a value of another type no longer
compiles; and the return clause no longer runs on a value a clause
abandons with.
- an imported module whose pub fn bounds a type parameter
by a protocol it does not export now fails to compile; mark the protocol
`pub`.

### Fixed

- **native**: keep a call that can unwind from reading a landing pad at its site (#2583)
- **typer**: a record's function-typed field binds the record's row-kind parameter (#2579)
- **typer**: an op clause yields the handle's type and an abandon bypasses return (#2577)
- **perceus**: pay the last KIR linearity violations (#2566)
- **cli**: decide file vs package by what a path is on disk (#2572)
- **holes**: split hole candidates by the effect row available at the hole (#2569)
- **lint**: count check, test and bench bodies as dead_code_unused_priv uses (#2568)
- **compiler**: fuse a mutual tail-call group whatever forms its bodies hold (#2565)
- **compiler**: reject a private protocol in an imported module's pub fn bound (#2556)
- **compiler**: an effect spelled like a core type names the effect (#2562)
- **perceus**: release a handle's return binder (#2561)

### Changed

- **compiler**: derive the core builtins from one table (#2580)
- **native**: drop unreached runtime bodies before the O2 pipeline (#2582)
- **native**: resolve a direct call's callee through a symbol index, not a list scan (#2581)
- **compiler**: a cell perform carries the core State/Reader id (#2573)
- **compiler**: a specialised callee is always its spec's identity (#2567)
- **compiler**: a var read only through an interpolation stays a stack slot (#2560)
- **perceus**: stop re-walking a call's arguments per call level (#2559)

## v0.134.0 (2026-10-07)

### BREAKING CHANGE

- implicit narrowing of a refinement inside a generic type
(`[Int]` to `[Pos]`, `Option[Int]` to `Option[Pos]`, ...) is a compile
error, as is widening through an invariant type (`Array[Pos]` to
`Array[Int]`) or passing a function whose parameter is narrower than the
expected one.
- a value stored into a refined record field, constructor
payload, list element or var is now checked; a refuting literal fails to
compile and any other unproven value panics at runtime.
- a generic fn whose body only typechecked by fixing a
declared type parameter to a concrete type is rejected. Bound the
parameter with the protocol the body needs, or make it concrete.
- `Numeric` no longer declares `add` or `mul`. An
`impl Numeric for X` that defines them is rejected; move them to
`impl Add for X` and `impl Mul for X`, and bound generic code that adds
or multiplies with `+ Add` / `+ Mul` beside `Numeric`.

### Fixed

- **native**: declare every runtime entry with its C prototype (#2554)
- **typer**: no implicit narrowing of a refinement inside a generic type (#2553)
- **compiler**: keep lifted closures and fused stage calls distinct per site (#2549)
- **perceus**: release a boxed binder whose last read copies its payload out (#2550)
- **compiler**: decide every callee after the resolver by identity (#2548)
- **compiler**: stop renaming a fused member's parameter where a local shadows it (#2547)
- **compiler**: check a value wherever it flows into a refined type (#2546)
- **typer**: keep a declared type parameter rigid inside its body (#2544)
- **perceus**: release what a function owns when `!` returns early (#2543)
- **compiler**: fuse a mutual tail-call group whose members take different parameters (#2541)
- **protocols**: let a generic binop reach its operator protocol once its operand is concrete (#2537)
- **stdlib**: declare a ring's `add` and `mul` once, in the operator protocols (#2534)

### Changed

- **compiler**: find an interpolation opener without allocating per byte (#2555)
- **compiler**: look a function up by its C symbol through an index (#2552)
- **perceus**: decide every binder's last-use move in one walk of the body (#2542)
- **perceus**: answer per-name read questions from an index built once per function (#2535)

## v0.133.0 (2026-10-06)

### BREAKING CHANGE

- a piped call now counts the piped value when it picks
the binding. In a file that declares or sees a protocol operation of
the call's name and arity, `xs |> foldl(0, f)` over a list reached
`list.foldl` only because the old rename miscounted the arguments; it
now reaches the protocol operation, as `foldl(xs, 0, f)` always did.
Qualify the call (`xs |> list.foldl(0, f)`) to keep the list fold.
- a bare function name that two core modules export
(`length`, `reverse`, `is_empty`, ...) is now rejected in value position
(`let f = length`, `list.map(xs, is_empty)`), as it already was when
called. The error replaces a silent miscompile: such a reference
type-checked as one module's function and ran the other's
(`list.map(["", "c"], is_empty)` printed `[false, false]`). Migration:
qualify it (`string.is_empty`, `list.length`).

### Fixed

- **emit**: release the Option or Result box that `!` unwraps (#2533)
- **cspec**: give each pasted copy of a variable argument its own read (#2532)
- **resolve**: resolve a bare call on the ladder by its arity, protocol operations included (#2530)
- **perceus**: release a binder on the branch of a self-call argument that does not move it (#2529)
- **cspec**: give a pasted closure's inner lambdas an identity per call site (#2528)
- **compiler**: loop a self tail call in a function with a parameter it never reads (#2527)
- **kir**: keep a block's value and a dead closure alias apart from reused register names (#2525)
- **resolve**: stamp local binders so no pass re-dispatches them by spelling (#2523)
- **perceus**: release a frame's references when a trap unwinds through it (#2516)

### Changed

- **runtime**: keep every freed variant block on an uncapped per-arity free list (#2524)
- **native**: keep the allocating slot re-box out of kaix_variant_arg (#2522)
- **runtime**: count RC events in a plain global while the process has one thread (#2520)
- **typer**: leave a lambda's type unapplied until finalise (#2518)

## v0.132.0 (2026-10-06)

### BREAKING CHANGE

- a call of a handler clause's continuation from a lambda
inside that clause is now a compile error. The docs admit the shape, but
it never compiled to a working program on either backend.
- `impl P for Int` (or any builtin: Real, Bool, Char,
String, Unit, `[a]`, Option, Result) is now an error unless the module
declares P or the head of one of P's arguments. Migrate by wrapping the
builtin in a type of your own (`type Score = Score(Int)`) and
implementing the protocol for that, or by declaring the impl in the
protocol's module.

### Fixed

- **native**: allocate a call's evidence frame in the entry block (#2517)
- **emit**: free an arm-top reuse token a TRMC step cannot host (#2511)
- **emit**: decide a closure spec's self-calls by identity, not by name (#2510)
- **emit**: bind a variant pattern's nested slot binders in the C backend (#2509)
- **typer**: reject calling the continuation from inside a lambda (#2508)
- **typer**: identify a handler clause's continuation by position, not by the name resume (#2505)
- **lsp**: report kind, contract and protocol-coherence errors in --diags-json (#2506)
- **protocols**: drop the builtin-type orphan exemption (#2503)
- **perceus**: recognise a fn's calls of itself by identity, not by name (#2502)
- **runtime**: call a user Cancel clause through its own function type (#2501)
- **protocols**: enforce the orphan rule per module (#2499)
- **perceus**: release a fixed vec read through a parameter (#2500)

### Changed

- **typer**: resolve only the root at each level of the occurs check (#2513)
- **compiler**: index the module-to-file table diagnostics read by module (#2512)
- **compiler**: look up Perceus' borrow map through buckets (#2504)

## v0.131.0 (2026-10-05)

### BREAKING CHANGE

- the modules decimal_proto, decimal_big_proto,
rational_proto, math.bigint_proto and math.bigint_convert are removed.
Drop `import decimal_proto`, `import decimal_big_proto`,
`import rational_proto` and `import math.bigint_proto`: importing the
type's module (decimal, decimal_big, rational, math.bigint) now brings
its operators and Show/Eq/Ord impls. Replace `import math.bigint_convert`
with `import math.bigint` and `bigint_convert.f` with `bigint.f`
(to_string, from_string, divmod, div, op_div, rem).

### Fixed

- **protocols**: move protocol impls into their types' modules (#2496)
- **runtime**: give the monitor ref its own reference to the pid (#2492)
- **holes**: drop candidates that only re-enter the function or never return (#2495)
- **compiler**: register the reuse tags of the functions a program can run (#2494)
- **contracts**: judge a predicate's purity by its inferred effect row (#2493)
- **perceus**: count an assert's reads when inferring borrowed parameters (#2491)
- **kai**: print the compiler's diagnostics on a binary memo hit (#2490)
- **contracts**: print the offending argument on a native requires panic (#2489)
- **contracts**: print a violated predicate with the formatter's expression printer (#2488)
- **perceus**: release the references a non-local exit jumps over (#2483)
- **native**: key the cached core object by build mode (#2486)
- **fmt**: reprint char literals with their source spelling (#2481)
- **compiler**: reach every protocol that declares a called operation's name (#2485)

### Changed

- **runtime**: leave a trap and a failed test assertion through the unwinder (#2498)
- **compiler**: index a module's own imports by name in its qualifier table (#2497)
- **kai**: memoise kai run's binary like kai test's (#2487)
- **derive**: write and read BinSerialize primitive leaves in place (#2481)
- **compiler**: prune the core on a warm native core-object hit (#2482)
- **compiler**: name the core reachability pass by the core (#2485)
- **compiler**: type and emit only the core-prelude functions a build reaches (#2480)

## v0.130.0 (2026-10-05)

### BREAKING CHANGE

- kaic2 exits 2 on an option it does not know, and on an
option missing its value, where it used to ignore the first and exit 0
on the second. `kai test` forwards unrecognised flags to kaic2, so a
mistyped flag there now fails the run instead of vanishing.
- a match that relied on literals, guards or nested
patterns without a catch-all and did not cover every value no longer
compiles. Add the arm the diagnostic names, or a wildcard `_` arm. No
match in the compiler, the stdlib or the examples needed a change.

### Added

- **stdlib**: derive Eq and Hash through tuples (#2466)
- **lsp**: --diags-json reports what kai build rejects with (#2460)

### Fixed

- **runtime**: resolve links and monitors through the fiber behind a pid (#2457)
- **emit**: fold only a self-call that passes the functional param into a closure spec (#2434)
- **emit**: box a raw binder's boxed read by the read's type (#2449)
- **emit**: specialise a closure argument only where its param is visible (#2435)
- **mutate**: name a site's module by its path in the package (#2174)
- **runtime**: build the leak-site tracer on its own flag (#2431)
- **runtime**: declare the RC ledger's reuse-token counters once per program (#2431)
- **cli**: kaic2 rejects an unknown option and exits 2 on a malformed command line (#2372)
- **typer**: reject a match whose literals, guards or nested patterns leave a value uncovered (#2454)
- **perceus**: leave a binder its own guard reads to the guard (#2455)
- **kir**: test every sub-pattern of a native match arm and panic on a miss (#2452)
- **runtime**: report a monitor on an actor that has already ended (#2453)
- **runtime**: free a structure of any depth in bounded stack (#2451)
- **runtime**: release a cancelled fiber's spawn closure (#2451)
- **runtime**: settle fibers that never started before the RC ledger reports (#2451)
- **runtime**: release the thunk spawn_actor_fiber hands to its fiber (#2451)
- **runtime**: free a Pid box when its last handle drops (#2451)

### Changed

- **compiler**: declare the core calls inserted after resolution in one place (#2476)
- **compiler**: read name bytes without building an Option[Char] in hot string helpers (#2474)
- **typer**: look up union variant claims through a name index (#2470)
- **lexer**: read source bytes as Ints and move the cursor once per token (#2469)
- **typer**: settle a match's coverage without the pattern matrix when its arms decide it (#2426)
- **compiler**: scan each block once for unused and inline-released lets (#2372)
- **test**: keep kai test's binaries by every input their build reads (#2372)
- **compiler**: sort registered variants once and dedup by key (#2450)
- **parse**: parse binary operators with one precedence loop (#2450)
- **build**: link the boot one translation unit per module, in parallel (#2447)

## v0.129.0 (2026-10-04)

### BREAKING CHANGE

- an imported module's effect now shadows a core effect of
the same name for bare uses in the importing file; the core one is
reachable as `effects.<Name>` (or the core module that declares it). A
file that relied on a bare `Stdout`/`Log`/… meaning the builtin while
importing a homonym must qualify it.
- `kai typecheck` rejects a program declaring more than
60000 variant constructors, which it accepted before (a build of such a
program always panicked).
- two files that map to one home are now an error naming
both: a file whose name contains `__` beside a directory spelling the
same path (`a__b.kai` and `a/b.kai`), or a user `list.kai` beside
`local/list.kai`. Each compiled before only when one of the pair was
aliased. Rename one of the two files.
- a program that calls an imported bounded generic at a type
with no impl of the bound, previously accepted, is now rejected.
- a program that calls an imported bounded generic at a type
with no impl of the bound, previously accepted, is now rejected.
- a literal or constant argument that violates the
`requires` or a refined parameter of a module-qualified callee, or of a
method call resolved between homonymous modules, is now a compile error
instead of a run-time panic. No program in the repository changes
verdict.
- a method call whose name a root or directly imported fn
of the same arity declares now reaches that fn instead of the protocol
op's impl. Measured over the repository: one site changes, the
`cross_impl_vs_fn` fixture, which is now a negative. A method call at an
arity no op declares (`[3, 1, 2].max()`) now compiles as an ordinary
method call instead of failing against the dispatcher.
- test files that each build alone but cannot build together
now fail kai test with the shared build's error before any test runs, where
each used to pass on its own. The case is two files of one directory
declaring the same impl (or anything else the compiler rejects twice in one
unit); move what they share into a module both import. A build that imports
a module with a syntax error now fails even when nothing uses the module.
- a literal or constant argument that violates a
callee's `requires` or refined parameter through `|>`, the `_`
placeholder, an applied lambda or a named constant is now a compile
error instead of a run-time panic. The dump modes (`--dump-typed`,
`--dump-mono`, ...) and `--library-mode` no longer fail on a contract
violation; build, run, test, check and lint still do. No program in the
repository changes verdict.
- `kai typecheck` and `kaic2 --check` now reject programs
whose protocol bound fails at a concrete instantiation. `kai build`
already rejected every one of them.
- record literals that omit a declared field, name an
undeclared one, or repeat a field no longer compile.

### Added

- **typer**: send a method call on a protocol op where the prefix call goes (#2367)
- **cli**: build a directory's test files as one binary (#2366)
- **cli**: build kai test binaries in parallel with -j (#2356)

### Fixed

- **compiler**: a test block resolves names from the file that declares it (#2448)
- **effects**: resolve effect names on the one scope ladder and carry their ids on every row (#2409)
- **native**: give a shared nested rebuild's borrowed leaves their reference before the args run (#2443)
- **tco**: a resolved call to a non-member keeps its callee (#2397)
- **emit**: emit a function value by the id it carries (#2397)
- **resolve**: carry the id of the function a qualified call names (#2397)
- **compiler**: decode a string literal's escapes in one tail-recursive loop (#2410)
- **native**: size handler frames from the handler and move the constructor-capacity verdict to the front-end (#2421)
- **desugar**: test a range pattern at any depth of a match arm (#2418)
- **modules**: resolve a qualifier two imports bind by the member each exports (#2408)
- **modules**: home a module by the path it was imported through (#2394)
- **perceus**: release an owned param whose read lands in a borrowed slot (#2420)
- **emit**: pay a TRMC fn's exit drops in its base case (#2417)
- **perceus**: give handler clauses the lambda contract for their captures (#2399)
- **perceus**: release the op arguments a handler clause does not hand on (#2393)
- **resolve**: a call reaches the declaration it names, never a builtin spelled the same (#2415)
- **cache**: stop the dependency hash at an import cycle (#2412)
- **test**: keep kai test within its job count (#2414)
- **typecheck**: enforce protocol bounds of another module's pub fn (#2385)
- **perceus**: release a field read passed where the callee only borrows (#2404)
- **perceus**: pay a destructuring let's binders like an arm's (#2400)
- **runtime**: give the compiler's main a fixed stack at every thread count (#2388)
- **emit**: keep a let pattern's raw Int binders in scope after the let (#2389)
- **perceus**: decide a handler's state alias by the binder a read reaches, not its spelling (#2381)
- **ffi**: reject extern fn signatures naming non-foreign types at check time (#2386)
- **typer**: stamp nested and let constructor patterns from their slot's type (#2380)
- **compiler**: take a qualified fn value's arity from its own declaration (#2379)
- **parse**: bound expression nesting and import-chain depth with a diagnostic (#2376)
- **effects**: resolve a module's bare effect head through the scope ladder (#2373)
- **refinements**: check module-qualified and contested method calls against their contracts
- **typer**: stamp the picked declaration's id on a UFCS callee (#2362)
- **refinements**: check call-site contracts on the typed program
- **kir**: keep moved var-cell sets as registers and release handler state (#2360)
- **typer**: desugar the apply pipe into the call it spells (#2359)
- **typecheck**: run monomorphisation under --check so a bound violated at an instantiation is reported (#2361)
- **perceus**: align a piped call's argument slots with the callee's parameters (#2349)
- **native**: lay out every handler's ops in the effect's declaration order (#2345)
- **typer**: reject record literals with a missing, unknown, or duplicate field (#2344)
- **resolve**: stamp the performs and declarations of a home-spelled effect (#2339)
- **typer**: give declarations back their ids after a cache hit (#2337)
- **typer**: carry an effect's identity through a named instance (#2335)
- **typer**: carry an effect's identity through a capability passed as a value (#2334)
- **resolve**: settle an op written on a row alias to the effect that declares it (#2333)

### Changed

- **test**: memoise kai test's per-file checks by every input they read (#2448)
- **emit**: pass the caller's evidence frame through when the callee's is the same (#2406)
- **emit**: decide a modulo-cons slot's self-calls by expression positions (#2390)
- **runtime**: tell atomic and immortal refcounts apart by threshold (#2419)
- **compiler**: build the typer's per-program tables once and index type-home lookups (#2411)
- **compiler**: find tail-call groups with a linear SCC pass (#2402)
- **native**: optimise and emit module objects on worker threads (#2384)
- **scope**: look up contested value names through a name index (#2395)
- **typer**: build the constructor-payload table once per program, not per decl (#2403)
- **cache**: file each decl in its own module's typed bucket (#2401)
- **native**: register Perceus reuse targets so construction never interns them (#2398)
- **compiler**: index the tail-call graph and contested value table by name (#2391)
- **compiler**: gather literal escapes into a list and join once (#2392)
- **typer**: carry the effect's SymId on row labels (#2375)
- **compiler**: answer name-contest queries from a name index (#2387)
- **compiler**: index the evidence-frame table by emitted symbol (#2383)
- **compiler**: resolve each match arm's tag once in native lowering (#2378)
- **typecheck**: skip the call-site rewrite under --check (#2374)
- **compiler**: answer fn-name and signature lookups from the fn index (#2370)
- **perceus**: read the borrowing prims from the core registry (#2369)
- **perceus**: the tail-call rewrite reads the borrow set Perceus planned (#2365)
- **native**: share native-modular objects across a package's test files (#2363)
- **perceus**: carry the borrowed-param set into KIR as KParam.mode (#2358)
- **compiler**: build one symbol table and extend it across the front end (#2350)
- **resolve**: stamp a contested effect's id where its spelling is minted (#2347)
- **compiler**: derive SymId from home, class and name (#2346)
- **native**: find a perform's handler by effect id (#2338)

## v0.128.1 (2026-09-30)

### Fixed

- **lint**: lint a package with an entry as one unit (#2330)
- **emit**: resolve functions by identity instead of by name (#2328)

### Changed

- **runtime**: size the immortal-variant intern table to its working set (#2326)
- **resolve**: index the scope chain's outermost scope (#2323)

## v0.128.0 (2026-09-29)

### BREAKING CHANGE

- `effects` in --effects-json means the function's declared
effect row, no longer the operations its body performs directly.

### Added

- **stdlib**: start a child in its own process group and signal the whole group (#2318)

### Fixed

- **emit**: resolve a variant payload's enum layout from its declaring module (#2315)
- **compiler**: resolve a closure argument by its symbol, not its spelling
- **cli**: remove a plain file in remove_tree and report whether the path is gone
- **cache**: key a package's cache by the compiler that writes it (#2311)
- **compiler**: key an inner lambda's closure spec by its host decl (#2309)
- **emit**: key the os builtin constructors by their declaring module
- **typer**: a pipe stage's element type comes from the head's combinator
- **kir**: keep a catch-all binder alive past an owned scrutinee's drop
- **typer**: a function type's effect row tells two effect labels apart
- **typer**: binding the unresolved-row sentinel is a no-op, not a trap
- **driver**: list every flag the parser accepts in --help
- **region**: the pinned-region gate sees a direct effect-op call
- **infer**: --dump-last-use sees reads inside loop bodies
- **region**: find region markers in every expression position
- **refinements**: check call-site refinements inside loop bodies
- **protos**: compare function types structurally in impl coherence
- **region**: the pinned-region gate sees through loop bodies
- **lint**: effect and idiom lints walk every expression position
- **typer**: one renderer for surface types, rows and units
- **lint**: lint a package module by module even when it has an entry
- **mutate**: a module without sites lists nothing and counts no mutant
- **typer**: report each function's effect row in --effects-json
- **lint**: expression lints walk every expression position
- **doc**: render the effect row of function types in signatures
- **typer**: scope the JSON reports to what the user wrote and can reach
- **fmt**: keep a const's trailing comment on its line
- **lint**: dead_code_unused_priv walks every expression position
- **kir**: a destructuring let owns its value
- **perceus**: pay a binder on every path that skips its last read
- **compiler**: bind a read `_`-prefixed pattern binder like any other
- **runtime**: honour KAI_TRACE_RC_RUNS at every thread count
- **typer**: bind a Vec slice's start once
- **unbox**: read a home-spelled ctor's Int slots in the native raw predicate
- **kir**: plan a cons reuse without a list pattern nested in a variant slot
- **perceus**: a reuse arm releases the slots its rebuild does not take
- **effects**: a handle wins over the caller's evidence for its own effect (#2254)
- **typer**: walk an indexed collection once
- **kir**: take a reuse rebuild's home from its ctor, not the reuse wrapper
- **emit**: resolve reuse and TRMC rebuild ctors by their type's home
- **typer**: reject a handler that leaves an op without a clause (#2249)
- **perceus**: decide capability params by the declaration they name
- **resolve**: walk root-file bodies from the root home
- **perceus**: dup a borrowed binder read into any position that owns it
- **emit**: key runtime impl rows and variant heads by declaration
- **kir**: lower an Int slot's value raw at TRMC steps and reuse rebuilds
- **perceus**: a list spread consumes its operand like a ctor slot
- **emit**: release the ledger at a TRMC step, as the tcrec goto does
- **perceus**: pay a binder read at most once per path on the paths that skip it
- **native**: a binder projected out of a record field owns its reference
- **native**: take no shared-donor reference for a borrowed read in a reuse rebuild
- **perceus**: release a literal passed straight into a borrowed slot
- **perceus**: release a borrowed parameter's borrow-only arm binders on entry
- **perceus**: release a block tail's borrow-only arm binders after its value
- **emit**: an enclosing `state` read only inside handler clauses is a live, captured binding
- **emit**: resolve a handler or lambda nested in an op clause on the C backend
- **kir**: lower each if branch from the ledger its condition left
- **kir**: lower String `++` to the consuming concat
- **emit**: release the boxed literal a literal pattern compares against
- **perceus**: release an arm binder lent to a borrowed slot at the goto
- **protos**: key protocol impls by the identity of their target type (#2223)
- **perceus**: release a borrow-last arm binder across TRMC steps and gotos (#2218)
- **typer**: keep a discarded index probe's type variables out of the re-walk (#2207)
- **resolve**: a `var` reads its own cell under an enclosing `state` binding (#2206)
- **fmt**: keep the parentheses that bind an effect row outside an arrow type (#2202)

### Changed

- **fnreg**: scan binder uses with an accumulator over the position table
- **compiler**: keep SymIds through unbox, Perceus and KPerform
- **typer**: carry the declaration's SymId in TyCon (#2216)

## v0.127.0 (2026-09-27)

### Added

- **stdlib**: add net.unix, Unix-domain stream sockets (#2197)

### Fixed

- **emit**: evaluate multi-operand forms left to right in the C backend (#2194)
- **build**: follow scripts in the bin/kai prerequisite audit (#2198)
- **resolve**: warn about a shadowed handler alias only when a clause reads it (#2192)
- **typer**: keep effect rows across |> calls and function-typed record fields (#2191)

## v0.126.0 (2026-09-26)

### Added

- **cli**: honour every flag kai accepts; expose KAI_KAIC2 and --strict-holes (#2185)
- **mutate**: --list --json emits the site catalogue; --apply prints one mutant (#2176)

### Fixed

- **perceus**: one read table keyed by binder identity (#2169)
- **typer**: keep Mutable when a caller's cell crosses an abstraction; derive reports tuple reach (#2168)
- **mutate**: type-check mutants with the package's search paths (#2162)
- **runtime**: park write_stdin on pipe readiness instead of blocking the thread (#2163)
- **kir**: keep a swept closure's captures alive through a beta-reduced body (#2153)
- **perceus**: release a single-read binder on the alternatives that skip its read (#2152)
- **runtime**: borrow a closure's capture read on the native backend (#2148)
- **perceus**: release a single-use scalar binder moved into a raw slot (#2139)
- **emit**: release owned boxed scalars at the box→raw border (#2135)
- **runtime**: bound the immortal-variant intern table (#2134)

### Changed

- **cache**: hash cache bytes and write tag bytes in the runtime (#2130)
- **cache**: derive the KAB2 codec from the AST and typed-artifact types (#2119)
- **stdlib**: move BinSerialize and string.from_bytes onto the block builtins (#2127)

## v0.125.0 (2026-09-25)

### Added

- **runtime**: add Array[Byte] block builtins (#2126)

### Changed

- **runtime**: serve every Byte from a static immortal cell table (#2124)
- **runtime**: park idle M:N workers instead of polling (#2115)
- **derive**: encode recursive BinSerialize values in linear time (#2113)
- **stdlib**: encode derived BinSerialize lists in linear time (#2111)

## v0.124.1 (2026-09-24)

### Fixed

- **emit**: let a kaic2-built compiler emit native code (#2106)

## v0.124.0 (2026-09-23)

### Added

- **stdlib**: capture a child's stderr in os/process (#2090)

### Fixed

- **runtime**: a send to an ended mailbox is a no-op, not an abort (#2097)
- **perceus**: release a closure-captured arm binder after the self-tail args (#2098)
- **perceus**: resolve a bare callee's borrow convention per calling module (#2099)
- **perceus**: release a never-read block-let bound to an alias (#2091)
- **resolve**: take the unused-import verdict over the whole unit (#2088)

### Changed

- **perceus**: one source for the birth-ref payer decision (#2100)
- **typer**: stamp TyCon home from the caller's view at every construction site (#2094)

## v0.123.0 (2026-09-23)

### Added

- **cli**: kai is a binary; delete the bin/kai shell script (#2082)
- **cli**: move the source-tool verbs and --version into the kai binary (#2080)
- **cli**: move the package verbs into the kai binary (#2079)
- **cli**: ship kai upgrade as the kai-upgrade plugin (#2078)

### Fixed

- **runtime**: park read_stdout on pipe readiness instead of blocking the thread (#2085)
- **perceus**: release a never-read owned param once, not again per arm (#2084)

## v0.122.0 (2026-09-22)

### Added

- **cli**: move kai test, bench, check and typecheck into the kai binary (#2076)
- **cli**: move kai build and kai run into the kai binary (#2075)
- **cli**: add kai env and dispatch unknown verbs to kai-<verb> plugins (#2073)
- **stdlib**: decode TOML floats and locate a failed decode (#2068)
- **native**: run check blocks on the native backend (#2064)

### Fixed

- **stdlib**: give args.program_name a spelling that reaches the builtin (#2074)
- **kir**: a core builtin named as a pipe's function lowers on both backends (#2071)
- **typer**: resolve a contested bare call once the argument's type is known (#2072)
- **emit**: a user fn beats the core builtin it is spelled like (#2069)
- **test**: an --only that matched no block exits 1 without --json too (#2063)
- **kir**: scope a match-arm binder's shadow rename to its arm (#2057)

### Changed

- **emit**: drop native fns nothing reaches before LLVM sees them (#2065)

## v0.121.0 (2026-09-22)

### Added

- **parse**: a leading bar declares a single-member sum (#2049)
- **test**: machine-readable results and test selection for kai test (#2043)

### Fixed

- **emit**: a lambda captures a match-arm binder that shadows a global (#2048)
- **perceus**: count a binder read through the operand of `!` as a use (#2039)
- **stage1**: a lambda captures a local that shadows a global name (#2047)
- **protos**: accept a derived field typed by the type's own parameter (#2045)
- **emit**: dup the register a shadowed match binder actually bound (#2044)
- **emit**: negate a raw Bool logically, not bitwise (#2042)
- **protos**: give a derived impl over a generic type its type parameters (#2041)
- **emit**: a root pub fn shadows a same-name core fn under its own name, not stdlib's (#2033)

## v0.120.0 (2026-09-21)

### Added

- **mutate**: emit full site data in --mutate-list-json (#2025)

### Fixed

- **typer**: resolve a record field's constructor from the field's type (#2030)
- **emit**: install default handlers in test, bench and check entries (#2026)
- **emit**: compare raw Bool and Char operands with icmp, not the Real family (#2029)
- **typer**: reject a spawned thunk that captures mutable state (#2024)

## v0.119.2 (2026-09-21)

### Fixed

- **fmt**: stop a dropped last file from failing the package run (#2017)
- **runtime**: reject numeric parses that overflow instead of saturating (#2015)
- **rc-budget**: give each backend its own baseline
- **kir**: lower a mark read in value position (#2009)
- **stdlib**: strip credentials on cross-origin HTTP redirects (#2005)
- **fmt**: parenthesise a pipe an arrow lambda's body heads (#2006)
- **compiler**: carry a declaration's identity through the passes that rewrite its body (#2001)

### Changed

- **compiler**: give four more synthetic markers their own constructor (#2010)
- **compiler**: give each of EVar's three uses its own constructor (#2008)
- **compiler**: specialise by identity, and pin where a bare reference may still be minted (#2004)
- **compiler**: give a nominal type and a synthesised reference one place to be built (#2003)
- **compiler**: confine the respelling and measure what blocks its retirement (#1994) (#2002)

## v0.119.1 (2026-09-18)

### Fixed

- **monomorph**: a local shadowing a generic no longer steals its self-call retarget (#2000)
- **compiler**: one symbol table, and identities that survive the passes (#1993)
- **typer**: reject `_` as an expression (#1998)
- **stdlib**: cover core text contracts and correct Unicode casing (#1997)
- **monomorph**: resolve a root generic homonymous with a core generic (#1992)

## v0.119.0 (2026-09-14)

### BREAKING CHANGE

- `string.slice` takes codepoint indices instead of byte
offsets. ASCII call sites are unaffected (one codepoint is one byte).
A caller that fed `string.index_of` into `string.slice` moves to
`string.byte_slice` (keeping byte offsets) or `string.char_index_of`
(moving to codepoints).

### Added

- **stdlib**: trap SIGWINCH through the Signal effect (#1989)
- **stdlib**: index string.slice by codepoint, add byte_slice and the boundary primitives (#1985)

### Fixed

- **cli**: typecheck and lint a package that has no entry point (#1990)
- **typer**: attribute a typer diagnostic to the file declaring the decl (#1988)
- **mutate**: parenthesise the condition the negate operator inverts (#1986)
- **tco**: give mutual tail calls constant stack on both backends (#1984)
- **runtime**: let a nursery's re-raise reach a user Cancel handler (#1980)

## v0.118.0 (2026-09-12)

### BREAKING CHANGE

- `string.bytes(s)` returns `[Byte]` instead of
`[Char]`. Callers that consumed the elements as `Char` convert with
`byte_to_int` (or `int_to_char(byte_to_int(b))` where a `Char` is
genuinely wanted); callers that fed the result to `string.from_chars`
were double-encoding and want `string.from_bytes`.

### Added

- **stdlib**: give string.bytes the Byte element type (#1978) (#1979)

### Fixed

- **compiler**: rotate the EFn table for lambda and clause bodies (#1974)
- **native**: restore the Default codegen level on every build profile (#1967)
- **typecheck**: match kai build's exit code and file naming (#1972) (#1976)
- **mutate**: count an uncompilable mutant as compile-fail, not a kill (#1975)

## v0.117.0 (2026-09-11)

### BREAKING CHANGE

- a spawned thunk carrying an unhandled user effect no
longer compiles; the handler moves inside the spawned body.

### Added

- **typer**: settle a spawned fiber's effects at compile time (#1960)

### Fixed

- **emit**: release the Real a TRMC reuse step's elided slot store owned (#1963)
- **kir**: lower a raw-return call's result at its declared slot (#1962)
- **fmt**: keep a comment that closes a block body inside the block (#1958)
- **perceus**: a self-tail-call's borrowed arg takes the goto drop (#1902) (#1951)
- **typer**: check a contested bare type in the file that wrote it (#1948)

### Changed

- **compiler**: index the shadow set and accumulate reversed at five superlinear sites (#1959)
- **typer**: make the home-module partition linear in its decls (#1956)

## v0.116.0 (2026-09-08)

### Added

- **mutate**: kai mutate — ask the corpus whether it would notice a deliberate break (#1939) (#1943)

### Fixed

- **typer**: reserve the primitive type names at the user's declaration (#1947)
- **parse**: a union member may be a qualified type (#1946)
- **compiler**: a signature's own type parameter outranks an imported name (#1945)
- **typer**: a contested bare type is the error a contested constant is (#1897) (#1940)
- **fmt**: a unit literal is atomic by its interior, not never (#1930) (#1937)

### Changed

- **compiler**: selective-import picks belong to the name report, not the type scope (#1897) (#1941)

## v0.115.0 (2026-09-05)

### Added

- **compiler**: protocol scoping goes through the chain; proto_scope.kai deleted (#1897) (#1923)

### Fixed

- **cache**: a bare call's ESym decodes, so its module hits the typed cut (#1922) (#1933)
- **fmt**: a type body and a contract run consult the width; block blanks survive (#1932)
- **compiler**: a contested callee is spelled by its home, not by name (#1897) (#1931)
- **emit**: a raw-declared let binder resolves raw in every later read (#1924) (#1926)

### Changed

- **compiler**: the resolver's chosen home spells a contested call, so bare_pick goes (#1897) (#1936)

## v0.114.0 (2026-09-04)

### Added

- **compiler**: the scope chain resolves every name class it can reach (#1897) (#1921)
- **compiler**: a real symbol table — nested scopes with identity, consumed by the passes that used to re-derive it (#1897) (#1919)
- **compiler**: the symbol table resolves the program, and ESym carries identity through the AST (#1897 part B) (#1917)
- **compiler**: a module is a symbol and an owner is a SymId (#1897 Step 1) (#1914)
- **stage1**: resolve imports in kaic1 and retire the source bundle (#1897 Step 0) (#1913)
- **resolve**: keep the resolution instead of discarding it (#1903)
- **compiler**: give the compiler a symbol table keyed by SymId (#1901)
- **compiler**: give PVariantRecord a home slot so qualified record-variant patterns validate (#1892)
- **pkg**: install the shell completions a package declares (#1886)

### Fixed

- **typer**: a bare value name resolves against what its module imports, not global registration order (#1897) (#1916)
- **typer**: a bare name two modules both export is an error, not a pick by registration order (#1915)
- **ci**: make the differential quality gate actually run, and grade correctly (#1911)
- **runtime**: restore the caller scope so leak attribution stops billing leaves (#1906)
- **perceus**: move block-let binders at their last use (#1905)
- **ci**: stop the native self-host gate from rebuilding the compiler it was handed (#1899)
- **resolve**: close the five namespace-collision breaks in the red-team report (#1800) (#1893)
- **driver**: name the user's source in native diagnostics, not the cache copy (#1881) (#1894)
- **derive,resolve**: give each synthesised Json lambda its own column, and let a selective import decide a contested type (#1890)
- **resolve**: reject extern "C" fn declarations that bind one C symbol to conflicting signatures (#1800) (#1885)
- **resolve**: small namespace surfaces — qualified effect rows, single ctor diagnostic, variant-record qualifier guardrail (#1880)
- **driver,runtime**: surface diagnostics a successful build swallowed, and stop the --debug panic trace from crashing on macOS (#1882)
- **resolve**: decide the qualifier's name table before resolving a qualified name (#1877)
- **typer**: respell contested type/effect names inside string interpolations (#1871)
- **perceus**: keep clause-body k binders from clobbering the native continuation register (#1865)
- **typer,diag**: mismatch notes render contested types as mod.T (#1800) (#1863)
- **fmt**: keep adjacent imports in one block and make package-form fmt cover the whole package (#1850, #1849) (#1862)
- **resolve,modules**: module-scope transparent type aliases (#1858) (#1860)
- **resolve,modules**: nominal type identity by home and module identity vs. the core (#1800 structural keys) (#1848)
- **typer,evidence,resolve**: written decimal scale, live-effect fixtures + backed-sibling hedge, unused-import warning (#1800 decision package) (#1846)
- **resolve**: effect identity by home, classifier ambiguity as error, habitants by visible module (#1800 modular parity pt.2) (#1845)

### Changed

- **lex**: retire the unreachable unit keyword token (#1920)
- **compiler**: index the four hottest linear scans in the front end (#1912)
- **typer**: split the dumps, collision checks and use-scan out of infer.kai (#1910)
- **typer**: split the JSON reports and unit validation out of infer.kai (#1909)
- **native**: stop two per-call rebuilds from allocating into the peak (#1908)
- **typer**: index variant lookup by return tycon (#1907)
- **compiler**: stop three quadratic accumulators from allocating 393M cons cells (#1904)
- **typer**: stop apply_ty rebuilding types the substitution never touched (#1900)
- **perceus**: index the consume map instead of scanning it (#1898)
- **resolve**: retire unit_scope — unit collisions keyed by name_table (#1800) (#1874)
- **resolve**: retire const_scope — const collisions keyed by name_table (#1800) (#1866)
- **resolve**: retire ta_scope — aliases keyed at construction (#1800) (#1861)

## v0.113.0 (2026-08-19)

### Added

- **fmt**: lay code out against a line width, keeping the author's breaks (#1812) (#1841)
- **parse**: accept a module qualifier on handler heads, impls and effect ops (#1825)
- **typer**: one table, one ambiguity warning, every class of name (#1821)
- **typer**: key variant constructors by their declaring module (#1811)
- **modules**: preserve the module qualifier of variant constructors through lowering (#1809)
- **ast**: give every declaration form a module-origin slot (#1808)
- **parse**: enforce lowercase-initial names for functions and effect operations (#1806)

### Fixed

- **fmt**: keep a one-line if, break op signatures and type bodies on width, attach trailing comments to their item (#1843) (#1844)
- **typer**: dispatch bare protocol op calls by receiver across homonymous protocols (#1842)
- **typer**: resolve #[derive] and impl protocol heads by the name ladder (#1840)
- **resolve**: keep a constant pattern's qualifier, and route every name class through the one ambiguity report (#1839)
- **ci**: raise the heaviest shard's ceiling to 45, matching the other long jobs
- **emit**: resolve every constructor lookup through one ladder, and de-collide the compiler's own homonyms (#1832)
- **kir**: repair the native self-host, and balance the CI that hid it (#1831)
- **typer**: key the bare declaration registries by their declaring module (#1822)
- **typer**: give TyCon its declaring module, and key variant tags by home (#1818)
- **emit**: key handler, clause, finally and test symbols by their enclosing fn (#1820)
- **perceus**: keep capability params out of the RC lattice (#1804)

### Changed

- **emit**: carry the declaring module through the variant table (#1814)

## v0.112.1 (2026-08-14)

### Fixed

- **perceus**: scope the use table per arm for colliding pattern binders (#1796)
- **emit**: declare the raw binder alias in if-chain match arms (#1795)
- **perceus**: pay kept-child claims on record rebuilds and unpaid dup refs on reuse sentinels (#1793)
- **perceus**: pay diagonally-kept children and wildcard donor slots on recognised variant rebuilds (#1788)
- **runtime**: stop pinning data-derived strings in the intern table (#1790)
- **perceus**: pay a let binder's short-circuited single read (#1785) (#1789)
- **perceus**: pay short-circuited single reads and elide zero-use binders (#1782)
- **perceus**: drive consume walkers from the position table (#1779)
- **perceus**: pay arm-binder birth refs on goto-tail leaves and failing guards (#1776)
- **emit**: strip the borrow wrap on raw match scrutinees (#1773)

### Changed

- **perceus**: migrate the consume-slot gates and arm-skip collector to the position table (#1799)
- **perceus**: migrate the pure counters and linearity gates to the position table (#1798)
- **perceus**: route the use collector and nonrec-tail gate through the position table (#1797)

## v0.112.0 (2026-08-11)

### Added

- **lint**: flag a list literal left of ++ as list_concat_literal_to_spread (#1746)
- **pkg**: declare a package's native C sources in kai.toml [native] (#1745)

### Fixed

- **perceus**: make the move gates scan every position the use collector sees (#1772)
- **typer**: key protocol dispatch identity by the declaring module (#1748)
- **compiler**: scope the symbols probe to root-authored decls; wire LSP drivers into tier1 (#1767)
- **runtime**: reject directories in read_file and file_read_bytes (#1764)
- **perceus**: gate borrow-move-last on consuming reads in if-conditions and guards (#1763)
- **compiler**: key closure specs by module and qualify spec bodies (#1757)
- **cli**: reject unknown flags in every subcommand instead of eating them (#1755)
- **typer**: inherit const scoping in interp-lifted sub-trees (#1747)
- **typer**: unify pipe stage params with the element before the container (#1754)
- **typer**: grant test/bench/check bodies the Ffi capability the entry may declare (#1753)
- **typer**: scope const reads to the module that declares them (#1740)
- **typer**: scope unit habitant names to the module that declares them (#1736)
- **typer**: validate impls against the protocol their module declares (#1738)

### Changed

- **perceus**: enumerate ExprKind exhaustively in ownership walkers (#1769)

## v0.111.0 (2026-08-10)

### Added

- **cli**: install a package's binary with `kai install <spec>` (#1728)

### Fixed

- **lex**: reject unknown escapes and add \u{...} (#1731)
- **typer**: scope transparent type aliases to the module that declares them (#1730)
- **diagnostics**: attribute pre-typer diagnostics to the declaring file (#1729)
- **modules**: scope import aliases to the file that writes them (#1727)
- **typer**: read the record table through annotation wrappers (#1725)
- **typer**: anchor interpolated-expression diagnostics at the real source position (#1722)
- **cli**: run package-mode tests when the package has no entry point (#1721)

## v0.110.0 (2026-08-09)

### Added

- **stdlib**: add Period, the calendar counterpart to Duration (#1703)

### Fixed

- **perceus**: scan match scrutinees when clearing a borrow-move param (#1714)
- **typer**: check the kind habitant when an operator selects an impl (#1711)
- **emit**: mint native user-derived symbols into the kaiu_ namespace (#1710)
- **emit**: fold the runner mode into the native-modular cache key (#1713)
- **typer**: qualify interp-lifted habitants and coin literals to the param carrier (#1709)
- **compiler**: sanitise the module name derived from a file basename (#1708)
- **cli**: discover orphan *_test.kai in package-mode check and bench (#1707)
- **fmt**: retain unknown attributes via a DAttr surface wrapper (#1705)
- **cli**: run orphan *_test.kai files in package-mode kai test (#1702)
- **fmt**: preserve the eight desugar families and empty KNOWN_SYNTH (#1697)
- **fmt**: preserve dropped spellings via surface wrappers and a retention gate (#1696)
- **fmt**: preserve tuple sugar via per-position surface wrappers and a spelling gate (#1693)
- **emit**: route local binders through the kaiv_ namespace (#1680)
- **compiler**: serialise kind catalog decls in the module cache codec (#1692)
- **fmt**: preserve tparam bounds and block-lambda sugar through the writer (#1676)
- **compiler**: keep signature-bound type variables out of privacy resolution (#1672)
- **stdlib**: encode Show for Char output as UTF-8 (#1671)

## v0.109.2 (2026-08-08)

### Fixed

- **compiler**: box handler-clause scalar captures; lower guarded list arms (#1663)
- **stdlib**: compare Map and Set by contents; close four kai info gaps (#1662)

## v0.109.1 (2026-08-07)

### Fixed

- **kir**: lower a match over a tuple of lists on the native backend

## v0.109.0 (2026-08-07)

### Added

- **stdlib**: add non-ASCII case folding for Greek, Cyrillic and Latin-1

## v0.108.2 (2026-08-07)

### Fixed

- **kir**: keep and/or short-circuiting on the native backend

## v0.108.1 (2026-08-07)

### Fixed

- **native**: fold the backend tag into the core-object cache key (closes #1641) (#1649)
- **tools**: stop rc-detector claiming both backends after a C-only run (#1651)
- **perceus**: gate move-on-every-use sets on the global max-path, not per arm (#1653)
- **perceus**: keep RC-string prim results in stage 1's Perceus scope (#1650)
- **runtime**: stop dropping signals delivered before Signal.await parks (#1652)
- **emit**: make the full Int operator family defined-wrapping on both backends (#1644)
- **perceus**: keep the live inner cell in shared-donor nested reuse (#1642)
- **runtime**: stop RC diagnostic modes corrupting the heap on small variant blocks (#1638)

## v0.108.0 (2026-08-05)

### Added

- **stdlib**: add popen-shaped stdio pipes to the Process effect (#1633)
- **stdlib**: add is_tty ops to Stdout/Stderr/Stdin bridging isatty(3) (#1630)
- **stdlib**: add one-sided trim and from_chars to core.string (#1629)

### Fixed

- **parse**: let every safe binary operator lead a continuation line (#1634)
- **cli**: normalise find_manifest_dir input so relative paths terminate (#1632)
- **modules**: decide module privacy at one point over per-module segments (#1626)
- **fmt**: print from a source-faithful AST via a surface_lower pass (#1625)
- **parse**: accept contract clauses before a brace body, width suffixes on every base (#1620)
- **fmt**: preserve the regex sigil and `where` receiver elisions (#1618)
- **fmt**: preserve literal spelling, contracts and imaginary literals (#1614)
- **typer**: keep signature pub-access checks in the type namespace (#1612)
- **fmt**: anchor a trailing comment to the element it followed (#1609)
- **runtime**: propagate main's Int return as the process exit status (#1594)
- **modules**: export `pub const` from a module (#1596)
- **lint**: stop dead_code_unused_priv firing on lowered impl methods (#1595)

## v0.107.0 (2026-08-03)

### Added

- **dist**: publish latest.json as a release asset (#1578)
- **dist**: resolve the release version from a static latest.json (#1572)
- **release**: publish a linux-x86_64 artifact (#1571)

### Fixed

- **ci**: stop tier1-backend-parity from downgrading a native kaic2 (#1584)
- **typer**: check a handler clause parameter's annotation against the op (#1583)
- **typer**: compare impl-method parameters at argument depth (#1582)
- **typer**: check a `var` cell's annotation against its initialiser (#1581)
- **typer**: check a const's annotation against its initialiser (#1579)

## v0.106.0 (2026-08-03)

### BREAKING CHANGE

- `Fail` is no longer a stdlib effect. A `/ Fail` row
becomes `Result[T, String]` with postfix `!`, a domain effect whose op
returns `Unit` when the consumer must choose a resume policy, or
`Cancel.raise()` for deep non-local exit. Code wanting the old shape
declares `effect Fail { fail(msg: String) : Nothing }` itself, with no
default handler.

### Added

- **effects**: guaranteed cleanup via initially/finally on a handler (#1563)
- **stdlib**: remove the Fail effect from the stdlib (#1555)

### Fixed

- **typer**: let an enclosing binding win over a handler's state alias (#1565) (#1567)
- **compiler**: keep a scalar cell out of a handle body (#1564) (#1566)
- **lint**: give the linter the head-owner cache a build uses (#1558) (#1562)
- **kai**: escape the slash in the lock-walk awk class for BSD awk (#1557) (#1561)
- **runtime**: pin the entry fiber to the process main thread (#1556) (#1559)
- **typer**: check a nominal type's arguments in a let annotation (#1547) (#1553)
- **typer**: keep a concrete effect rigid in a row-kind slot (#1542) (#1549)
- **typer**: propagate nursery brands through pass-through helpers (#1550)
- **runtime**: Spawn.select races on completion order instead of returning the head (#1548)

### Changed

- **cache**: encode KAB2 integers in one alloc instead of a cons list (#1531)
- **driver**: serve the typed rebuild cut by default inside a package (#1530)

## v0.105.1 (2026-07-28)

### Fixed

- **codegen**: materialise a fixed-vec literal crossing the boxed border (#1522)
- **driver**: warn when a manifest selects an edition the compiler lacks (#1519)
- **codegen**: read a fixed-vec parameter through the runtime slot in raw position (#1521)
- **runtime**: report the M:N deadlock banner exactly once (#1516)
- **emit**: namespace user C symbols as `kaiu_` and reject builtin shadowing (#1510)

### Changed

- **driver**: ride the shared core-cache dir for the typed cut (#1523)
- **cache**: pin the typed cut's blobs to the project on the native path (#1525)
- **driver**: route dotted subdirectory imports onto the partitioned native path (#1524)
- **native**: drop the codegen level on unqualified builds (#1520)
- **perceus**: hoist loop-invariant fn-name set and prim borrow map (#1515)
- **cache**: memoise transitive dep closures across a compile (#1506) (#1509)
- **cache**: make the per-module typed cut faster warm than no cut (#1507)

## v0.105.0 (2026-07-25)

### Added

- **compiler**: activate the per-module typed rebuild cut (#1504)
- **compiler**: TypedProgram/TypecheckedModule codec + per-module cut fold (#1496)
- **compiler**: adjacently-tagged JSON encoding for #[derive(Json)] sum types (#1497)
- **compiler**: #[json(rename/default/skip)] field overrides for #[derive(Json)] (#1494)
- **codegen**: support the three fixed-width Vec[t]<n> access shapes (#1490)
- **stdlib**: #[derive(Json)] typed struct binding over the JSON DOM (#1489)
- **compiler**: typed-interface codec + canonical delta hash for incremental rebuilds (#1485)
- **codegen**: native inline representation for fixed-width Vec[t]<n> (#1482)
- **codegen**: fixed-width inline representation for Vec[t]<n> (#1478)
- **unbox**: raw-promote Int128 over the fixed-width slot template (closes #1464) (#1471)
- **kinds**: habitant-parameter declarations on type decls (#1470)
- **compiler**: enforce the pinned-region invariant with a lowering-time gate (#1468)
- **kinds**: the Composition engine — nominal slot unification, order and summed measure as formation invariants (closes #1256) (#1467)
- **unbox**: raw-promote Int32/UInt32/UInt64 over the fixed-width slot template (#1457) (#1465)
- **kinds**: the Dim engine — Int value indices on the HM core, positional <m, n> slots, shape-checked linalg (#1456)
- **unbox**: raw-promote Byte to an SByte slot with a u8 op family (#1410, follow-up #1457) (#1458)
- **kinds**: build the Semilattice engine and the Perm kind — typed capabilities on FileHandle (closes #1251) (#1452)
- **kinds**: complete the with habitant forms — value domain, measure payload, closed set (#1424)
- **cli**: add kai typecheck — front-end-only mode with build-identical diagnostics (closes #1427) (#1434)
- **kinds**: build the Module engine and restore Money's generic carrier (closes #1243) (#1423)

### Fixed

- **compiler**: reject pattern binders that shadow a stage0 prelude name (#1503)
- **build**: drop a stray git-log fragment from stage2/Makefile (#1500)
- **compiler**: typed-cut canon stack-overflow + slot-corruption; cut wired-but-inactive (#1499)
- **codegen**: read a concrete fixed-vec parameter through the runtime slot (#1493)
- **tools**: keep runtime-global-audit bash 3 compatible (#1492)
- **codegen**: materialise the native fixed-vec boxed border (#1483)
- **fmt**: treat ./file.kai as a file, not a package spec (#1476) (#1477)
- **migrate**: treat ./file.kai as a file, not a package spec (#1475)
- **migrate**: default --from to the package edition, not the toolchain EDITION (#1473)
- **runtime**: route hot-path thread-locals through noinline accessors (closes #1381) (#1462)
- **emit**: keep c-modular core TUs program-independent and make cache publishes atomic (closes #1453) (#1459)
- **runtime**: sum KAI_TRACE_RC ledgers across scheduler threads at exit (closes #1338) (#1450)
- **cli**: fold the kaic2 toolchain id into the native-modular cache-dir key (closes #1446) (#1449)
- **fixtures**: make the stdin_concurrent and cancel_raise goldens deterministic at any thread count (#1447)
- **runtime**: propagate nursery cancel-on-fail eagerly at the failing child's termination (closes #1400) (#1448)
- **native**: keep external linkage on derived protocol impls called by cross-TU monos (closes #1426) (#1445)
- **fixtures**: assert program invariants instead of scheduler timing in concurrency goldens (#1444)
- **runtime**: survive spurious M:N wakes and close the deadlock detector's dispatch window (closes #1418) (#1420)
- **native**: fall back to the whole-program merge when the inline runtime bitcode is absent (closes #1413) (#1442)
- **compiler**: ride the build front-end in hole/effect report modes (closes #1432) (#1441)
- **typer**: keep Byte type on u8-suffixed literals in argument position (closes #1416) (#1438)
- **fmt**: keep kind qualifier on qualified habitant annotations (closes #1422) (#1436)
- **perceus**: carry the tail's type and mode onto the opaque-exit-drop rebind (#1437)
- **cli**: surface core-cache stats on the native wrapper path, add a wrapper-level liveness gate (#1431)
- **doc**: render impl blocks and cut synopsis at the first sentence (#1433)
- **runtime**: re-check the cancel flag at reactor park commit so a pre-park cancel is not slept through (closes #1398) (#1419)
- **release**: ship runtime_inline.bc so installed native builds inline the runtime (#1415)
- **native**: box Byte literals through the Byte constructor in KIR lowering (closes #1394) (#1417)
- **ci**: loud MN_TAIL_STEAL_ITERS gate + stale Clock.sleep cancel sidebar (#1412)
- **runtime**: make print payload+newline pairs line-atomic across scheduler threads (#1409)
- **native**: raw-promote Char to an SChar slot, honouring the no-RC contract (closes #1395) (#1408)
- **ci**: repoint tier1-asan paths from dead stage2/compiler.kai to stage2/compiler/** (#1407)

### Changed

- **build**: key core emit-cache span-free over closure-spec decls (closes #1460) (#1466)
- **build**: default the warm-cache C path to separate compilation (closes #1429) (#1463)
- **emit**: key c-modular emission on the real donation capable set (#1451)
- **emit**: lower inlined loop predicates raw and elide dead unit discards (closes #1414) (#1421)

## v0.104.0 (2026-07-22)

### Added

- **runtime**: default KAI_THREADS to ncpu — F3, multi-threading on by default (closes #1207) (#1332)
- **ci**: gate the whole fixture corpus at KAI_THREADS>1 on both backends (#1387)

### Fixed

- **runtime**: detect deadlock above one thread via global quiescence (#1403)
- **native**: give root-private user functions internal linkage (#1380) (#1401)
- **perceus**: exclude Char-binding matches from the native tcrec goto ledger (#1396)
- **runtime**: close the cross-thread holes in the non-atomic-RC invariant (#1392)
- **tools**: stop grep -c || echo 0 from doubling counts to two lines (#1393)
- **perceus**: release multi-use borrowed locals when the block tail is a self-call (#1375)
- stale binserialize Result order + parity harness timestamp flake (#1379)
- **runtime**: annotate fiber switches for ThreadSanitizer (#1378)
- **runtime**: apply the bounded-mailbox policy on the cross-thread send path (#1376)
- **perceus**: release the un-specialised closure temp in a borrowed HOF slot (closes #1355) (#1374)
- **typer**: recurse unit walk into the four sibling decl wrappers (closes #1278) (#1373)
- **build**: stop loud on forced KAI_LLVM=1 without llvm-config, link Homebrew zstd (closes #1360) (#1372)
- **build**: thread --user-cache into every kaic2 build invocation (closes #1341) (#1371)
- **typer**: reject positional calls on record types (closes #1281) (#1370)
- **perceus**: elide the unused list rest binder in the native lowering (closes #1329) (#1365)
- **runtime**: adopt a pre-existing alternate signal stack instead of displacing it (#1364)
- **build**: declare the header prerequisites the bootstrap rules compile against (#1362)
- **perceus**: give effect-op arguments an owning ABI and release tail-read block locals (#1359)
- **perceus**: drop owned call rvalues passed into borrowed slots (closes #1318) (#1358)
- **build**: report the native P2 bitcode state instead of opting out silently (#1354)
- **runtime**: read the active fiber out of line at every park-spanning site (#1353)
- **build**: dead-strip the native link to reclaim core-object binary size (#1351)
- **runtime**: per-thread sigaltstack so the fiber stack-overflow diagnostic survives worker threads (closes #1346) (#1349)
- **runtime**: write kai_active_fiber out of line from the fiber trampoline tails (closes #1342) (#1343)
- **cache**: emit the core-parse-cache stats line and fixture the monolithic-path hit (#1340)
- **tools**: make the timeout shim honour its documented 124 deadline contract (#1333)
- **perceus**: release borrowed-scrutinee moves and unused rest binders (closes #1315) (#1330)
- **runtime**: lock the reactor timer wheel on the timeout-receive disarm, and verify the fiber-free guard (#1327)
- **emit**: release skipped scrutinee and binder refs on the native tcrec goto-tail path (closes #1314) (#1319)
- **runtime**: re-resolve kai_active_fiber TLS slot after park/yield resume (closes #1301, closes #1284) (#1320)
- **emit**: release skipped scrutinee and binder refs on the tcrec goto-tail path (closes #1302) (#1316)
- **perceus**: drop single-use owned params on paths that never reach their use (#1312)
- **runtime**: unwind evidence past the abandoning handle on discard (closes #1263) (#1305)
- **build**: resolve timeout portably in stage2 Makefile (closes #1283) (#1307)
- **perceus**: count interior reads of compound args in borrowed callee slots (closes #1295) (#1304)
- **tools**: recover the M:N determinism signal on macOS; diagnose #1284 (#1299)
- **cli**: keep CFLAGS .c shim sources off -c compile lines (closes #1293) (#1294)

### Changed

- **ci**: enable the shared core-parse cache in the fixture-test loops (#1345)
- **emit**: lower `/` and `%` by a trapless literal to sdiv/srem on native (#1336)
- **build**: content-addressed native core object — warm native builds link a prebuilt stdlib core (refs #1323) (#1334)
- **build**: persistent core cache — default-on post-parse blobs + emitted-C core TUs (closes #1317) (#1322)
- **emit**: per-TU header slices for the c-modular .o cache (closes #1296) (#1310)
- **emit**: hermetic per-module emission for the modular .o caches (#1297)
- **ci**: path-gate shard-4 modular self-hosts to compiler-touching PRs (#1292)
- **ci**: guard clang install behind command -v in daily/asan/tsan
- **ci**: trim build job overhead (shallow checkout, skip redundant clang)
- **release**: scope libLLVM cache key to mk/llvm.mk + warm-cache job
- **build**: add kaic2-dev target compiling the bundle at -O0
- **ci**: cut the PR critical path — parallel native gate, four tier1 shards, doc/bump push skip (#1289)

## v0.103.0 (2026-07-18)

### BREAKING CHANGE

- `encode(v)` / `decode(b)` are removed. Records opt in
with `#[derive(Layout)]` and use `v.to_bytes()` /
`<lower(T)>_from_bytes(buf, pos)`, which returns
`Result[BinCursor[T], String]` where `decode` returned `Option[T]`.
`encode` and `decode` are now ordinary identifiers.

### Added

- **kinds**: implement the over <domain> surface for theories, contextual keyword to preserve let over (closes #1244) (#1287)
- **compiler**: reject #[derive(Layout)] on a non-Layout-bearing record with a field-level diagnostic (closes #1279) (#1285)
- **kinds**: dissolve Structural and reclassify Functorial out of the theory catalog (closes #1270, #1265) (#1282)
- **compiler**: consolidate Layout serialization under #[derive(Layout)] (closes #1245) (#1277)

### Fixed

- **runtime**: restore the missing KAI_SCHED_FN gate and correct fiber thread-affinity across work-stealing (closes #1273, #1274; unblocks #1238 release gate) (#1286)

## v0.102.0 (2026-07-18)

### Added

- **typer**: suggest `|>` when `|` (map) fails because the fn takes the container (closes #1249) (#1262)

### Fixed

- **migrate**: make the Result Ok-first flip idempotent by gating it on the source edition (closes #1261) (#1264)

## v0.101.0 (2026-07-18)

### BREAKING CHANGE

- `Result`'s type-argument order changes from
`Result[Error, Ok]` to `Result[Ok, Error]` (Rust order). `Ok`/`Err`
are position-independent, so only type annotations move; `kai migrate`
rewrites them automatically.
- stdlib ops that return `Result` now carry the success
type first (Rust order). Match on `Ok`/`Err` by constructor as before.

### Fixed

- **kinds**: three quick-wins — contextual `unit`, Functorial doc-drift, closed property menu (#1259)

## v0.100.0 (2026-07-18)

### Added

- **runtime**: dedicated reactor thread serving N schedulers (closes #1230, part of #1207) (#1241)

### Fixed

- **runtime**: defer park-commit and the tail's own scheduler-ref drop so the M:N scheduler is SIGSEGV-free under load (#1248)

## v0.99.20 (2026-07-15)

### Fixed

- **runtime**: route the C-backend scheduler through the -O0 owner object under clang (closes #1238) (#1240)

## v0.99.19 (2026-07-15)

### Fixed

- **runtime**: compile the M:N scheduler outside the clang-hoisted hot bitcode (closes #1234)

## v0.99.18 (2026-07-14)

### Fixed

- **emit**: single-source rawness verdict on the variant-slot write path (closes #1229) (#1236)

## v0.99.17 (2026-07-14)

### Fixed

- **emit**: single-source the native match-arm Int binder rawness verdict (refs #1229) (#1233)

## v0.99.16 (2026-07-14)

### Added

- **typer**: kind Shape — arity-1 constructor kind with Shape-App formation (closes #1200) (#1220)

## v0.99.15 (2026-07-14)

### Fixed

- **runtime**: consistent atomicity on thread-shared rc fields (part of #1207) (#1226)

### Changed

- **cell-promote**: lower a non-literal pure-scalar var init to a raw register (closes #1214) (#1227)

## v0.99.14 (2026-07-14)

### Fixed

- **emit**: stop the C bootstrap seeding builtin nullary variants as immortal cells (#1225)

## v0.99.13 (2026-07-14)

### Fixed

- **cli**: resolve kai upgrade via tags, not releases; graceful rate-limit handling (closes #1223) (#1224)
- **runtime**: deep-copy the spawn thunk across threads — close the non-atomic-RC race on the closure (part of #1207) (#1218)
- **pkg**: accept git/tag dep aliases and error loudly on unknown forms (#1217)

### Changed

- **mono**: ground return-only tparams from the resolved call-site return type (closes #1208) (#1222)

## v0.99.12 (2026-07-13)

### Fixed

- **runtime**: lazy-materialise the RC free-list pools — restore ~2 MiB idle RSS (closes #1212, closes #1213) (#1216)

## v0.99.11 (2026-07-13)

### Added

- **runtime**: M:N work-stealing scheduler with copy-on-cross-thread send (part of #1207) (#1211)

## v0.99.10 (2026-07-13)

### Changed

- **mono**: specialise higher-order calls on known pure closures — inline the stage into the loop (closes #1205) (#1209)
- **runtime**: classify runtime state for M:N — TLS partition + immutability gate + isolated reactor (part of #1207) (#1210)

## v0.99.9 (2026-07-13)

### Changed

- **emit**: per-module native codegen with content-addressed object cache (closes #989) (#1204)
- **ci**: route shard-1 self-hosts through the cached c-modular path (#1206)

## v0.99.8 (2026-07-12)

### Fixed

- **emit**: incref owned guard-chain arm binders in native KIR lowering (closes #1201) (#1203)

## v0.99.7 (2026-07-12)

### Added

- **kinds**: public Composition theory + Layout kind with byte-exact encode/decode (#1199)

### Fixed

- **perceus**: converge native/C on the region RC/arena model (closes #1197) (#1198)

## v0.99.6 (2026-07-11)

### Fixed

- **typer**: resolve reassigned record var's field read inside interpolation (closes #1194) (#1196)
- **emit**: route native region ctors to the arena (closes #1193) (#1195)

## v0.99.5 (2026-07-11)

### Added

- **kinds**: kind Region — arenas as a kind over the Structural theory (closes #1123) (#1192)

### Fixed

- **typer**: roll back terminal-fusion purity-probe deferred fields (closes #1186) (#1190)

## v0.99.4 (2026-07-11)

### Fixed

- **refinements**: enforce refinement predicates at binding, param, and return downcasts (closes #1169) (#1171)

### Changed

- local scalar var costs a register — slot to raw cell on both backends (closes #1179) (#1188)
- **runtime**: lazy [a..b] ranges — O(1) representation of [Int], zero-materialisation consumers (closes #1180) (#1185)
- **emit**: C backend erases the State handler for loop-local vars (#1179 gap 1) (#1184)
- **kir**: let the dead-closure sweep clear any-capture closures so var->slot fires after inlining (closes #1173) (#1175)
- **kir**: small-function inliner on lowered KIR — reuse-class templates, loop fusion, var-cell slots (closes #1158) (#1172)
- **emit**: cross-call reuse-token donation + move reuse on KIR/native (closes #1164) (#1170)

## v0.99.3 (2026-07-10)

### Added

- **vec**: Vec surface stage 3 — O(1) slices, literal minting, fused pipeline collect (#1159)

### Fixed

- **emit**: re-land the write-side raw ctor-slot permit + root-cause the native self-compile escape (#1156) (#1161)

### Changed

- **emit**: de-opaque %KaiValue in the native emitter — inline tag tests, static-kind slot reads, tagged compares (closes #1160) (#1165)
- **emit**: full variant_slot_mask parity on native — enum and Real slots lay raw (closes #1157) (#1162)
- **runtime,kir**: sized-exact variant blocks + static-kind slot tests + inlined native ctors (closes #1136) (#1155)

## v0.99.2 (2026-07-09)

### Added

- **runtime**: Vec[T] stage 2 — raw element paths, borrow reads, qualified self-call TCO fix (#1147)
- **runtime**: Vec[T] stage 1 — flat value vector, uniqueness in-place, unboxed storage (#1142)
- **match**: range patterns — `case lo..hi ->` matches an integer interval (#1141)
- **perceus**: call_ind_borrow — borrowing indirect call unblocks the closure/HOF borrow (#1130) (#1132)
- the kind engine over AbelianGroup — user kinds, per-kind isolation, use-site resolution (#1108) (#1133)

### Fixed

- **runtime**: Vec push capacity grows only at capacity — recursive push-loop OOM (#1152)
- **kir**: test nested ctor payloads in cons-arm heads and record fields on native (#1149)
- **perceus**: modular-safe relaxed borrow inference (closes #1131) (#1138)
- **perceus**: drop the re-threaded Array container in the read loop (#1126) (#1128)

### Changed

- **perceus**: module-call consumers are linear; inline trivial forwarders (#1153) (#1154)
- **emit**: stamp purity attributes on emitted functions — nounwind + memory(none) native, ((const)) C (#1139) (#1146)
- **pipes**: fuse inline-lambda stages and sum/product/length terminals (#1145)
- **pipes**: fuse map-pipe chains into single loops (deforestation, #1134) (#1140)

## v0.99.1 (2026-07-08)

### Added

- Ref[T] surface sugar — `&` make, `:=` set, `@` deref (closes #1114, #1113) (#1116)
- **resolve**: gate `theory` declarations to the kind catalog only (#1109)
- kind/theory surface v1 (the cosmetic first cut) (#1107)

### Fixed

- **unbox**: one backend-aware rawness verdict — native reuse-in-place Int slot (#1110) (#1124)
- **kir**: lower as-binding over list-destructure on the native backend (#1118)
- **emit**: decref owned value discarded in statement position on native (#1119)
- **perceus**: drop closure params to close map-pipe record leak (#1122)

### Changed

- **perceus**: borrow read-only array prims to elide per-access RC (#1120) (#1125)
- **emit**: native inline variant-slot read (Eje 1) (#1111)
- **perceus,emit**: fuse residual RC pairs in the match protocol (#1104 Lane 2) (#1106)
- **emit**: donate the arm reuse token across the balance-call boundary (#1105)

## v0.99.0 (2026-07-06)

### BREAKING CHANGE

- money and fx are removed; a currency-taxon-based
replacement will land later

### Added

- **stdlib**: complete numeric operator surface — Decimal ops, Div for big types, uniform div-by-zero trap
- **typer**: #[constructor] sugar for Type(args) construction (#1098)
- **stdlib**: remove money and fx (#1097)
- **typer**: context-driven numeric-literal minting (#1091)
- **lexer**: reserve `taxon` and `taxology` as hard keywords (#1089)
- **native**: nested rotation reuse via dual-branch inner-cell donation (closes #1053) (#1081)
- **native**: rebuild the TRMC variant spine step into the arm-top reuse token (#1053) (#1080)
- **stdlib**: homogeneous Div operator for Complex (#1075)
- **stdlib**: NetTcp.recv_timeout — socket recv with deadline (closes #1066) (#1072)
- **runtime**: route runtime traps to a fiber abort pad instead of exit(1) (closes #1067) (#1071)
- **stdlib**: Add/Sub/Mul operators for BigInt, Rational, DecimalBig (#1068)
- **cli**: kai migrate — automated edition source migration (closes #1047) (#1055)
- **native**: per-module separate compilation with content-addressed object cache (closes #989, closes #963) (#1050)

### Fixed

- **typer**: enforce free-fn protocol bounds at the concrete call site (#1101)
- **runtime**: trap on integer div/mod by zero and INT64_MIN/-1 (#1094)
- **bench**: rb-tree harness measures native column consistently with kaikai-c (closes #1082) (#1085)
- **emit**: guard hoisted sub-pattern slot load against smaller sibling ctors (closes #1073) (#1079)
- **perceus**: variant reuse-in-place increfs a shared child (closes #1069, closes #1048) (#1078)
- **parse**: diagnose hex/binary integer literals beyond Int range (closes #1076) (#1077)
- **native**: variant Real-slot projection dups its borrowed binder (closes #1054)
- **native**: kai test emits the synthetic kai_main so the test-runner links (closes #1061) (#1063)
- **emit**: spawned-fiber builtin default resolves without regressing non-spawn handler layout (closes #1051) (#1062)
- **parse**: BigInt literal routes digits through from_string; Int literal overflow diagnoses (closes #1059) (#1060)
- **emit**: spawned-fiber builtin default resolves (not segfault) on both backends (closes #1051) (#1052)
- **native**: decref record values on scope exit (closes #1048) (#1049)
- **runtime**: single runtime owner shares fiber/arena/heap state across modular TUs (closes #1033) (#1045)

### Changed

- **native**: read known-pointer variant slots as a direct borrow (#1083) (#1102)
- **native**: i64-inline variant slots, mirroring the C backend (closes #1083) (#1100)
- **native**: variant fast-entry construction (refs #1083) (#1092)
- **native**: stamp host target-features so runtime ops inline (closes #1083) (#1088)
- **runtime**: iterative variant spine-free + reduce per-node RC traffic (refs #1083) (#1084)
- **kir**: shared home_tu partitioner + KFn.mo for modular codegen (refs #963, refs #989) (#1046)

## v0.98.0 (2026-07-02)

### Added

- **native**: struct-by-value FFI — C-ABI classification in the emitter (closes #1030) (#1041)
- **build**: add kaic2-fast dev rebuild via modular self-compile (refs #1029)
- **native**: native self-host LINK + RUN -- the native-built compiler links and runs (refs #1021) (#1026)

### Fixed

- **native**: single alias-binder collector mirroring emit_pat_binds (closes #1021) (#1044)
- **native**: add struct-FFI prim forwarders to the self-host link shim (#1043)
- **perceus**: align tcrec dropmask with pcs branch-aware skip (closes #1036) (#1040)
- **driver**: correct stale kaic1: prefix on kaic2 file-read errors (#1039)
- **emit**: rebind self-tail params through param pointers under binder shadow (closes #1031) (#1037)
- **native**: dual-branch cons reuse + recursive alias-binder dup (refs #1021, refs #1025) (#1035)
- **lexer**: stage0 skips multi-line #[...] attributes whole (closes #987) (#1032)
- **native**: incref nested variant alias binders in owned self-tail arms (refs #1025) (#1028)
- **native**: incref shared cons donor head/tail in reuse-gc (refs #1025) (#1027)
- **native**: bind sibling slots in lone-list-slot variant arms (#1024)

## v0.97.0 (2026-06-30)

### Added

- **stdlib**: DecimalBig + Rational on BigInt (numeric lane D, closes #514) (#1011)
- **typer**: fixed-width integers Int32/UInt32/UInt64/Int128 (numeric lane A, refs #514) (#1008)
- **emit**: release/debug build modes + DWARF debuginfo (closes #500) (#1007)

### Fixed

- **runtime**: share RC free-list pools across c-modular TUs (closes #1012)
- **cli**: kai info -k searches page bodies, not just topic names and taglines (#1013)
- **emit**: emit external linkage for cross-module symbols in c-modular (closes #990)

### Changed

- **build**: parallel cc + .o content-hash cache for c-modular (refs #999)

## v0.96.1 (2026-06-29)

### Fixed

- **emit**: a spawned fiber that touches an enclosing var cell diagnoses instead of segfaulting (closes #997) (#1004)
- **perceus**: incref shared-donor children consumed by rebuild calls (closes #995) (#1002)
- **emit**: drop dead capability-value alias node for by-id cells (closes #996)

### Changed

- **ci**: rebalance tier1 shards by splitting the light pool three ways

## v0.96.0 (2026-06-29)

### Added

- **install**: rustup-style curl|sh installer + kai upgrade self-update (#998)

## v0.95.0 (2026-06-29)

### Added

- **lint**: expand the kai lint catalog with six rules (refs #966, Phase 3) (#993)
- **driver**: --batch-list mode amortising core load across N files (refs #962) (#979)
- **lint**: idiom nudges — point_free_nudge + and_then_to_map_nudge (refs #966, Phase 2) (#977)
- **typer**: differential independence oracle (refs #962, Lane 3) (#973)
- **parser**: block lambda pattern binder `{ (a, b) -> ... }` (closes #970) (#971)
- **lint**: kai lint subcommand + discard_pure_value (refs #966, phase 1) (#972)
- **typer**: isolate root_fns to the target bucket (refs #962, Lane 1) (#969)
- **typer**: cut user->core protocol-op contamination in lower_protocols

### Fixed

- **parser**: suppress record-literal in if/match header position (closes #975)
- **lexer**: stage1 skips multi-line #[...] attributes whole (closes #968)
- **emit**: spawned fiber's parent-handled effect diagnoses instead of segfaulting (closes #978) (#983)
- **cli**: pass stdlib search path to kai doc for package modules (closes #976) (#981)
- **cli**: escape backticks in kai build --help heredoc

## v0.94.0 (2026-06-28)

### Added

- **effects**: close #820 — capability passing for user effects, named instances, hybrid dispatch (#965)

## v0.93.0 (2026-06-28)

### Added

- **typer**: extend point-free sections to method calls and chained fields (#964)
- **runtime**: #959 structured nursery — auto-join + cancel-on-fail
- **parser**: naked cell read, var := declaration, @ as Ref deref
- **emit,native**: route value-transportable effects through the evidence frame

### Fixed

- **fmt**: emit `var name := init` so cell declarations round-trip

### Changed

- migrate stdlib, demos, examples to naked cell read + var :=

## v0.92.0 (2026-06-27)

### Added

- **native**: implement test/bench runner on the native backend
- **emit**: thread evidence frame through C call sites (#820 L3)
- **typer**: inject evidence params + ship #789 collision diagnostic (#820 L2)
- **typer**: compute evidence obligations per function (#820 L1)

### Fixed

- **cli**: route test/bench/watch to the native backend by default
- **native**: make nemit_push_atoms pub for the evf call funnel
- **native**: pass the evidence frame through the fn thunk
- **native**: build the evidence frame with a body alloca, not entry
- **emit**: thread evidence frame into lambda/clause bodies + exempt main (#820 L3)
- **emit**: keep Actor/Console/Ffi on the by-name walk (#820 L3)
- **emit**: box unboxed pattern binder at closure capture site

## v0.91.2 (2026-06-27)

### Fixed

- **monomorph**: retarget point-free pipe callee to its mono spec

## v0.91.1 (2026-06-26)

### Fixed

- **emit**: exclude module consts from closure capture sets

### Changed

- **emit**: build prelude lookup tables once, not per call site

## v0.91.0 (2026-06-25)

### Added

- **stdlib**: add StringBuilder — amortised O(n) text accumulator
- **stdlib**: generalise [Int]-only aggregates to protocol-bounded type params
- **typer**: protocol bounds on free-fn type params
- **runtime**: KAI_MAX_HEAP heap ceiling for host containment
- **native**: FFI v2 fixed-width marshalling + struct WIP on native backend
- **stdlib**: make collection pipe-participation coherent
- **typer**: thread effect rows through nominal carrier slots (Stream[t, e])
- **ffi**: implement FFI v2 — struct-by-value, opaque handles, fixed-width types
- **stdlib**: make Instant opaque with instant_of_nanos / instant_to_nanos
- **compiler**: give effects module identity like types
- **stdlib**: migrate builtin effects from compiler AST to source
- **native**: flip the default backend from c to native
- **doc**: resolve kai doc <module> against the current package, not just stdlib
- **refinements**: emit `help: narrow` line on contract-violation panic (#750)
- **native**: run LLVM opt passes in-process before object emit (L4, #498)

### Fixed

- **typer**: make Mutable row honest for Array-backed record forwarding
- **monomorph**: key generic specs by callee module for shared names
- **typer**: honour root-fn shadowing for a protocol op in value position
- **monomorph**: rewrite qualified calls to a protocol-bounded generic
- **monomorph**: disambiguate interpolation call-site position collision by arg type
- **monomorph**: decline poly call-site synth on shape/arity mismatch
- **typer**: canonicalise root-module tag in per-module shadow guard
- **typer**: disambiguate protocol ops sharing a name across protocols
- **emit**: disambiguate homonymous effect default-handler install
- **native**: stop reuse-dup gate at the EMatch boundary
- **typer**: scope D2 ctor-uniqueness to root-file unions
- **native**: close variant reuse leak in the rb-tree shape
- **native**: gate match scrutinee dup on reuse arms, restoring cons cascade
- **compiler**: preserve module_origin through the decl cache
- **stdlib**: revert Instant field priv — it broke external constructors
- **stdlib**: correct doc-vs-code lies, trim contingent comments
- **stdlib**: replace raw control bytes with readable escapes in json.kai
- **native**: per-match scrutinee drop binder + scrutinee dup, fixing nested-match double-free
- **native**: make non-tail raw-scalar calls fully raw (no box/unbox round-trip)
- **native**: cascade decref->free for self-tail-consumed cons cells (#860)
- **native**: structural incref of owned-match alias binders (#858)
- **native**: register raw proto impls through a boxed dispatch adapter
- **native**: stop variant_match super-linear collapse (immortal cache)
- **native**: prefix every degradation-note line with `kai:`
- **ci**: retarget package-mode parity to native, skip when unavailable
- **native**: hoist call-site arg-buffer alloca to the entry block
- **effects**: arm the signal handler before ready in issue_107_signal_trap too
- **effects**: arm the signal handler before the ready marker in m8x_signal_await_parks
- **kir**: lower resume as an expression-call, not a block terminator
- **kir**: restore the local-name set on block exit so siblings don't false-shadow (#846)
- **emit**: break C declarator self-scope for a self-referential shadowing let
- **kir**: alpha-rename a shadowing let-binder to a fresh register (#846)
- **kir**: lower a MUnboxed Int let-binder raw to avoid a multi-use double-free
- **native**: lower extern "C" fn to a real shim in the in-process backend
- **typer**: bind generic effect op payload from declared row at drain (#842)
- **emit**: native reuse-in-place move semantics + variant-TRMC
- **typer**: mask Mutable for any local mutable value via unconditional default install

### Changed

- **emit**: cut self-compile RAM peak from 9.3 to 5.3 GB
- **monomorph**: concrete spec signatures so scalar fn[T:P] specs unbox
- **ast**: replace ETodo extern-body hack with dedicated EExternBody node
- **native**: emit raw sdiv/srem for Int / and %
- **native**: emit raw scalar params/returns for unboxed-signature fns
- **native**: link the runtime as bitcode before O2 (P2)
- **native**: unbox Int arithmetic and comparison
- **emit**: remove the dead llvm-text backend frontend

## v0.90.0 (2026-06-14)

### Added

- **emit**: native protocol dispatch + record-match and module-preference fixes
- **emit**: emit raw f64/i1 ops + box/unbox borders in the native backend
- **emit**: add raw f64/i1 LLVM-builder prims + Real box/unbox borrow shims
- **kir**: lower payload-bearing nested-variant sub-patterns
- **kir**: synthesise dispatch handlers for default-block effects in dead code
- **kir**: lower EBang (postfix `!`) to the Option/Result propagation fork
- **cache**: cache the core post-parse to cross the sub-150ms recompile target (#825)
- **cache**: user-file incremental cache with transitive invalidation (#455)
- **cli**: add kai doc — human reader for stdlib #[doc] attributes

### Fixed

- **typer**: never mask Mutable demanded through effect dispatch
- **emit**: key native evidence frames per install-site, not per effect
- **kir**: lower a list pattern as the head of a list ([[a, b], ..._])
- **kir**: inline unit_name as a compile-time constant
- **kir**: test a literal head in a list pattern ([""], [0, ...])
- **kir**: lower a list pattern in a variant slot (Some([x, y]))
- **kir**: test a lone variant arm's discriminating payload sub-pattern
- **emit**: native handler-clause capture ABI via Ev env channel
- **kir**: lower pipes and match guards in the native KIR path
- **kir**: lower MUnboxed Real raw (mode-slave) instead of re-boxing
- **emit**: synth dispatch shape for no-default-block dead-code performs
- **emit**: decode all C99 string-literal escapes in the native backend
- **perceus**: defer the lambda-param drop to the native lane (#817)
- **runtime**: free the unique cons spine iteratively (#817)
- **perceus**: move arm-binders at last use + drop lambda params (#817)
- **emit**: drop raw self-tail match scrutinee on the goto edge (#817)
- **kir**: bind state/log in a stateful handler's return clause
- **emit**: add native bit-op prelude shims
- **kir**: separate temp-register namespace from surface binders
- **typer**: distinct parametric effect cells in row unification (#802)
- **runtime**: always-compile incref/decref counters (#812 Finding B)
- **kir**: native-parity shared-tag sub-discrimination (burn-down 3)
- **cli**: escape backticks in kai --help heredoc

## v0.89.0 (2026-06-10)

### BREAKING CHANGE

- the `[<refinement_pure>]` fn attribute is removed.
Contract-predicate purity is now derived from the effect row, so the
opt-in marker is redundant; remove it from any signature that carries it.

### Added

- **stdlib**: lazy Stream[t, e] push carrier with pipe-canonical combinators
- **build**: wire the native backend opt-in + a parity ratchet (Lane 1.5 infra)
- **parser**: accept compound row arguments at alias instantiation
- **emit**: lower TRMC to a cctx goto-loop in the native libLLVM backend
- **stdlib**: add chunked streaming ops to the File effect
- **runtime**: add chunked file IO primitives + pool-parking handlers
- **emit**: walk stateful handlers and alias dispatch in the native libLLVM backend
- **kir**: carry the stateful flag on clause KFn
- **emit**: install builtin effect default-handlers in the native libLLVM walk
- **emit**: lower algebraic effects in the native libLLVM walk
- **emit**: generic KIR walk for the in-process libLLVM native backend
- **kir**: in-process libLLVM native backend — main->42 end-to-end
- **kir**: add TyHandle — non-RC opaque scalar for LLVM C-API handles
- **compiler**: #[doc("...")] documentation attribute — parser, AST, side table, JSON surfaces
- **kir**: complete AST→KIR lowering for interpolation, closures, effects
- **stdlib**: spawn_actor_policy — spawn an actor with an explicit MailboxPolicy
- **stdlib**: civil date module — proleptic Gregorian, ISO-8601, calendar arithmetic
- **kir**: KIR Lane 0 — node set, AST→KIR lowering, --emit=kir dumper
- **stdlib**: string index_of/to_upper/to_lower/is_empty/reverse + drop --include-prelude-tests (closes #396)
- **stdlib**: HashSet[t] over HashMap[t, Unit] (closes #375)
- **parser**: Go/Pony-style parameter type grouping
- **typer**: m[key] indexing sugar dispatches to HashMap (#374)

### Fixed

- **native-parity**: keep list_helpers + list_zip3_scan as Linux-only SIGSEGV gaps
- **kir**: close native-parity unary-minus + locals-shadow-imports (burn-down 2)
- **desugar**: make the #[unstable] wrapper transparent to pre-lowering passes
- **kir**: close native-parity missing-symbols + unbound-register slice (burn-down 1)
- **emit**: emit a raw tail in multi-statement blocks without a box round-trip
- **kir**: defer the self-call in TRMC step lowering
- **typer**: anchor return-typed and test-block bare calls beyond let-bindings
- **kir**: lower record-pattern match to a field-test decision tree
- **kir**: lower literal-discriminated match to a condbr equality chain
- **kir**: lower list-pattern match to a cons/nil decision tree
- **tco**: fire TRMC for the builtin cons `[h, ...recur(t)]`
- **fmt**: keep a last-line trailing comment inline on re-format
- **fmt**: round-trip real literals and typed lambda params
- **emit**: make the native main->42 spine reproducible (stage1 handle ABI)
- **cli**: kai fmt no longer prints 'building package'
- **build**: compile kaic2-emitted C against stage2/runtime.h

### Changed

- **stdlib**: drop #[unstable] from http server helpers
- **fmt**: split formatter into A-grade modules
- **unbox**: a divergent match arm does not block raw promotion
- **unbox**: lower a match with an unboxable result to a raw _r
- **stdlib**: migrate doc comments to #[doc(...)] attributes
- **kir**: materialise if/match join slots, KUnreachable match default
- **typer**: const as a first-class value; contract purity from the effect row
- **emit**: port i64-inline + fast variant ctor paths to the LLVM backend (closes #747)
- **emit**: LLVM backend reuses the match scrutinee in place (arm-top token)
- **emit**: LLVM backend links the unified stage2 runtime
- **stdlib**: short module-relative names for HashMap (#374)
- **stdlib**: redesign HashMap as a mutable hash table (#374)

## v0.88.0 (2026-06-06)

### Added

- **stdlib**: HAMT-backed HashMap[k, v] in collections (#374)
- NetUdp v1 — byte-level datagram UDP networking effect
- **stdlib**: net.dns — NetDns effect + resolve op (#352)

### Fixed

- **release**: ship stage2/runtime.h, not stage0's, in the tarball
- **emit**: LLVM backend implements Perceus match RC — garbage-free (#747)

## v0.87.0 (2026-06-06)

### BREAKING CHANGE

- string.chars() now returns Unicode codepoints, not
bytes; the byte-wise behaviour moved to string.bytes(). Code that
relied on chars() yielding bytes must switch to bytes(). ASCII-only
callers are unaffected (byte == codepoint).

### Added

- **emit**: separate compilation — per-module .c/.h linked as objects (#748)
- **stdlib**: text.display_width — wcwidth-style terminal column count
- **stdlib**: String/Char codepoint model — chars() returns codepoints, bytes() is the byte view
- **perceus**: wire borrow inference flip (Koka pure borrow)
- **perceus**: borrow inference analysis (Koka B1, inference only)
- **perceus**: TRMC emission — cctx goto-loop (fresh-alloc, pre-donate)
- **perceus**: TRMC modulo-cons recognition (inert)
- **perceus**: TRMC scaffolding — Koka ins-shape rb-tree + cctx runtime
- **emit**: region{} LLVM arena lowering + deep-copy-out + ctor routing (refs #120)
- **emit**: region{} LLVM backend ctx threading (refs #120)
- **emit**: route region{} variant constructors to bump-arena (refs #120)
- **emit**: route region{} record constructors to bump-arena (refs #120)
- **emit**: route region{} list constructors to bump-arena (refs #120)
- **emit**: region{} block lowers to bump-arena scope + deep-copy-out (refs #120)
- **runtime**: deep-copy-out + arena constructors for region lowering (refs #120)
- **typer**: region{} surface + side-table on normal-alloc lowering (refs #120)
- **runtime**: bump-arena primitive + sentinel decref-no-op for opt-in regions (refs #120)
- **refinements**: contract violation panic shows the offending value (#737)
- **refinements**: contract violation panic shows the offending value

### Fixed

- **ci**: namespace test-llvm/test-run build artifacts to kill a -j race
- **typer**: let a root fn shadow a same-signature stdlib export (#748)
- **emit**: resolve module-body self-calls to their own module (#748)
- **runtime**: non-cell-pool variant alloc uses libc malloc, not the slab
- **build**: link -lm in test-perceus-issue350 (fmod, Linux)
- **emit**: LLVM proto-impl shim honours the per-param unbox mask
- **emit**: O(1) stack for TCO loops + TRMC lowering on LLVM backend
- **emit**: collect kind-1 binders inside record sub-patterns
- **runtime**: mint Exited/Signaled as kind-1 raw i64 slots
- **emit**: payload-ctor table read tag from wrong EV field
- **stdlib**: use string_length in string.kai char_count test to avoid list.length collision
- **stdlib**: make list.map/filter/flat_map tail-recursive so they don't overflow the fiber stack
- **typer**: attribute prelude test blocks to their module in modular-typecheck partition
- **emit**: gate TRMC rewrite to C backend; LLVM falls back to recursion
- **runtime**: variant slots via kai_var_slots macro, not FAM-in-union
- **fnreg**: classify arity-0 scalar-return fns as unboxed candidates
- **runtime**: mint Process Exited/Signaled with boxed Int slot
- **emit**: module-qualify mono node struct names to avoid C collision
- **parse**: multi-arg match drops dead wildcard on irrefutable column
- **typer**: heterogeneous binop result takes the impl's return, not Self
- **emit**: LLVM backend threads per-param raw mask through the UFn convention
- **typer**: defer field access on an unresolved receiver instead of guessing UFCS
- **typer**: bind generic effect op payload to declared row's ty_args
- **emit**: LLVM backend handles mixed raw-param / boxed-return signatures
- **fnreg**: disqualify any lambda-bearing body from param unboxing
- **emit**: borrow-unwrap must use outer ty — Real read as Int produced garbage
- **runtime**: wrap variant FAM in a struct — C99 forbids a bare FAM in a union
- **runtime**: UB-free node-size via offsetof, not (KaiValue*)1 trick
- **emit**: mixed-sig thunk tagged-Int read + switch-default boxed alias
- **perceus**: tagged-Int safety across runtime + test harness paths
- **emit**: route all Int unbox sites through kai_intf (tagged-Int)
- **perceus**: gate variant reuse on flat + diagonal slots

### Changed

- **emit**: i64-inline variant Int slots (kind-1) with raw binders
- **unbox**: thread CtorIntSlots map through the unbox pass (no-op)
- **runtime**: hint kai_intf immediate path, keep bignum branch sound
- **emit**: single-store TRMC reuse — skip donor-identity slots
- **emit**: fix nested reuse-token donate needle (Koka 2-of-3 rotation reuse)
- **emit**: direct slot stores into reused cell in TRMC step (Koka shape)
- **runtime**: inline kai_check_unique, drop redundant singleton guard
- **emit**: reuse-variant arm binds read hoisted sub-deref local
- **emit**: elide kai_internal_dup on Int slots in TRMC rebuild
- **emit**: hoist shared nested sub-derefs across match arms (decision-tree CSE)
- **emit**: drop dead non-exhaustive panic when match has a catch-all
- **emit,runtime**: nullary ctor ident via kai_enum_by_tag array load
- **runtime**: hoist slot-mask lookup out of kai_free_value loop
- **fnreg**: unbox scalar-return fns regardless of param boxedness
- **runtime**: slab-allocate variant blocks, never free individually
- **runtime**: inline kai_incref, symmetric with the decref split
- **runtime**: inline kai_decref fast path, out-of-line the free
- **emit**: drop redundant slotmask register from in-place reuse arm
- **emit,runtime**: register payload-ctor name/mask at startup, inline kai_variant_u_fast
- **runtime**: no-zero variant alloc in kai_variant_u_fast
- **runtime**: drop redundant slotmask register from kai_variant_at
- **emit**: direct enum tag in reuse rebuild, skip singleton round-trip
- **runtime**: inline kai_int fast path, NOINLINE only the bignum tail
- **emit**: inline kai_variant_u_fast for primitive-slot ctors
- **typer**: consolidate Reader.get->ask remap; document index dispatch
- **typer**: attribute prelude builtin effects via scheme row, drop name table
- **runtime**: name copy-pasted IO/net buffer and limit literals
- **runtime**: replace copy-pasted 4096 path buffers with KAI_PATH_BUF
- **stage2**: pipe main's CLI entry instead of nested calls
- **emit**: direct enum-tag store + raw-bool if-condition (kill primitive boxing)
- **emit**: borrow node-field Int in direct comparison, strip redundant dup
- **perceus**: borrow-pure unique branch for linear rebuilds (Koka move model)
- **perceus**: reuse inner cell too in balance rotations (Koka 2-of-3)
- **perceus**: reuse outer cell in nested-pattern rebuilds (rb-tree balance)
- **runtime**: Koka-packed 8-byte header — variant node 80B to 48B
- **emit**: direct Int comparison reads operands raw, no box round-trip
- **emit**: store variant Int slots as tagged values, not raw int64
- **perceus**: full RC discipline for mixed-signature fns (reuse + wall win)
- **unbox**: mixed boxed/raw signature unboxing, composed with TRMC+reuse (WIP)
- **emit**: emit flat per-ctor structs for sum types (Koka mould, additive)
- **emit**: direct Int order-comparison (skip boxed kai_op_lt/gt/le/ge)
- **runtime**: FAM variant blocks — inline payload slots (Koka mould)
- **emit**: enum-as-int slot representation (Koka enum, C backend)
- **perceus**: consume-map + tl-gated cons-overwrite (rb-tree RSS 38.6xC -> 2.29xC)
- **perceus**: Koka arm-binder move + linear reuse-token (rb-tree 6.2xC->4.4xC wall)
- **perceus**: Koka bind-borrow + arm-top reuse for pure modulo-cons arms (rb-tree incref 96M->86M)
- **perceus**: Koka tagged-Int + reuse-token + borrow (rb-tree 14.78xC -> ~5xC) (#741)
- **perceus**: reuse-token for typed cells + drop the diagonal gate
- **perceus**: Koka reuse-token in TRMC step (drop_reuse + alloc_at)
- **perceus**: Koka tagged-Int value representation in stage2 runtime
- **runtime**: rb-tree 16.6x -> ~10x C via allocator free-list + 1:1 variant reuse

## v0.86.1 (2026-05-30)

### Fixed

- **examples**: default_polymorphic must not redefine stdlib Default impls
- **emit**: boxed shim for arity-0 Default + audit protocol impls (#736)
- **emit**: boxed shim for arity-0 Default + audit all protocol impls

## v0.86.0 (2026-05-30)

### Added

- **runtime**: RC-traffic counter + Phase 1.B.1 borrow-flip finding
- **perceus**: cons-head borrow-safe classifier (Phase 1.B.1 infra)
- **perceus**: cons-head raw-safe use-analysis (Phase 1.B.0)

### Fixed

- **emit**: register boxed shim for unboxed builtin protocol impls (#732)
- **emit**: register boxed shim for unboxed builtin protocol impls
- **tooling**: build kai-pkg/kai-lsp helpers atomically — kill parity fan-out race

### Changed

- **typer**: precompute effect-op map for coverage walk (#735)
- **typer**: precompute effect-op map for coverage walk (drop per-EHandle rescan)
- **typer**: unify name-collision validators into one parametric walker (#733)
- **typer**: unify name-collision validators into one parametric walker
- **runtime**: widen small-int cache to [-65536,65535] (Phase 1.A)
- **typer**: inf_scan_uses_* O(n^2) to accumulator
- **emit**: introduce EmitCtx record

## v0.85.1 (2026-05-28)

### Fixed

- **emit**: dense user-type head tags — nested Eq/Ord dispatch + v2h tag indexing
- **typer**: == / != / < / > / <= / >= honour custom Eq/Ord impls (root type)
- **emit**: mirror variant reuse-in-place into LLVM backend (restore C↔LLVM parity)
- **perceus**: unblock variant reuse-in-place (EModCall recognition + immortal-tag exclusion)

### Changed

- **stage0**: flatten emit.c's worst cognitive functions
- **stage0**: split parser into parser.c + parser_expr.c (both C-)
- **stage0**: flatten parser dispatchers to cut cognitive load
- **stage0**: flatten high-cognitive functions in check and lexer
- **stage0**: split parse_primary and decode_char
- **stage0**: decompose parse_pattern and parse_type_decl
- **stage0**: split check_node and kai_lex dispatchers
- **stage0**: replace name switches with enum-indexed tables
- **typer**: drop unused cmp-sugar scaffolding (synth_cmp_proto_eq/ord)

## v0.85.0 (2026-05-27)

### Added

- **runtime**: string_hash + real_bits builtins, wrapping Int arithmetic (refs #373)
- **emit**: scalar function signatures in the LLVM backend (closes #718, refs #622)
- **runtime**: add kaix_default_* forwarders for File/Stdin/Process/Env/Signal (refs #622)
- **emit**: implement TCO in the LLVM backend via tcrec sentinel (closes #706)

### Fixed

- **stdlib**: correct Hashable — string_hash, Real impl, multiplicative variant mix (closes #373, refs #374)
- **typer**: resolve shared protocol op-names by receiver type (closes #546)
- **emit**: borrow check-clause params under Perceus so string-op bodies don't SIGTRAP (closes #697)
- **desugar**: @cap inside string interpolation resolves in the enclosing scope (closes #672)
- **runtime**: honor variant slot_mask in kaix_variant_arg under LLVM (refs #622)
- **emit**: install Cancel pad + unwind on continuation-discard under LLVM (refs #622)
- **emit**: correct clause-capture env rebind + continuation resume under LLVM (refs #622)
- **emit**: resolve @var to the correct State evidence frame under LLVM (refs #622)
- **runtime**: add kaix_evidence_lookup_node_by_id LLVM mirror (refs #622)
- **emit**: re-root nested record sub-patterns in LLVM destructuring (refs #622)
- **emit**: install File/Stdin/Process + user-effect default handlers under LLVM (parity lane B, refs #622)
- **emit**: drop outgoing param-slot value on LLVM TCO back-edge (closes #709)
- **emit**: decode \xNN hex escapes in LLVM string literals (closes #618, refs #622)
- **perceus**: walk UFn fn bodies so boxed locals keep dup/drop discipline (closes #703)
- **emit**: dedup @eff.disp.name globals across emit phases
- **emit**: reuse phi references nonexistent entry block

### Changed

- **build**: compile kaic2 at -O2 (2.4x faster self-compile)
- **emit**: single-source the tcrec sentinel wire format in emit_shared

## v0.84.0 (2026-05-25)

### Added

- **infer**: extract HM typer + bidirectional inference + dumps into compiler/infer.kai (issue #677 phase 1n1)
- **refinements**: extend predicate-aware violation messages to EReal / EStr / EChar (#86)
- **stage2**: flip to package layout — kai.toml + main.kai + compiler/ (issue #677 phase 1c)
- **stage2**: bundle infrastructure for issue #677 phase 1

### Fixed

- **runtime**: dispatch user Cancel handler on sibling-initiated cancel (#682)

### Changed

- **stage2**: extract cli + driver into compiler/driver.kai, reduce main.kai to fn main() (issue #677 phase 1s)
- **emit**: extract C emitter + TCO into compiler/emit_c.kai (issue #677 phase 1r)
- **emit**: rewire emit_llvm.kai onto compiler.emit_shared, delete lvm_* mirrors (issue #677 phase 1r)
- **emit**: sink backend-shared lowering layer into compiler/emit_shared.kai (issue #677 phase 1r)
- **monomorph**: extract m4c monomorphisation pass into compiler/monomorph.kai (issue #677 phase 1n2)
- **emit**: extract LLVM backend into compiler/emit_llvm.kai (issue #677 phase 1q)
- **protocols**: extract m12.8 protocol system into compiler/protos.kai (issue #677 phase 1p)
- **perceus**: extract Perceus RC pass into compiler/perceus.kai (issue #677 phase 1n4)
- **unbox**: extract unboxing pass into compiler/unbox.kai (issue #677 phase 1n3)
- **unbox**: pre-sink fn registry + use scanner into compiler/fnreg.kai (issue #677 phase 1n3)
- **ast**: sink ProtoImplReg + 4 sibling types into compiler/ast.kai (issue #677 phase 1n0)
- **stage2**: extract AST desugar passes into compiler/desugar.kai
- **stage2**: extract module system into compiler/modules.kai
- **stage2**: extract cache codec + AST serde into compiler/cache.kai
- **stage2**: extract kai fmt into compiler/fmt.kai + module tests (issue #677 phase 1j)
- **make**: run the five costly stage2 dump targets under -j5
- **ci**: parallelise tier1 fixture-loop test scripts via xargs -P
- **stage2**: extract name resolution into compiler/resolve.kai + module tests (issue #677 phase 1i)
- **stage2**: extract the parser into compiler/parse.kai + module tests (issue #677 phase 1h H2)
- **stage2**: extract refinement-discharge engine into compiler/refinements.kai + module tests (issue #677 phase 1h H1)
- **stage2**: extract low-level util helpers into compiler/util.kai + module tests (issue #677 phase 1h H1a)
- **stage2**: parse extraction pre-flight + H0 surface cleanup (issue #677 phase 1h)
- **stage2**: un-pub audit on compiler/{chars,diag,lex,ast,intervals}.kai (issue #677 follow-up)
- **stage2**: extract integer interval lattice into compiler/intervals.kai (issue #677 phase 1g)
- **stage2**: extract AST data model + semantic Ty/Row into compiler/ast.kai (issue #677 phase 1f)
- **stage2**: extract lexer into compiler/lex.kai + module tests (issue #677 phase 1e)
- **stage2**: extract diagnostics into compiler/diag.kai (issue #677 phase 1d)
- **stage2**: finish chars extraction and retire orphan compiler.kai
- **stage2**: extract char primitives into src/chars.kai (issue #677 phase 1b)

## v0.83.3 (2026-05-23)

### Fixed

- **emit**: LLVM impl-table bitcast carries the impl's actual arity

## v0.83.2 (2026-05-23)

### Fixed

- **runtime**: line-buffer stdout (#678) + cancel reaches reactor-parked fiber (#679)

## v0.83.1 (2026-05-23)

### Fixed

- **perceus**: align skip-set across perceus boundary + retarget mono self-calls (#680)

## v0.83.0 (2026-05-23)

### Added

- **emit**: impl-table registration + LLVM dispatch shim for protocols
- **emit**: C-backend runtime dispatch shim for protocol dispatcher
- **runtime**: add impl-table hashmap + head-type tags for protocol dispatch
- **emit**: emit atom-style global variant tags across all stages

### Fixed

- **emit**: skip dispatcher-marker ETodos from hole register + lane retro
- **runtime**: align hardcoded variant tags with the atom-style convention

### Changed

- **emit**: flip LLVM match dispatch to variant_tag == N
- **runtime**: drop kai_variant, keep kai_variant_u as the only ctor
- **emit**: flip match dispatch from strcmp to variant_tag == N

## v0.82.0 (2026-05-21)

### Added

- **test**: auto-discover tests/ directory in package mode
- **fmt**: fill all unsupported arms — kai fmt covers full kaikai surface

### Fixed

- **emit**: restore `unfilled hole:` colon in runtime panic message
- **make**: add --path ../stdlib to three ASAN targets

### Changed

- **perceus**: activate branch-aware dup elimination (#599)
- **perceus**: add linear-consumer check and TCO alignment for #599
- **perceus**: land branch-aware dup infrastructure (stubbed)

## v0.81.0 (2026-05-21)

### Added

- **cli**: kai info — man/info-style language reference
- **ci**: BinSerialize Tier 2 perf gate (closes #489)

## v0.80.0 (2026-05-20)

### Added

- **runtime**: R4 reactor — Signal.await() parks the fiber (closes #671)
- **ci**: package-mode harness — close the package-consumer blind spot (closes #569)

### Fixed

- **release**: strip .github/workflows from public mirror overlay

## v0.79.0 (2026-05-20)

### Added

- **lsp**: surface unfilled holes as warning diagnostics

## v0.78.0 (2026-05-20)

### Added

- **driver**: expose --diags-json / --effects-json / --library-mode via kai build

## v0.77.1 (2026-05-20)

### Fixed

- **holes**: include location + inferred type in unfilled-hole panic

## v0.77.0 (2026-05-20)

### Added

- **lsp**: completion + signatureHelp (issue #447 v3)

## v0.76.1 (2026-05-20)

### Fixed

- **lsp**: normalize file:// URIs via realpath (issue #447)

## v0.76.0 (2026-05-20)

### Added

- **lsp**: goto-def + publishDiagnostics + documentSymbol (issue #447)

## v0.75.1 (2026-05-20)

### Fixed

- **release**: include kai-lsp binary in release tarball (issue #447)

## v0.75.0 (2026-05-19)

### Added

- **lsp**: hover-only Language Server v1 (issue #447)

## v0.74.2 (2026-05-19)

### Fixed

- **perceus**: suppress synthetic pcs identifiers from lambda captures
- **examples**: unblock 3 fixtures broken by Hanga Roa surface changes

## v0.74.1 (2026-05-19)

### Fixed

- **stdlib**: rewrite json_decode as an iterative state machine

## v0.74.0 (2026-05-19)

### Added

- **stdlib**: json drilling helpers + http auto-dechunk; slim weather demo

## v0.73.1 (2026-05-19)

### Fixed

- **runtime**: KAIKAI_STDLIB_PATH env override unblocks installed kaikai

## v0.73.0 (2026-05-19)

### BREAKING CHANGE

- any record field a downstream module reads must be
explicitly public (default today). Existing code unaffected because
priv is opt-in; no existing fields change visibility unless the user
adds `priv` to them.

### Added

- **typer**: post-typing walker enforces priv field privacy + 3 negative fixtures
- **typer**: priv keyword for record fields, default public
- **typer**: per-module duplicate-decl validation at load time
- **typer**: refinement predicates accept EModCall for pure-set ops
- **typer**: #derive(Ord) synthesises cmp + min + max
- **typer**: extend validate_pub_access to walk decl signatures
- **typer**: validate_module_pub_signatures — intra-module pub leak gate
- **typer**: validate_unit_refs hygiene pass — intra-module declared scope
- **compiler**: retire --prelude, hard-code the core module set
- **driver**: package-aware build with .  ./...  and kai.toml entry field (closes #658)
- **stdlib**: qualified-call migration — batch B4 (encoding + uuid + regexp + protocols + secure_random + net/http + money doc)
- **stdlib**: qualified-call migration — batch B3 (array + collections + path)
- **stdlib**: qualified-call migration — batch B2 (math + numeric)
- **stdlib**: qualified-call migration — batch B1 (file, spawn, log)

### Fixed

- **tools**: migrate kai-pkg to canonical toml + file API post-Hanga Roa
- **unbox**: resolve UFn classification by (name, module) not name alone
- **resolver**: canonicalise paths via realpath so core + import dedup
- **stdlib**: close 4 same-module dup/missing-import bugs surfaced by validator
- **diag**: --dump-intervals filters to target-file decls only
- **typer**: coverage walker reads effects from whole program, not module partition
- **typer**: vpa signature walker honours tparam scope to dodge variant clashes
- **stdlib**: drop stray .kai.tmp files left by helper script
- **stdlib**: restore fixture imports after --prelude retirement (partial)
- **typer**: post-typer dispatch honours local shadow over protocol op
- **typer**: reject unbound type variables in fn signatures (closes #534)

### Changed

- **typer**: modular per-module typecheck with home-bucket partition
- **typer**: TyCon carries module_origin, unification is strict
- **typer**: module_origin on DType, RecInfo, SumInfo; rerank by home_mod
- **compiler**: remove module_legacy_prefix dead code
- **stdlib,compiler**: kill the legacy-prefix fallback (MAGIC GONE)
- **stdlib**: canonical-only net/http surface (20 ops)
- **stdlib**: canonical-only int + real-remaining + array + spawn
- **stdlib**: canonical-only surface for fx + decimal + money
- **stdlib,compiler**: canonical-only regexp surface + private hex helper renames
- **stdlib**: canonical-only surface for set/queue/base64/hex
- **stdlib**: canonical-only surface for 9 m14-followup modules

## v0.72.1 (2026-05-16)

### Added

- **driver**: kai build uses kai.toml package name as the default output

## v0.72.0 (2026-05-16)

### Added

- **driver**: infer entry point from cwd when no file is named

## v0.71.0 (2026-05-16)

### BREAKING CHANGE

- programs that relied on the implicit LLVM default
now build with the C backend unless they pass --backend=llvm or set
KAI_BACKEND=llvm. The runtime behaviour is identical; only the
codegen path changes.

### Added

- **driver**: default backend is c, llvm is opt-in until Orongo

## v0.70.0 (2026-05-16)

### Added

- **edition**: flip default edition tongariki → hanga-roa
- **typer**: pure named functions auto-generalize over effect rows (closes #645)

### Fixed

- **typer**: arity- and field-aware record lookup (Path 1, closes #648)
- **typer**: same-arity private types use module-mangled names (closes #647)
- **typer**: constructor overloading at use sites (Plan B, closes #644)
- **ci**: release.yml publish-source produces self-consistent mirror

## v0.69.0 (2026-05-16)

### Added

- **stdlib**: core.string drop_prefix / drop_suffix (closes #632)

### Fixed

- **typer**: private types in prelude no longer leak into user scope (closes #643)
- **ci**: xargs subshell must be bash, not sh — export -f invisible to dash

## v0.68.1 (2026-05-16)

### Fixed

- **ci**: bash shebang for test-backend-parity — dash rejects export -f
- **stdlib**: os/time fixtures use import; drop from default preludes (closes #617)
- **stdlib**: http fixtures use import net.http; drop from default preludes (closes #631)
- **driver**: validate edition in kai.toml early with a typed diagnostic (closes #637)

## v0.68.0 (2026-05-16)

### Added

- **stdlib**: http_follow + redirect policy for net.http (closes #357)
- **runtime**: Phase R2 reactor — TCP sockets park the fiber (closes #630)
- **stdlib**: map round-out + qualified migration + pipe compatibility (closes #613)

### Fixed

- **typer**: alias instantiation with row variable + concrete row (closes #624)
- **stdlib**: map_pipes package layout + Tree no longer pub (closes #625)

### Changed

- **ci**: parallelise backend-parity sweep with xargs -P

## v0.67.0 (2026-05-15)

### Added

- **ci**: tier1-backend-parity gate every fixture on C and LLVM
- **runtime**: Phase R3 reactor — stdin parks the fiber (closes #620)
- **compiler**: --edition flag + pipe dispatch gate (refs #603)
- **driver**: kai.toml edition field load-bearing + cache partition (refs #603)

### Fixed

- **stdlib**: println declares Unit / Stdout (was Unit / Console) (closes #623)

## v0.66.0 (2026-05-15)

### Added

- **runtime**: Phase R1 reactor — file + sleep + process park the fiber (closes #611)

## v0.65.0 (2026-05-15)

### Added

- **stdlib**: HTTP server-side parse/serialize helpers (closes #605)
- **typer**: convention-based pipe dispatch via head-owner cache (closes #594)
- **lexer,parser**: #[...] attribute syntax migration (refs #608)

## v0.64.0 (2026-05-15)

### Added

- **driver**: kai.toml [unstable] opt-in flow into kaic2 (refs #602)
- **parser,typer**: #unstable annotation + import-site enforcement (refs #602)

## v0.63.1 (2026-05-15)

### Fixed

- **release**: include EDITION in tarball

## v0.63.0 (2026-05-15)

### Added

- **editions**: adopt stability without stagnation — Tongariki edition pinned

## v0.62.0 (2026-05-15)

### Added

- **typer**: boundary tagging — synth decls carry module_origin (closes #597)

## v0.61.0 (2026-05-14)

### Added

- **cache**: batch shasum + default KAI_PRELUDE_CACHE=1 (closes #592)
- **cache**: KAB2 binary on-disk format (refs #592)

## v0.60.0 (2026-05-14)

### Added

- **cache**: bin/kai cache hit/miss + sha256 + atomic write (refs #452)
- **cache**: kaic2 --prelude-cache + --emit-prelude-cache (refs #452)

### Fixed

- **cache**: avoid prelude-name shadowing in ECall/TyFn arms (closes #585)

### Changed

- **cache**: Phase A.0 stdlib cache complete — infrastructure-ready, wire-format flip pending (closes #452)

## v0.59.1 (2026-05-14)

### Fixed

- **cache**: avoid prelude-name shadowing in ECall/TyFn arms (closes #585)

## v0.59.0 (2026-05-14)

### Added

- **perceus**: variant payload unboxing — Int/Real slots inline (refs #440)
- **runtime**: variant slot abstraction — groundwork for unboxing (refs #440)

### Fixed

- **perceus**: reuse-variant fallback to typed alloc when ctor unboxes (refs #440)
- **runtime**: mint Exited/Signaled with typed Int slot (refs #440)

## v0.58.1 (2026-05-14)

### Fixed

- **emit**: LLVM backend installs Link + Monitor default handlers (closes #587)

## v0.58.0 (2026-05-14)

### Added

- **cache**: AST record serdes — Phase A.0 step 2 (refs #452)

## v0.57.1 (2026-05-14)

### Fixed

- **emit**: install Cancel default handler in LLVM backend (closes #582)

## v0.57.0 (2026-05-14)

### Added

- **cache**: KAB1 header + low-level hex byte-buffer helpers (refs #452)

### Fixed

- **cache**: rename CacheReadLine ctor RL → CRL to avoid RowLabel collision (refs #452)

## v0.56.6 (2026-05-14)

### Changed

- **typer**: collect_program_data seeds working tables from inherited delta (refs #574)
- **typer**: typecheck_program folds typecheck_module per segment (refs #574)

## v0.56.5 (2026-05-14)

### Fixed

- **emit**: LLVM backend installs Spawn default handler in kai_main (closes #570)

## v0.56.4 (2026-05-13)

### Fixed

- **emit**: pass full LamInfo table to every llvm body emission (closes #571)

## v0.56.3 (2026-05-13)

### Fixed

- **kai**: add manifest dir to search paths for intra-package imports (closes #567)

## v0.56.2 (2026-05-13)

### Changed

- **typer**: make typecheck_module the typer entry point, infer_program_with_protos a thin wrapper (refs #460)
- **typer**: extract collect_program_data from infer_program_with_protos (refs #460)
- **typer**: split build_ty_env into seed + per-module (refs #460)
- **typer**: introduce ModuleEnvDelta and typecheck_module API (refs #460)

## v0.56.1 (2026-05-13)

### Fixed

- **typer**: privacy check preserves home attribution across import chains (closes #565)
- **typer**: refinement type aliases support subtyping to base (closes #449, closes #505)
- **typer**: Actor[T] row absorption with nested with_mailbox (closes #532)
- **release**: use TAP_PAT for cross-repo gh API calls

## v0.56.0 (2026-05-13)

### Added

- **emit,examples**: default-handler install for user-declared effects (refs #558)
- **typer**: default block coverage check (closes #557)
- **language**: $extern_handler intrinsic + Cont reserved type (closes #556)
- **parser**: accept default { } block in effect declarations (refs #533)

### Changed

- **typer,emit**: remove parallel default-handler shadow lists (refs #558)
- **emit**: remove hardcoded default_<eff>_shims/setup family (refs #558)
- **emit**: unify default_setups_for / default_shims_for on AST path (refs #558)
- **stdlib**: migrate Fail default to source-level default block (refs #558)
- **stdlib**: migrate Mutable default to source-level default block (refs #558)
- **stdlib**: migrate Cancel + Link + Monitor + Spawn defaults to source-level default blocks (refs #558)
- **stdlib**: migrate Stderr + Stdin defaults to source-level default blocks (refs #558)
- **stdlib**: migrate Process + Log + Signal defaults to source-level default blocks (refs #558)
- **stdlib**: migrate Env + File defaults to source-level default blocks (refs #558)
- **stdlib**: migrate Clock default to source-level default block (refs #558)
- **stdlib**: migrate NetTcp default to source-level default block (refs #558)
- **stdlib**: migrate SecureRandom default to source-level default block (refs #558)
- **stdlib**: migrate Random default to source-level default block (refs #558)
- **stdlib**: introduce builtin_default_block_for helper (refs #558)

## v0.55.0 (2026-05-13)

### Added

- **resolver**: detect import cycles with in_progress stack (closes #538)

### Fixed

- **llvm**: wire stdlib mailbox runtime bindings (closes #523)
- **llvm**: wire stdlib/math real_* libm bindings (closes #522)
- **llvm**: qualified EModCall never falls back to prelude shortcut (closes #524)
- **typer**: protocol ops resolve inside string interpolation (closes #443)
- **typer**: reject duplicate effect / const / axiom decls (closes #543)
- **typer**: validate impl methods against protocol declaration (closes #535)
- **typer**: reject duplicate bindings + duplicate arms in patterns (refs #534)

## v0.54.3 (2026-05-12)

### Fixed

- **parser**: validate FFI surface — require /Ffi + C-ABI types (refs #536)
- **typer,driver**: reject dup fn decls + non-zero exit on missing imports (refs #538)
- **typer**: map args / exit to their effect labels (refs #537)
- **typer**: Mutable masking via callee-row consultation; close subtyping silent contract
- **stage2**: annotate #517 handle-validation helpers with Console+File
- **typer**: handle block validates residual effects + clause shape (closes #517)
- **typer,stage2**: retrofit transitive effect-row propagation (refs #528)

## v0.54.2 (2026-05-12)

### Fixed

- **typer**: propagate effect demands through qualified op calls (closes #516)
- **typer**: reject type-name collisions across module boundaries (closes #518)

## v0.54.1 (2026-05-12)

### Fixed

- **emit**: declare fs/file runtime symbols in LLVM IR prologue (closes #513)

## v0.54.0 (2026-05-12)

### Added

- **typer**: enforce `pub` at module + prelude boundaries (closes #510)

### Fixed

- **examples**: mark prelude-loaded helpers `pub` (refs #510)
- **stdlib**: add `pub` to cross-module helpers exposed by user fixtures (refs #510)

## v0.53.1 (2026-05-11)

### Fixed

- **release**: ship kai-pkg binary in release tarball + manifest smoke test (closes #512)
- **typer**: unwrap DDerive in module export collector (closes #503)

## v0.53.0 (2026-05-11)

### Added

- **driver**: default to LLVM backend when clang is in PATH
- **emit**: close LLVM emitter gaps for full stdlib support
- **build**: LLVM static integration prep for L3 in-process linking (L0)
- **driver**: bin/kai build --backend=llvm flag (L1 of LLVM-direct, refs DoD #6)

## v0.52.0 (2026-05-11)

### Added

- **driver**: bin/kai build accepts --holes / --holes-json flags
- **typer**: collectable structured Diagnostics for m11 T1-T5
- **stdlib**: fs.file.read_bytes / write_bytes return / accept Array[Byte]
- **compiler**: register file_read_bytes / file_write_bytes signatures with Array[Byte]
- **runtime**: file_read_bytes / file_write_bytes use Array[Byte] (boundary fix for #488)
- **typer**: extend def_at to resolve local bindings (issue #484)
- **compiler**: register file_read_bytes / file_write_bytes (refs #482)
- **runtime**: file_read_bytes / file_write_bytes primitives (refs #482)
- **typer**: m11 v1.x diagnostic templates 4 (wrong arity) + 5 (missing effect)
- **compiler**: extend #derive(BinSerialize) for collections/Char
- **stdlib**: BinSerialize combinators for List/Option/Char
- **compiler**: derive_binserialize_impl for records and sums (closes #459)
- **stdlib**: add BinSerialize protocol for cursor-based binary serialization
- **stdlib,compiler**: expose u8 prelude names + Byte alias
- **typer,runtime**: u8 nominal primitive — typer + runtime scaffolding
- **stdlib**: add option.first_some for N-way pure Option fallback
- **typer**: library mode — typed AST + span queries (closes #454)
- **runtime**: prelude_read_bytes for stdin byte-oriented I/O (closes #453)
- **stdlib**: fs.dir.{list_dir,create_dir,remove_dir,walk} runtime + public surface (closes #344)

### Fixed

- **typer**: distinguish Actor[T1] vs Actor[T2] in effect-row dispatch
- **typer**: resolve module-qualified record literal types
- **parser**: accept qualified path before record literal opening brace
- **stdlib,compiler,runtime**: BinCursor + LLVM byte ops for tier1
- **runtime**: update int_to_u8 error strings to int_to_byte after rename
- **stdlib,compiler**: retype BinSerialize for nominal Byte
- **demos**: rename forth.show to forth.render to avoid Show[List[T]] shadow
- **demos**: prefer n-tuple sugar over explicit Pair record
- **demos**: mini_ledger uses official record-spread syntax

### Changed

- **stdlib,compiler**: BinSerialize uses Array[Byte] for O(1) buffer reads
- **typer,runtime,stdlib**: rename u8 primitive to Byte; add bidirectional list literal check
- **compiler**: convert if-elseif Char/Int cascades to exhaustive match (audit proposal 2)
- **compiler**: collapse test/bench/check Bool triple to BuildMode enum (audit proposal 5)

## v0.51.0 (2026-05-10)

### Added

- **typer**: m11 v1 diagnostic templates — type mismatch, non-exhaustive, unbound name (closes #445)
- **check**: shrinking — per-type halving + structural reduction (closes #438)
- **bench**: median + MAD + configurable iterations + warmup (closes #437)

### Fixed

- **typer**: count variant arms toward exhaustiveness on union match (closes #436)

## v0.50.0 (2026-05-09)

### Added

- **kai-pkg**: validate package name in kai init (closes #419)
- **stdlib**: export fs.file.{exists,delete,rename} wrappers (closes #423)

### Fixed

- **parser**: terminate arrow-lambda body at pipe operators (closes #422)
- **kai-pkg**: propagate kai.toml parse errors as non-zero exits (closes #420)
- **kai-pkg**: cache by SHA instead of ref slug (closes #421)
- **typer**: propagate declared return type into multi-clause case arms (closes #430)
- **kai-pkg**: make kai add atomic on git failure (closes #418)
- **compiler**: dedup imports against prelude modules (closes #425)

## v0.49.0 (2026-05-09)

### Added

- **parser**: multi-clause function bodies (case-led arms) (closes #415)

## v0.48.0 (2026-05-09)

### Added

- **driver**: git deps + lockfile + cache + transitive resolution (closes #405)
- **driver**: kai init/install/show + local-path deps (refs #405)
- **parser,typer**: add |? filter-pipe operator (closes #412)

## v0.47.0 (2026-05-09)

### BREAKING CHANGE

- kai repl is removed. Programs that ran via kai repl
must use kai run with a script file. kai watch is the closest
"evaluate on every save" workflow.

### Added

- **tools**: kai-pkg CLI skeleton (init + show) (refs #405)
- **stdlib**: toml decoder for package manifest subset (refs #405)
- **emit**: Phase 3 unboxing for all primitives at call boundaries (closes #383)
- **stdlib**: fx — currency conversion module (closes #365)

### Fixed

- **emit**: pipe + UFn callee emits raw args (closes #383 follow-up)

### Changed

- **emit**: skip redundant decref after __perceus_drop SExprStmt (refs #403)

## v0.46.0 (2026-05-09)

### BREAKING CHANGE

- dec_div returns Option[Decimal] instead of silent
dec_zero on division by zero. Direct callers must wrap with `match`
or `?`. money_divide_scalar's return type flips from Money to
Option[Money] for the same reason.

### Added

- **stdlib**: json surrogate pair encode/decode for non-BMP (closes #362)
- **stdlib**: fs/file exists/delete/rename + runtime primitives (closes #345)
- **typer**: warn on unused local bindings (closes #381)
- **stdlib**: array module + flip random.shuffle to O(n) Fisher-Yates (closes #366)
- **stdlib**: core.string — split/replace/pad_left/pad_right/lines/chars/is_blank (partial #338)
- **stdlib**: core.list — last/init/partition/split_at/span/chunk/windows/intersperse/enumerate/zip3/scan/group_by/find_map (closes #340)
- **stdlib**: add os/process public wrappers (closes #346)
- **stdlib**: add tuple helpers swap/map_fst/map_snd/map_pair/first/second/third (closes #348)
- **stdlib**: impl Rem for Real via fmod (closes #364)
- **stdlib**: json parse Real numbers (decimals + scientific) (closes #361)

### Fixed

- **stdlib**: dec_div returns Option[Decimal] (closes #363)
- **typer**: propagate expected type into if/else branches (closes #382)
- **typer**: expand placeholder desugar to top-of-arg expressions (closes #385)
- **parser**: accept trailing commas in list/record/tuple/call args (closes #386)
- **typer**: propagate expected type into match arms (closes #379)

## v0.45.0 (2026-05-08)

### Added

- **stdlib**: math/int — add log2 and div_mod (refs #347)
- **stdlib**: add libm bindings to math/real (sqrt, trig, exp/log, pow, atan2)
- **stdlib**: re-introduce string.concat now that resolver supports file-local precedence (closes #336)
- **stdlib**: expose string.length / slice / to_int as public wrappers (closes #332)
- **typer**: record spread sugar — `T { ...p, x: 10 }` for functional update (closes #326)
- **parser**: allow bare `...` and `..._` in list spread patterns (closes #328)
- **tco**: rule 3 precise per-call-site dropmask via side table (closes #92)

### Fixed

- **typer**: restore transparent aliases for type X = T (closes #376)
- **typer**: structured violation context for contract panics (refs #86)
- **perceus**: widen self-tail-call detection in arm-drop pass (refs #350)
- **perceus**: emit decref for matched scrutinee in tail-rebuild rotation arms (closes #350)
- **build**: link -lm so libm bindings resolve on Linux glibc
- **perceus**: emit exit-drops for SLet bindings with dup-detected pass-through
- **resolver**: file-local precedence for bare-name lookup in test/bench/check bodies (closes #335)
- **perceus**: extend tcrec rule 3 with single_use_is_borrow predicate (closes #92)
- **typer**: rewrite PVariantRecord to PRecord for record-alias names (closes #325)

## v0.44.1 (2026-05-07)

### Fixed

- **runtime**: bump KAI_IMMORTAL_VAR_BUCKETS 16384 -> 262144
- **perceus**: closure capture lifecycle — drop leak rate from 27.97% to 1.14%
- **test-runner**: exclude prelude-origin tests from `kai test <file>` (closes #318)
- **emit**: escape triple-quote string contents in C codegen (closes #311)
- **typer**: Real literals stay Real through binop typing (closes #312)
- **emit**: inject pre-goto _scr decref when match-arm tail is tcrec sentinel

### Changed

- **pipeline**: reorder perceus before tcrec — eliminate implicit coupling (Eric review 2026-05-06)
- **compiler**: remove redundant // integer-division operator (closes #315)

## v0.44.0 (2026-05-06)

### Added

- **runtime+emit**: per-leak-site attribution for KAI_TRACE_RC (DIAG for Perceus emitter discipline)
- **runtime**: nullary variant singletons (closes ~63% of leak in kaic2 self-compile)
- **typer+stdlib**: % operator overloading via Rem protocol
- **runtime**: per-call-site leak attribution for KAI_TRACE_RC (closes #296)
- **emit**: RC discipline for discards — Phase 2 of #293
- **emit**: nested record destructuring drops field temp + Phase 1 fixture
- **emit**: record field access + destructuring let RC discipline (#293 Phase 1)
- **runtime**: KAI_TRACE_RC strict alloc tracing for diagnostics (Track #2 of #291)
- **perceus**: typer-aware shape predicate enables variant + record reuse-in-place (closes #210)

### Fixed

- **typer+emit**: user effect shadows stdlib (closes #308)
- **runtime**: short-string interning for top-1 leak site (Lane FIX of Perceus)
- **runtime**: immortal-payload variant singletons

## v0.43.0 (2026-05-05)

### Added

- **stdlib**: Default protocol + 6 impls (closes #258)
- **stdlib**: polymorphic impls Show/Eq/Ord/Hash for [T]/Option[T]/Result[E,T] (closes #175)

### Fixed

- **emit**: track enclosing scope so closures capture shadowed names (closes #285)

## v0.42.0 (2026-05-05)

### Added

- **typer**: polymorphic impl bounded constraints (closes #174)

## v0.41.0 (2026-05-05)

### Added

- **typer+stdlib**: protocol P[a] dispatch tracks tparam arity (#180)
- **typer**: bidirectional Self inference from let-binding annotation (#180)
- **stdlib**: heterogeneous Complex arithmetic via P[a] (#180)
- **typer**: heterogeneous synth_binop dispatch via proto_impls (#180)
- **typer**: per-impl proto-arg names tracked in ProtocolReg (#180)
- **parser+ast**: accept protocol P[A] and impl P[T1,...] for U (#180)

### Fixed

- **driver**: bin/kai uses $STDLIB_ROOT for --path resolution (closes #279)

## v0.40.0 (2026-05-05)

### Added

- **typer**: := / @ sugar over Ref[T] (closes #275)
- **release**: macOS arm64 distribution tarball + GH Actions workflow

## v0.39.0 (2026-05-05)

### Added

- **parser**: complex literal i suffix (Phase 1 of #267)
- **parser**: positional record construction T { v1, v2 } (closes #266)
- **stdlib+typer**: Ref[T] in Mutable effect (closes #257)
- **parser+ffi**: extern "C" fn syntax + name override (closes #260, closes #261)
- **typer+stdlib**: operator overloading via protocols + Complex stdlib (closes #246, closes #245)

### Fixed

- **parser+typer**: scope-aware const desugar + DConst variant (closes #269)
- **typer+stdlib**: enforce Mutable for observable Array writes + Koka-style masking (closes #251, closes #252)

### Changed

- **typer+docs**: rename Unit kind to Measure (closes #253)

## v0.38.0 (2026-05-04)

### Added

- **parser+typer**: qualified types in signatures + qualified variant constructors (closes #232, closes #234)
- **typer+codegen**: minimal FFI via [<extern_c>] axiom
- **kai**: add watch + repl shell commands for live demo
- **typer**: UFCS dispatch for receiver.method(args) (closes #205)
- **perceus**: reuse-in-place for known-unique constructors (closes #118)
- **stdlib**: expand Result + Option API (closes #182)
- **typer**: || flat-map pipe + naming-convention dispatch (closes #201)
- **typer+codegen**: union upcast in unify_heads + narrowing-pattern codegen (issue #187 phase 4)
- **typer**: match-by-type + bind-narrowing patterns over TyUnion (issue #187 phase 3)
- **resolver**: construct TyUnion from type T = A | B declarations + D2 collision error (issue #187 phase 2)
- **typer**: lower Decimal<u> literals and unify <u>-decorated records (closes #162)
- **typer**: static interval propagation with alpha + operator + call-site (closes #83)
- **typer**: regex subsumption via shape-aware containment (closes #157)
- **typer**: hex and binary integer literals (closes #156)
- **typer**: regex sigil + matches refinement predicate (closes #85)
- **typer**: allow var/let in handler clause list (closes #95, #148)
- **typer**: n-tuple parser sugar (closes #154)
- **emit**: match fast path supports PBind catch-all (closes #91)
- **stdlib**: add SecureRandom effect + random_secure module
- **runtime**: add kai_default_securerandom_* (getrandom/arc4random)
- **stdlib**: close os.env / os.args layout gap (#127)
- **emit**: inline pow_int and idiv when operands are raw
- **stdlib**: add crypto/hash + crypto/mac (S2 #5)
- **stdlib**: add Log effect builtin + log module (S2 #7, closes #141)
- **runtime**: add kai_default_log_* (stderr + ISO 8601, issue #141)
- **stdlib**: add Process effect — POSIX subprocess primitives (#126)
- **stdlib**: net.http HTTP/1.1 client over NetTcp (Tier S1 lane #3)

### Fixed

- **typer+codegen**: cross-module pub axiom export + multi-candidate name narrowing (closes #244, closes #248)
- **perceus**: elide redundant TCO/dup interaction on cons accumulator (closes #212)
- **typer+stdlib**: filter ambig bare-name warning by root usage (closes #243)
- **typer**: guard pipe-dispatch EModCall on qualified-entry presence
- **typer**: bare-name + UFCS lookup narrows by argument/receiver type (closes #235)
- **kai**: resolve --path src_dir to absolute (closes #237)
- **typer**: legacy-prefix overrides for regexp + decimal modules (closes #237)
- **kai**: auto-discover sibling modules via --path entry-dir (closes #233)
- **typer**: revert pipe-rejection diagnostic strings to surviving aliases
- **typer**: restrict target DFn tagging to pub non-main exports
- **typer**: test-stdlib-core-intrinsic registers target in module table (closes #230)
- **typer**: EModCall lookup filters by qualifier (closes #219)
- **stdlib**: drop option. qualifier in result.kai cross-file tests (refs #203)
- **typer**: qualified-call resolver covers prelude + interpolation scopes (closes #216, closes #217)
- **perceus**: resolve pcs_rewrite_expr dup interaction so reuse-in-place fires (closes #209)
- **typer**: accept Decimal<u> UoM annotation in type parser (closes #158)
- **runtime**: unset KAI_TRACE_RC before bin/kai execs program (closes #81)

### Changed

- **stdlib**: retire 5 surviving list_* aliases (closes #227)
- **stdlib**: migrate char module to module-relative names (m14 phase 5, refs #203)
- **stdlib**: migrate result module to module-relative names (m14 phase 4, refs #203)
- **stdlib**: migrate option module to module-relative names (m14 phase 3, refs #203)
- **stdlib**: migrate string module to module-relative names (m14 phase 2, refs #203)
- **stdlib**: migrate list module to module-relative names (m14 phase 1, refs #203)
- **typer**: unions cleanup post-#187 (closes #197 #198 #199)
- **typer**: introduce TyUnion as internal representation, lower TySum (issue #187 phase 1)

## v0.37.0 (2026-05-02)

### Added

- **stdlib**: add core.list canonical higher-order helpers (#106)
- NetTcp v1 — byte-level TCP networking effect

### Fixed

- **sigharness**: add POSIX/glibc feature-test macros for usleep+kill
- **unbox**: demote let-bindings escaping into #{...} interp slot (R8 / #94)

## v0.8.0 (2026-04-29)

## v0.7.2 (2026-04-29)

## v0.7.1 (2026-04-29)

## v0.7.0 (2026-04-29)

## v0.6.0 (2026-04-28)

## v0.5.1 (2026-04-28)

## v0.5.0 (2026-04-28)

## v0.4.1 (2026-04-28)

## v0.4.0 (2026-04-28)

## v0.3.0 (2026-04-28)

## v0.2.2 (2026-04-28)

## v0.2.1 (2026-04-28)

## v0.2.0 (2026-04-28)

## v0.1.3 (2026-04-28)

## v0.1.2 (2026-04-28)

## v0.1.1 (2026-04-28)

## v0.1.0 (2026-04-28)

### Changed

- replace O(n²) char-by-char builders with string_slice
- apply tail-spread fast path to LLVM emitter
- cut kaic1 → stage2 from 113s/13GB to 0.8s/2.6GB
