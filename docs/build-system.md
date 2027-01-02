# Build system — Makefile structure & how to invoke the compiler

Practical map of the build. Read this before running the compiler or touching a Makefile — it removes the two recurring time-sinks: not knowing how to invoke the compiler, and getting lost in the recursive Makefiles.

## TL;DR — the commands you actually need

| You want to… | Command (from repo root) |
|---|---|
| Run / build a `.kai` program | `./bin/kai run <file.kai>` · `./bin/kai build <file.kai> -o <out>` |
| Rebuild the compiler after editing `stage2/compiler/*.kai` | `make kaic2-fast` (dev, needs an existing kaic2) · `make kaic2` (boots from the previous release, C) · `make KAI_LLVM=1 kaic2` (native) · `make kaic2 KAIC_BOOT=seed` (offline, `cc` only; see §KAIC_BOOT) |
| Full bootstrap from scratch | `make all KAIC_BOOT=seed` (`cc` → seed → `kaic2` → `bin/kai`; also builds the frozen `kaic0` → `kaic1`) |
| A compiler in a fresh worktree, in seconds | `tools/prebuilt-kaic2.sh seed` (see §Prebuilt kaic2) |
| Verify a change | the gates of §Before the first push · `make tier0` (fast) · `make tier1` (full, CI gate) |
| One backend-parity fixture | `tools/test-backend-parity.sh` (env-driven; see §parity) |
| Diff the backends over generated programs | `tools/progen-diff.sh <first-seed> <count>` (see `docs/testing-tiers.md` §Generated-program differential test) |

**Do NOT** call `kaic2` raw, pass `--path ../stdlib` by hand, or reconstruct a `cc … -I ../stage0` line from Makefile recipes. `bin/kai` does all of that. **Do NOT** compile `stage2/main.kai` as "the compiler" — it is a 33-line stub (see §package).

## `bin/kai` — the entry point

`bin/kai` is the `kai` binary, written in kaikai under `tools/kai/` and built by `make` (`make kaic2` and `make bin/kai` build it too; it is not checked in). It is the ONLY thing you should use to run/build kaikai code. It resolves, automatically:
- the stdlib path (`--path`),
- the backend (native by default since the Lane 1.5 flip; force with `--backend=c` or `KAI_BACKEND=c`),
- the `cc`/link step.

```
./bin/kai run hello.kai                  # build + execute, zero manual flags
./bin/kai build app.kai -o build/app     # just build
./bin/kai test ./...                     # walk every kai.toml, compile --test, run
```

A C-only `kaic2` prints `note: native backend unavailable … using the C backend` and falls back — harmless. Subcommands: `build`, `run`, `test`, `bench`, `check`, `typecheck`, plus `--holes-json` / `--diags-json` / `--effects-json` for structured output.

`./bin/kai typecheck <file.kai>` is the fast edit-loop answer to "does this compile?": it runs the full front-end (resolve + infer + protocol/kind/effect checks) and the checks of every instantiation, then stops — no codegen, no `cc`, no link, so it behaves identically on a C-only and a native `kaic2`. Diagnostics and exit code are identical to a build's, a bound violated at a concrete instantiation included (gate: `make test-check-parity`); errors that only surface in a backend subset gap are out of its scope by design, and the other report flags stop before monomorphisation. The JSON report flags ride it; `kai typecheck f.kai --diags-json` reports the same run as JSON, gated against the negative corpus by `make test-check-parity` (`tools/diags-json-parity.py`).

`kai build` and `kai run` build the debug profile unless a flag says `--optimized` or `--release`, or `KAI_PROFILE` names one (`docs/decisions/default-profile-debug-2026-12-31.md`). The Makefiles and the CI workflows export `KAI_PROFILE=optimized`, so their gates measure and check optimised programs; a gate that means another profile passes its flag.

The profile also says how many copies of generic functions a build makes (`docs/decisions/separate-compilation-2026-12-27.md` §The budget): `kai` passes `--copies release` or `--copies debug` to `kaic2`, and nothing for `--optimized`. `KAI_COPIES` names another policy: those three, `none` (only what a program cannot run without), `all` (no limit), or `<times>:<free>` to measure a pair of values.

### The kai binary (`tools/kai`)

Every command lives in the binary. It finds its installation from its own
path — `argv[0]`, searched on `PATH` when bare, symlinks followed — as
`<root>/bin/kai`: a checkout when `<root>` holds `stage0/` and `stdlib/`,
an installed prefix when it holds `libexec/kaikai/kaic2` and
`share/kaikai/stdlib/`. An unknown verb runs as a `kai-<verb>` plugin
from `tools/kai/plugins/` (installed: `libexec/kaikai/plugins/`; `upgrade`
lives there) or from `PATH` (`kai info install`). `tools/kai/Makefile`
builds it by driving `kaic2` directly; a checkout rebuilds it with `make
bin/kai` after editing `tools/kai/`, a release ships it as `bin/kai`. The
bootstrap never goes through it: the Makefiles keep invoking `kaic2` with
their own flags, and CI builds it from the restored `kaic2` in
`tools/ci-touch-build.sh`. In a checkout with no `kaic2` it runs `make -C
stage2 kaic2`, which boots it as §KAIC_BOOT says; an existing `kaic2` is
used as is. Gate: `make test-kai-cli`.

### The shared core cache

Every `bin/kai` build passes `--core-cache-dir` + `--toolchain-id` to
kaic2, enabling a persistent, content-addressed cache for the
auto-loaded stdlib core under `~/Library/Caches/kai/core/<toolchain-id>/`
(Linux: `~/.cache/kai/core/…`; `XDG_CACHE_HOME` honoured):

- **post-parse blobs** (KAB2, one per core module) — a warm build skips
  the core's lex+parse entirely;
- **the memo of the linked binary** and the other files a build of the
  package keeps, in a bucket of their own.

Objects are not here: the native backend keeps them in
[the store of units](#the-store-of-units).

The directory embeds the toolchain id (kaic2 mtime+size), so a rebuilt
compiler never reads another build's entries; entries are additionally
keyed on core source content + edition, so a stale hit is impossible —
any mismatch is a miss that falls back to the full compile. The first
build populates the cache. Knobs:
`KAI_CORE_CACHE=0` disables, `KAI_CORE_CACHE_DIR` moves the root,
`KAI_CORE_CACHE_STATS=1` prints per-layer hit/miss lines. Raw `kaic2`
invocations (Makefile gates, selfhost, parity) pass no cache flags and
are byte-for-byte unaffected. Fixtures: `examples/cache/emitc_*.sh` +
`corec_*.sh` (kaic2 invoked directly) and `wrapper_backend_hit_stats.sh`
(same gate through `bin/kai build`, C and native backends), run by
`make -C stage2 test-core-cache` (tier 1).

**Stats line contract.** With `KAI_CORE_CACHE_STATS=1`, kaic2 prints
one line per cache layer to stderr, prefixed `kaic2: <layer>: `. The
only layer wired to `--core-cache-stats` today is the core-parse
cache: `kaic2: core-parse-cache: hit (N modules)`, `kaic2:
core-parse-cache: miss (parsed N of M modules)`, or `kaic2:
core-parse-cache: off` (cache dir empty/unavailable). This line format
is a stable contract other tooling may grep for. `bin/kai` forwards
`--core-cache-stats` on every backend, including native, whose kaic2
stderr it otherwise captures to a file and only surfaces on failure — the stats line is re-emitted to the user's
stderr on success too so it is never silently swallowed there.

### The store of units

The native backend compiles one object for each *unit*, a module or a whole
import cycle (the core modules are one), and one for the *program unit*, which
joins them. They live in `<cache root>/units`, shared by every project
(`KAI_UNITS_CACHE_DIR` moves it). Four kinds of file:

| File | Holds | Its name is a digest of |
|---|---|---|
| `<key>.front` | the digest of a unit's text, what it shows to the others, what it was answered, the warnings of its code, and the name of its `.unit` | the kind of build, the unit's name and files, and what the build made of its test blocks |
| `<key>.unit` | the record of the object: what the unit asked of the others with the answers, and what it tells them | the unit's typed code and the kind of build |
| `<key>.o`, `.o.sum` | the object and its digest | the unit's typed code, the kind of build and the answers it got |
| `runtime/<key>.o` | the runtime owner object | its sources, flags, C compiler and target |

The units to compile go through the back half a batch at a time, in import
order, and `KAI_NATIVE_JOBS` threads verify, optimise and emit the objects of
a batch while the next is prepared. `kai` sets it to the compile slots it
holds. The objects do not depend on it.

The *kind of build* is the compiler, the edition, the target, the copy policy
and every `KAI_*` variable the emitter could read (`object_env.kai`).

- **A clean unit is read as its interface.** `unit_plan.kai` tells, before any
  pass reads code, the units whose text, imports and answers are what they were
  when their object was written. The bodies of their declarations are dropped,
  so no pass looks at them, and their objects are linked as they are. When a
  later pass finds that a unit's answers changed after all, the front end runs
  again with that unit whole.
- **Some units are always read whole:** the one with the root file, and one that
  gave a warning, so that it gives it again.
- **An edit compiles** the unit edited, and the units that use what changed in
  what it shows: a signature, a generic function, a small leaf. The test is
  `tools/random-edits.py --objects`: after each edit the objects equal those of
  an empty store, byte for byte.
- **A damaged object is noticed** by its digest and made again. Files are
  written under another name and renamed, so builds share the store without a
  lock. A store that cannot be written is still read.
- **These builds keep nothing:** `--coverage`, `--kir-verify`, and `kaic2`
  called with no `--toolchain-id`.

`kaic2` takes the store as `--native-obj-dir <dir>`, and directories that are
only read as `--native-obj-read <dir>`. `KAI_NATIVE_DUMP_IR=<file>` writes the
module of every unit there, and `tools/ir-unit.sh <file> <function>` prints the
one that defines a function. Tests: `examples/cache/units_*.sh` and
`native_*.sh`.

### The prepared files of a release

A release tarball carries, in `share/kaikai/prepared/`, what every user's
first build would otherwise make: the runtime owner object, the parsed core
blobs, the units of the whole standard library for `build --optimized` and `build
--release`, and the core unit for the verbs that build it another way (`test`,
`bench`, `check`). Debug information names an installed standard library
`/kaikai/stdlib/…` and not the directory it lies in, so a debug build finds
its units after the installation is moved. A debugger reads those sources once
told where they are: in `lldb`, `settings set target.source-map /kaikai/stdlib
<prefix>/share/kaikai/stdlib`.
`scripts/build-release.sh` makes them with `kai __prepare`, which runs those
commands on a sample, and on a program that imports every module, with an empty
cache, and collects what the cache then holds. A checkout has none.

- **Used whole or not at all.** `MANIFEST` lists each file with its digest and
  ends with a seal over that list and `kaic2`'s digest. A file damaged,
  swapped, missing or added, or another `kaic2`, breaks it, and `kai` makes its
  own as without the set (`tools/kai/cli_prepared.kai`). The digests are kept
  in the shared cache under each file's state, so only the first build reads
  the files.
- **Found by content.** The core blobs and the units are read by `kaic2` through
  `--prepared-dir`, before the cache, under the toolchain id they were made
  with (`--prepared-id`); every other part of their keys is content. The
  runtime object's name is a digest of its sources, flags and target. It
  stands for the default C compile only: with `$CC`, a `$CFLAGS` that changes
  the flags, or a variable that steers the compiler (`SDKROOT`, `CPATH`,
  `MACOSX_DEPLOYMENT_TARGET`, …) the object is compiled as without it.
- **Good on every machine of the platform.** The program functions take the
  runtime bitcode's `target-cpu`, not the build machine's; the objects hold no
  path; and Mach-O objects are emitted for the oldest macOS a release supports.
- **Never written.** No recency mark and no trim touches the set, so it works
  from a read-only install, and with a cache that cannot be written.

Gate: `tests/prepared_files.sh [<prefix>]`, which also prints the first-build
time. The release runs it on the prefix it is about to pack.

### Cache lifetime — recency, trim, `kai clean`

The shared caches under `~/Library/Caches/kai` (`$XDG_CACHE_HOME/kai`,
else `~/.cache/kai`) — `lto`, `units`, `nativedep`, `core`, `pkg`
— are content-addressed and keyed by compiler identity, so every new
`kaic2` mints new keys. They are bounded by recency, as in Go's build
cache, and by size:

- **A hit refreshes its entry's mtime** (a `utimensat`, skipped when the
  mtime is under a minute old): a nativedep object and
  its dependency list, the units a link uses, and the
  checkout of each fetched dependency a build resolves. In
  `core/<toolchain id>`, and in a bucket inside it (`{pkg,loose}/<hash>`),
  each parsed blob and memo file is refreshed by the compile or check that
  reads it. The wrapper stamps the directory's `.used` for each compile, and
  `kaic2`, which has no `utime`, republishes a blob it read that is an hour older
  than the stamp.
- **The trim removes entries unused for 5 days, then the least recently
  used past 20 GB.** The limit is on what the stores above take on disk, all
  compilers and projects together. A trim that finds the cache over it
  keeps the newest nine tenths, so what is written before the next trim has
  room. The unit is a file, a whole binary-memo entry, or in `pkg` a checkout.
- **It runs in a detached, low-priority child** of a `kai` verb that is
  done, when `<cache root>/trim-stamp` says the next one is due: a minute
  after the last, or twenty times as long as that one took. One runs at a
  time (`trim-lock`), taken before the command returns: a script that
  removes or measures the cache locks that file first. It walks the stores once to weigh them by last use and
  once to remove. Between two trims the cache can pass the limit by what
  the builds of that time write beyond the free tenth.
- **It takes nothing a running build uses.** A build holds a lock on
  `<cache root>/running/<pid>` while it reads the caches, and a trim spares
  whatever was used since the oldest of them began. A killed build's lock
  goes with it. Entries are published by write-to-temp + rename; a path
  another process removed first is skipped.
- `KAI_CACHE_MAX=<size>` changes the limit (`50G`, `500M`; `0` is none);
  `KAI_CACHE_TRIM_DAYS=<n>` changes the age (default 5); `KAI_CACHE_TRIM=0`
  disables the trim, limit included, and is what `make` exports to every
  test it runs. Gates: `tests/cache_trim.sh`, `tests/cache_limit.sh`.
- `kai clean` deletes the cwd package's bucket of the shared core cache (and any `.kai-cache` an older kai left in it); `kai clean --cache`
  deletes the shared caches. Both print what they freed.

## The five Makefiles — recursive delegation

```
Makefile            (root)   — façade: delegates to the stages via `$(MAKE) -C`
├── stage0/Makefile          — kaic0: minimal C compiler, zero deps
├── stage1/Makefile          — kaic1: intermediate compiler (kaikai-minimal)
├── stage2/Makefile          — kaic2: the real compiler + all its tests
└── demos/Makefile           — demo programs
```

**The root Makefile is a thin façade.** Almost every root target is `$(MAKE) -C <stage> <target>`. The real work for the compiler lives in `stage2/Makefile`. So:
- Invoke from the **root** for the common verbs (`make kaic2`, `make tier0`, `make tier1`, `make selfhost`, `make clean`). The root wires the bootstrap order and delegates.
- The **stage2** Makefile is where the compiler's own build + its hundreds of test targets live (`test-tokens`, `test-ast`, `test-infer`, `test-dump-mono`, `test-run`, `test-perceus-*`, the parity ratchet, …). Reach into it directly only for a specific stage2 target: `make -C stage2 <target>`.

### The bootstrap chain (root targets)

```
kaic0:          $(MAKE) -C stage0 kaic0        # cc *.c → kaic0   (zero deps)
kaic1: kaic0    $(MAKE) -C stage1 kaic1        # kaic0 compiles stage1 → kaic1
kaic2:          $(MAKE) -C stage2 kaic2        # the boot compiles stage2 → kaic2 (§KAIC_BOOT)
```

Stage 0 and stage 1 are frozen, not retired: they build from `cc`, tier 1 tests them, and the release self-hosts stage 1, but they do not compile stage 2 — kaikai-minimal cannot keep up with the language stage 2 is written in. `kaic2` depends on `kaic1` only under `KAIC_BOOT=kaic1`, which holds only for trees stage 1 can still parse. After editing `stage2/compiler/*.kai`, `make kaic2` is the one command to rebuild. `make KAI_LLVM=1 kaic2` does the same with the in-process libLLVM backend linked (needed for native parity; on mac either put the keg on PATH first — `export PATH=/opt/homebrew/opt/llvm@22/bin:$PATH` — or pass `LLVM_CONFIG=$(brew --prefix llvm@22)/bin/llvm-config`; any LLVM major works, and `tools/gen-runtime-bc.sh` writes the runtime bitcode with the clang matching whichever one resolves). If `KAI_LLVM=1` is forced and llvm-config does not resolve, make stops immediately with an error naming the fix; the Homebrew lib dir needed by llvm-config's `-lzstd` is added to the link line automatically.

### `KAIC_BOOT` — the compiler that emits `stage2.c`

`stage2/build/stage2.c` is the whole compiler as C — one translation unit, or one per module under `KAIC_BOOT_MODULAR=1` (below) — emitted by a *boot* compiler (Go's `GOROOT_BOOTSTRAP`, Rust's stage0). `KAIC_BOOT` selects it and `tools/kaic-boot.sh` implements it; every mode goes through the identity record below.

| `KAIC_BOOT` | Boot | An existing `stage2.c` is reused when |
|---|---|---|
| `release` (or unset) | the `kaic2` of the newest published release up to `VERSION` (`VERSION`'s own once published), fetched once into `stage2/build/boot/` and verified against the release's published sha256 | its inputs match and its record names a release up to `VERSION` |
| `seed` | the newest `bootstrap-seed-v*` tag up to `VERSION` (§seed), linked by `cc` against its own `runtime.h` into `stage2/build/boot/<tag>/kaic2`, cached per tag | its inputs match and its record names a seed up to `VERSION` |
| `kaic1` | `kaic1` (the frozen chain) | its identity record matches exactly |
| `auto` | `stage2/kaic2` if this tree sealed it, else `release`, else `seed`, else `kaic1` | its inputs are unchanged (any boot) |
| `<path>` | that binary; kaic1- or kaic2-class by its `--version` | its identity record matches exactly |

The default needs the network once per release (then the cached tarball) and a platform the release ships a tarball for; `seed` needs only `cc` and the seed tags. Both are the same compiler: the seed of release N is the C release N's `kaic2` emits for itself.

**Two hops for a kaic2-class boot** (Rust's stage2). The boot emits `stage2/build/stage2-a.c`, linked C-only into `stage2/build/kaic2-a`; `kaic2-a` emits `stage2/build/stage2.c`, the C `kaic2` is linked from. The delivered `kaic2` is therefore compiled by this tree's codegen, not the boot's: a codegen fix in the tree reaches the binary in the same build even when the boot still carries the bug. The price is one more self-compile and one more `cc` of the whole compiler. A kaic1-class boot takes one hop. `stage2-a.c` and `kaic2-a` are scratch: rebuilt on every emit, never recorded, never a boot.

**`KAIC_BOOT_HOPS=1` — one hop.** A kaic2-class boot then emits `stage2.c` itself, so the `kaic2` linked from it is compiled by the boot's codegen, not this tree's. The record states the hop count, and a `stage2.c` is reused only under the `KAIC_BOOT_HOPS` it was emitted with. CI builds the artifact its fixture shards run on this way, and the native self-host gate runs on it too; the C gates that measure the compiler itself, and the self-host fixed point, use the two-hop build. The default is 2.

**`KAIC_BOOT_EMITTER=<kaic2>` — the second hop, by a compiler already built.** In a two-hop boot that binary emits `stage2.c` in place of the `kaic2-a` the boot would link, and the record is the one the literal hop writes (same boot, `hops=2`, same inputs, same C). It is sound when the binary was linked from the C the boot emits for this tree, which is what `kaic2-a` is: the C a compiler emits depends on its source, not on the optimisation level it was linked at. CI uses the one-hop artifact this way to skip linking `kaic2-a` at `-O0` and emitting with it; a local `make kaic2` and the release keep the literal hop, and the self-host fixed-point job checks the result.

**`HOP_CC` and `HOP_OPT` — the compiler of the hops.** `make boot-hop` links every throwaway binary: the seed's `kaic2`, `kaic2-a`, and the new seed when the release links it. `HOP_CC` (default `CC`) and `HOP_OPT` (default `-O0`, `-O1` on aarch64 Linux) choose its compiler and level. `HOP_OPT` also sets the level of `selfhost SELFHOST_ONCE=1`; neither reaches `kaic2`, always linked by `CC` with `CFLAGS`. A hop's binary runs at most once, and the C it emits does not depend on how it was compiled. Gate: `make test-kaic-boot`. The release (`scripts/build-release.sh`) compiles them so:

| Release platform | Seed, `kaic2-a`, new seed | Shipped `kaic2` |
|---|---|---|
| linux-x86_64, linux-aarch64 | the pinned clang (`clang-<major of mk/llvm.mk>`), `-O0` | `cc` (GCC), `-O2` |
| darwin-arm64 | `cc` (Apple clang), `-O0` | `cc`, `-O2` |

On every release platform a hop is one translation unit: clang at `-O0` compiles it faster than four cores compile one unit per module, and GCC takes minutes on it.

**`KAIC_BOOT_MODULAR=1` — one translation unit per module.** By default each hop's C is a single ~200k-line translation unit, which one `cc -O2` compiles on one core. With the knob set, a kaic2-class boot emits both hops through `--emit=c-modular`: `stage2-a.c` and `stage2.c` are then the marker-delimited stream of every module's `.c` and header slices, still one file each, still covered by the identity record. `tools/kaic-link.sh` links either form and reads which one it has from the file's first line, never from the environment: a stream is split under `stage2/build/tus/<binary>/`, its translation units compiled in parallel (`KAIC_LINK_JOBS`, default every core) and linked with the runtime owner (`runtime_owner_c.c`). The knob shapes a new emit only — a fresh `stage2.c` is reused in whichever form it has, so a job that consumes a CI artifact need not set it. The knob is opt-in: the default, the seed's own C, a kaic1-class boot and `kaic-boot-verify` stay single-unit, and the rescue path (`make kaic2 KAIC_BOOT=seed`) never depends on a modular emit unless asked.

**Objects are cached by what `cc` reads.** Each object of a stream is stored in `stage2/build/obj-cache/<binary>/` (`KAIC_OBJ_CACHE` moves it) under a key folding the compiler's identity, every flag, and the content of the translation unit and of every file it includes, as `cc -M` lists them for those flags — `runtime.h`, the unit's header slices, the system and LLVM headers. The key is recomputed on every link from what is on disk, so an object is linked only when `cc` would read exactly what it read to produce it; an edited module recompiles its own unit and those whose slices changed, a `runtime.h` edit recompiles everything. A unit whose key cannot be computed is compiled and not cached; objects the last link did not use are pruned. Gate: `make test-kaic-boot` (`tools/test-kaic-link.sh`).

**A release boot is a release that exists.** `VERSION` names the release in progress between a version bump and its publication, so an unpublished `VERSION` resolves to the newest published release (read from its `latest.json` manifest) when that precedes `VERSION`, and to nothing otherwise. Freshness never reaches the network, so it accepts any recorded release up to `VERSION`; `tools/kaic-boot.sh release-id` prints the resolved release (name and tarball sha256) without downloading it.

**Identity, never mtime.** Every emit writes `stage2.c.id`: the boot (kind + sha256 of the binary; for `release` the version and tarball sha256), its class, the hop count, the content hash of every input the boot read, and the sha256 of the C itself. A kaic2-class boot also reads the stdlib core modules — their builtin-effect declarations land in the C — so its inputs include those files and the edition. A switched boot, an edited input, an edited `stage2.c`, or a kaic2-class C that did not take two hops regenerates; a tarball's archived mtimes cannot make an old C look fresh. Linking `kaic2` seals it (`build/kaic2.id` adds the binary's sha256): `auto` boots from the current `kaic2` only while the seal matches, so a binary copied from another checkout — which bakes that checkout's stdlib path — is never a boot. A tree built before records existed, or a CI artifact restored by exact cache key, has no record: `auto` then defers to mtime, every other mode regenerates.

Traps:

- **Two hops repair the boot's codegen only while `kaic2-a` still emits correct C.** The boot's codegen compiles `kaic2-a`; a boot bug that breaks the compiler's own C emission corrupts `stage2.c` itself, and no number of hops recovers from it — the way out is an earlier sound release or seed. `make kaic-boot-verify` detects it: each boot's `kaic2-a` and its `kaic2` must emit the same C for the compiler.
- **A kaic2-class boot reads this tree's stdlib, never the tarball's.** The C is compiled against this tree's `runtime.h`, which pairs with this stdlib; a release's own stdlib declares that release's builtin effects, and a changed effect-op signature makes its C a hard `cc` error against the current runtime.
- **The boot's codegen meets this tree's runtime.** A kaic2 boot emits the runtime calls its own codegen knows, and `stage2-a.c` is compiled against this tree's `runtime.h` — for the seed too: only the seed's own C is linked against the seed's `runtime.h`. A runtime change that drops or re-signs a function an older codegen still emits breaks the release and seed boots until the next release; an additive runtime keeps every recent release a valid boot. CI boots every PR from the release, so it gates the seed's codegen against this runtime as well.
- **Dropping a runtime function an older codegen still emits.** Move it to a header under `stage2/boot_compat/` that `stage2/runtime.h` includes behind a `KAI_BOOT_COMPAT_*` macro. `tools/kaic-boot.sh` defines the macro only when compiling C a boot compiler older than the change emitted (`boot_needs_compat`: the `stage2-a.c` hop and a one-hop `stage2.c`, via `compat-flags`), so the runtime, the shipped `kaic2` and user programs never carry it. `compat-flags` picks `ctor_tags.h` and `dispatch_fiber.h` by what the C file calls, since a tree's own `kaic2` may be the older one too: `bin/kai` and `kaic2-fast` ask it. Delete the header and its check once no supported boot predates the change.
- **A builtin core calls is declared in core.** The boot compiles this tree's stdlib core, and a `builtin_table` row (`stage2/compiler/builtins.kai`) exists only in the compiler that carries it, so core may call a row only once a published release (and its seed) knows it. A core module can instead declare the builtin itself, which any boot that understands the form compiles (outside the core modules and the stdlib modules named below, the same declaration is a compile error):

  ```kaikai-neg
  extern "kai"("kai_core_name") pub fn name[t](xs: [t]) : t / Mutable
  ```

  The ABI `"kai"` passes boxed values: every argument enters owned and the result leaves owned, as a row's do, and any kaikai type is allowed. The signature is the builtin's scheme and its row is taken as written — no `Ffi`. The symbol is always explicit. A call binds `<symbol>` on the C backend and `kaix_core_<name>` on the native one, exactly as a row's call does. A `kai_core_` entry emits no fn: the builtin as a value rides the runtime's `_kai_core_<name>_thunk` (C) / `kaix_<name>_thunk` (native), as a row does; another entry (`seq`'s `kai_seq_*`) emits a forwarding fn and its thunk. Only the core modules, `stdlib/seq.kai`, `stdlib/ffi.kai` and `stdlib/crypto/kdf.kai` may declare one — `seq` because its `Seq` is a pure type whose cell the runtime owns, `ffi` because its handles park values for C, `crypto/kdf` because a password derivation is too slow outside the runtime (`stage2/runtime/kdf.h`); decided by the file's resolved path among those module paths (`kai_builtin_module_paths` in `driver_core_load.kai`, read by the check and by `--kai-builtins` alike), never by its module name — and a declaration shadows a row of the same name, so a row migrates to core one builtin at a time. Adding one is the declaration plus `kai_core_<name>` and its `_kai_core_<name>_thunk` in `stage2/runtime.h`, and `kaix_core_<name>` and `kaix_<name>_thunk` in `stage0/runtime_llvm.c`. `make test-kai-builtins` (tier0) diffs every declaration against `tools/kai-builtins.txt` and compiles each entry, with `-Werror`, into a function pointer of the declared arity against both runtimes; `make test-builtin-table` keeps checking the rows. `core/string.kai` declares `string_find` this way, and `string.index_of` calls it; `seq.kai` declares `defer` and `force`, bound to `kai_seq_defer` / `kai_seq_force`. A builtin a pass singles out by its row (`CoreBuiltin`, the Array/Vec forms, the `Mutable`-masking writers) stays a row: a declaration is a different identity, so the pass would stop seeing it.
- **Unavailable falls through, failing does not.** `auto` moves to the next boot only when one is absent (no sealed `kaic2`, no tarball for the platform, no network). A boot that fails to compile the source stops the build with its own error, and a checksum mismatch is fatal in every mode.
- **A compiler linked per module shares its runtime state through the owner.** `runtime.h` state that one module writes and another reads — the RC pools, the tag tables, the native emit pool and LLVM context — must be `extern` under `KAI_SEPARATE_COMPILATION` and defined once by the `KAI_RUNTIME_OWNER` unit. A file-scope `static` there links green and gives every unit its own copy: the native emit pool queued an object in one unit, the exit drained another unit's empty queue, and the compiler exited 0 without writing it. `tools/native-probe.sh` runs the pool with a core object for that reason.
- **Different boots can yield different binaries.** `kaic2-a` is compiled by the boot's codegen, so its behaviour — not its source — may differ between boots. What must agree is the C each resulting `kaic2` emits — `make kaic-boot-verify`.

### `make kaic-boot-verify` — convergence gate

Builds one `kaic2` from the `release` boot and one from the `seed` boot (two hops each) under `stage2/build/boot-verify/`, and requires byte-identical emitted C from both for the compiler itself and for a sample program — the `kaic2-fast-verify` contract across boots. It also requires each boot's `kaic2-a` and its `kaic2` to emit the same C for the compiler: the fixed point showing the boot's codegen did not miscompile `kaic2-a`. Each boot's `stage2.c` is reused on an exact identity match. Does not touch `stage2/kaic2`; fetches the release on first use and needs the seed tags.

It runs in two halves: `make kaic-boot-verify-one BOOT=release|seed` builds one boot's `kaic2` and checks its fixed point, independently of the other boot; `make kaic-boot-verify-cross` compares the two halves' `self.c` and `sample.c`. `make kaic-boot-verify` runs both halves in series, then the cross check.

### Which boot CI uses

Every CI workflow that builds or consumes a `kaic2` sets `KAIC_BOOT=release` workflow-wide. The `build` jobs of `tier1.yml` and `tier1-native.yml` also set `KAIC_BOOT_MODULAR=1` and carry `stage2/build/obj-cache` across runs (restored by prefix, which the per-object keys make sound; saved from `main`), so a PR compiles only the objects its change reaches. The consumers need the mode too: the artifact ships `stage2.c.id`, and a job whose mode disagrees with it rebuilds `stage2.c`. The build jobs still build `kaic1`, because tier1 tests stage 1 itself and the artifact carries it; the bootstrap caches fold the resolved release (`release-id`), `EDITION` and `tools/kaic-boot.sh` into their key.

A `runtime.h` edit reaches every object, so `tier1.yml` compiles them once: `build` uploads the objects it linked (`kaic2-c-obj`) and `bootstrap` adds them to its own cache. Its link reuses each translation unit that the release's codegen and this tree's emit alike, and compiles the rest.

The `cc`-only route runs in three places. The daily `bootstrap-boot` jobs run one `kaic-boot-verify-one` half each, in parallel on clean runners with their own `cc` (the seed job fetches the seed tags), and `bootstrap-from-scratch` runs `kaic-boot-verify-cross` on their outputs. The release build (`scripts/build-release.sh`) sets `KAIC_BOOT=seed`, so every shipped `kaic2` is booted by C that a C compiler alone builds (`HOP_CC` above names which), and it emits the next seed (§seed). Every platform does so on its own; [the decision record](decisions/release-seed-boot-every-platform-2026-12-22.md) says why none starts from a shorter boot. On Linux that compiler is the pinned clang; the system GCC's own route from the seed is the one the daily seed job and `linux-aarch64.yml` take. It also builds `kaic0` → `kaic1` and self-hosts stage 1, so the frozen chain stays verified. `linux-aarch64.yml` boots from the seed on an aarch64 Linux runner with the system GCC (path-gated on pull requests, nightly otherwise), then self-hosts and runs the C backend over the effect, segment, RC and actor fixtures at one thread and at four.

## The package — why `main.kai` is a stub

The stage 2 compiler is a kaikai package rooted at `stage2/`: `main.kai` is the
entry point and the hundreds of modules under `stage2/compiler/` are reached from it
through `import compiler.<mod>`.

- **Both kaic1 and kaic2 resolve imports.** kaic1 loads a module's dependencies
  before the module itself (post-order over the import graph), so compilation
  order is derived, never hand-maintained.
- Each module is lexed into a line range disjoint from every other. Lambda
  identity and the `__list_rest_<line>_<col>__` sentinels are keyed on
  (line, col); shared ranges make two lambdas at the same position in different
  files collide.
- `stage2/main.kai` is a short entry stub, not the compiler. Compiling
  `main.kai` is compiling the whole package.

A NEW `stage2/compiler/*.kai` module needs only its own `import` lines and one
`import` of it from a module already in the graph. There is no ordered source
list to update. `make test-stage2-graph` (tier 0) asserts every module is
reachable from `main.kai`, that no `import` dangles, and that the graph stays
acyclic -- an unreachable module is silently absent from the compiler, not a
build error.

## Bootstrap seed — the `cc` anchor

The seed is the C a released `kaic2` emits for its own source, frozen under a `bootstrap-seed-v<release>` tag (OCaml's `boot/ocamlc`). With `cc` alone it yields a C-backend `kaic2`: `cc` → seed `kaic2` → `kaic2-a` → the tree's `kaic2` → fixed point. Stage 0 and stage 1 are not on this path. Every release boots from it, so the chain of trust stays anchored in `cc` while stage 1 stays frozen. A native-capable `kaic2` also needs libLLVM for the last hop (`KAI_LLVM=1`, see the bootstrap chain above).

- **Where it lives.** The tag points at a commit off `main` whose parent is the release that emitted it (`bootstrap-seed-v0.125.0` → `v0.125.0`). That commit adds `bootstrap/stage2.c` (the seed) and `bootstrap/runtime.h` (the parent's `stage2/runtime.h`, the only project header the seed includes). `main` never carries the seed; the tag's hash pins its content and its parent pins the source it reproduces. Both `lnds/kaikai` and the public mirror `kaikailang-org/kaikai` carry the tags; on the mirror the parent is the mirror's snapshot of the release, and `bootstrap/` is byte-identical. `KAIC_BOOT=seed` fetches them from `origin` (`KAIC_BOOT_SEED_REMOTE` names another remote, `KAIC_BOOT_SEED_FETCH=0` skips the fetch) and warns when the fetch fails; to fetch them by hand,  `git fetch https://github.com/kaikailang-org/kaikai.git 'refs/tags/bootstrap-seed-v*:refs/tags/bootstrap-seed-v*'`.
- **Edition.** Emitted under the parent's `EDITION`, the edition `make selfhost` compiles the compiler under, so the seed is byte-identical to that commit's `stage2/build/kaic2b.c` and to what the published release's `kaic2` emits. A bare `kaic2` runs the oldest edition; always pass `--edition`.

Rescue, from the root of a checkout with the seed tags:

```sh
make kaic2 KAIC_BOOT=seed KAI_LLVM=1   # without libLLVM, drop KAI_LLVM=1: C backend only
(cd stage2 && ./kaic2 --edition $(cat ../EDITION) main.kai | cmp - build/stage2.c) && echo "fixed point"
./bin/kai build --backend=native examples/portfolio/portfolio.kai -o stage2/build/portfolio
stage2/build/portfolio | diff examples/portfolio/portfolio.out.expected - && echo "native OK"
```

- **The seed links against its own `runtime.h`.** `cc` compiles `bootstrap/stage2.c` with only the seed's directory on the include path; the tree's or stage 0's `runtime.h` need not match the seed's codegen.
- **Two hops.** `stage2-a.c` is the seed's codegen applied to this tree, compiled against this tree's `runtime.h` exactly as a release boot's is (see Traps above). The `make` hop has `kaic2-a` emit `stage2/build/stage2.c` with the tree's codegen, so the final `kaic2` carries no seed codegen defect — while `kaic2-a` still emits correct C.
- **The seed bakes no stdlib path.** `tools/kaic-boot.sh` points it at the tree's `stdlib/` through `KAIKAI_STDLIB_PATH`, and does the same for `kaic2-a`; the final `kaic2` bakes the path.
- **Native is checked twice.** The `KAI_LLVM=1` link refuses a `kaic2` that cannot emit a native object (see Traps); the portfolio build checks a real program against its golden.
- **The leap is guaranteed for the trees CI gates.** The newest seed is the newest release's compiler, and CI boots every PR from that release, so every tree on `main` compiles from it. An older seed reaches a later tree only while that tree's compiler sources and core stay inside the seed's language; past that, rescue each intervening release in turn.

Publishing. `scripts/build-release.sh` emits `dist/bootstrap-seed-v<VERSION>/bootstrap/` from the C the release's `kaic2` emits for its own source (`make -C stage2 selfhost-emit`, which fails on a warning and leaves `stage2/build/kaic2b.c`), `stage2/runtime.h` and `stage2/runtime/`. Two checks gate the release. `stage2/build/stage2.c`, the C the shipped `kaic2` was linked from, must equal `kaic2b.c`: compiling the seed then yields the same compiler, a fixed point, so the seed's binary is never run. The comparison needs `stage2.c` as one translation unit, so the script clears `KAIC_BOOT_MODULAR`. And the seed must link with only its own directory on the include path, which proves no bundled header is missing. The release workflow's `seed` job requires the seeds of every platform to be byte-identical — a difference means stage 2 emits platform-dependent C and fails the job, publishing nothing — then tags the commit and pushes the tag, with the seed's sha256 in the tag message. The push uses the job's `GITHUB_TOKEN`. GitHub checks a new tag's tree against the default branch, so once a workflow changes on `main` after the release, `GITHUB_TOKEN` (which can never hold the workflows permission) is refused the seed tag; that refusal, and only that one, retries with the `SEED_PUSH_TOKEN` secret, a fine-grained token on `lnds/kaikai` with Contents and Workflows write. The retry logs the token's shape and what `GET /user` and `GET /repos/lnds/kaikai` answer with it, never the token, so a rejected secret says why. `publish-source` then copies that seed onto the mirror's tag of the release under the same tag name. An existing seed tag is never moved, on either repository: a rerun with the same seed is a no-op, one with a different seed fails. Dispatching the workflow with `mirror_seed_only` copies an already published seed tag to the mirror and runs nothing else; dispatching it with `seed_run_id` publishes the seed and the mirror from that earlier run's seed artifacts, without building or touching the release.

## Vendored static libLLVM — prebuilt, per platform

The shipped `kaic2` links libLLVM statically, from archives under `stage0/third_party/llvm/build` (gitignored). `mk/llvm.mk` owns how they are built: `make llvm-build` downloads LLVM's source and compiles the narrow X86+AArch64+WebAssembly set (`MinSizeRel` on macOS, `Release` elsewhere, where GCC's size optimisation costs several times the code generation time), ~25 min cold. On Linux, where a clang of the pinned major and the seed tags are present, `scripts/llvm-pgo.sh` builds them twice: instrumented, then from the profile of a `kaic2` booted against them and run over this tree's tools (`KAI_LLVM_PGO=0` builds once). A release does not pay that: `make llvm-prebuilt` (what `scripts/build-release.sh` calls) downloads the same archives as a release asset, verifies the sha256 published next to it and unpacks it; `make llvm-build` is then a no-op.

On Linux a release relinks `kaic2` after the fixed point (`tools/kaic2-pgo.sh`): the clang of the vendored libLLVM builds it instrumented, it builds `kai-lsp` and `kai-pkg` per build profile (`tools/kaic2-train.sh`), and it is rebuilt from that profile, without debug information. On x86_64 with `llvm-bolt` installed, BOLT then lays the binary out from a second run of the same builds.

The asset is `libllvm-static-<LLVM version>-<hash>-<os>-<arch>.tar.xz` under the prerelease `llvm-static-<LLVM version>` on `lnds/kaikai`. The hash covers `mk/llvm.mk`, `scripts/llvm-prebuilt.sh`, `scripts/llvm-pgo.sh` and `tools/kaic2-train.sh`, so a changed flag, target list or packed layout names a new asset and never reuses an old one. It carries only what the `KAI_LLVM=1` link reads: `llvm-config`, the `.a` archives, the `llvm-c` and `llvm` headers with the generated `llvm/Config`. WebAssembly is built so the native backend can emit `wasm32`; `stage2/Makefile` links its codegen and asm-parser components and defines `KAI_LLVM_WEBASSEMBLY` only where `llvm-config --targets-built` lists it, so a libLLVM without the target (an older asset, a distro build) still links and the runtime reports the target as unavailable. The `llvm` headers ship in the asset for the small C++ shim the C API cannot replace; `build-release.sh` refuses a vendored libLLVM that lacks the target. Where no asset matches — a fork that edited the flags, a new LLVM version, an unsupported host — `make llvm-prebuilt` falls back to the source build; `KAI_LLVM_PREBUILT=0` forces it, and a checksum mismatch stops instead of falling back.

`.github/workflows/llvm-prebuilt.yml` publishes the asset for each release platform when a hashed file changes, on the pull request as well as on `main`, so the asset exists before the change merges. An asset already published is not rebuilt. Its `verify` job then runs `scripts/build-release.sh` from the published asset on a clean runner with no `cmake`.

## `make kaic2-fast` — dev rebuild via modular self-compile

`make kaic2` always re-bootstraps: the boot reads the whole package and emits one ~212k-line C file, `cc -O2` compiles that giant TU (or, under `KAIC_BOOT_MODULAR=1`, one TU per module in parallel — twice, once per hop). That is the **trust chain** (a fresh machine needs it), but as a dev rebuild it is all-or-nothing. `make kaic2-fast` is the rebuild path when a working `kaic2` already exists:

1. The existing `kaic2` compiles `stage2/main.kai` **directly** — no boot, no `cc -O2` of a whole-program TU — through `bin/kai build --backend=c`: one translation unit per unit, compiled in parallel and kept on disk by content, so an edit recompiles the units it changes.
2. The result lands in a **staging binary** (`stage2/build/kaic2-fast.bin`) and is sanity-gated (`--version` + a golden demo compiled with no flags, exercising the baked stdlib path) before being swapped into `stage2/kaic2`. A broken build never clobbers the working compiler.

Selection is **explicit, never automatic**: `make kaic2` stays pure bootstrap, `make kaic2-fast` is additive and opt-in. Auto-preferring the fast path was rejected — a stale `kaic2` silently building a wrong `kaic2` is the failure mode to avoid; typing `-fast` is the acknowledgment that you trust the binary currently in place.

Caveats:

- **C backend only.** The fast-built `kaic2` has no native (libLLVM) backend even if the previous one did. For a native-capable compiler run `make KAI_LLVM=1 kaic2`.
- **The first `kaic2` still comes from the bootstrap**, as does anything CI or the selfhost oracle trusts.

### `make kaic2-fast-verify` — equivalence gate

Checks that the fast path builds the *same compiler* as the one in place: the fast-built staging binary and `./stage2/kaic2` must emit **byte-identical C** for the compiler itself (`main.kai`, single-TU) and for a sample program. Run it from a fixed point — `kaic2` built from the current source (right after `make kaic2` it proves bootstrap ≡ fast). It does not touch `kaic2`. Byte-identity of the *binaries* is not expected (multi-`.o` parallel link vs one `-O2` TU); identical emitted C is the functional-parity gate, consistent with how `selfhost` pins determinism.

## `tools/cost-ab.sh` — compile-cost A/B

A change to the compiler is held to its compile cost: an increase over noise blocks the merge until recovered. `tools/cost-ab.sh` is the one way to measure it. Both binaries compile **the same inputs** — the base tree's `stage2/main.kai` (self-compile, run from that tree's `stage2/`), an empty program, an edit (below), and any `.kai` files given — with the base tree's stdlib on an explicit `--path` (a `kaic2` bakes its stdlib path at build time, and a binary that compiled its own tree would charge the branch's source growth to the compiler). Each compile runs on every thread, as a user's does, and the count is the work of all of them; one warm-up, then N alternating rounds (default 3).

```sh
tools/cost-ab.sh --base origin/main                      # base built from the ref, branch = ./stage2/kaic2
tools/cost-ab.sh --base origin/main --rounds 5 prog.kai  # more rounds, one extra probe
tools/cost-ab.sh <base-kaic2> <branch-kaic2> [prog.kai ...]
tools/cost-ab.sh --cache warm --base origin/main prog.kai  # per-project cache on; cold empties it before each run
```

`--base <ref>` builds the ref, and the branch's HEAD, in worktrees of the run's own temp dir (`$TMPDIR/cost-ab.XXXXXX`, removed on exit; concurrent runs do not share it) with two `make kaic2-fast` hops, each seeded by the stored build (`tools/prebuilt-kaic2.sh`) of its merge-base with `origin/main`, so the base source is compiled by a compiler of the base's own code. Run on a quiet machine (load < 3).

`--exact` counts instructions with valgrind: the count is the same on every run, whatever the machine does. The self-compile would take half an hour that way, so it compiles the `kai` command of the base tree (`tools/kai`) and the empty program, once.

Otherwise the cost is instructions retired (`/usr/bin/time -l` on macOS, `perf stat` on Linux), reported in millions (M); where a host exposes no counters (a virtualised runner) it falls back to CPU milliseconds and the header says so. Per probe it prints min/mean for both sides, the delta in units and %, and a verdict from the stated band: `up` when every branch round is above every base round, `down` when every one is below, else `noise`.

CI runs it on PRs that touch the compiler (the `compiler-touch` filter of `tier1.yml`) as the required `cost-ab` job: the PR's `kaic2-c` artifact against the base commit's bootstrap-cache `kaic2`, posted as one PR comment that later pushes update in place. The job fails when self-compile, the empty program or the edit rises by more than 1 %.

The edit probe is what a user pays after changing one module. It generates the multi-module program of `benchmarks/compile-speed` (`--edit-lines`, default 30000; 0 skips the probe), whose modules give deprecation warnings, and compiles it once on each side keeping its units (`--emit=c-units`, as `kai build` passes it). Each measured run follows a new edit of a function body in the last module, so it pays the front end for the program, the code of one unit and whatever else the compiler fails to reuse. It measures `kaic2` alone, without `cc` or the link, and it fails when the probe's program stops giving a warning. It adds two compiles of the program and one incremental compile per side and round.

Its base is the previous commit, so losses under 1 % would add up unseen. The `cost-ab-release` job closes that: `--exact --fail-above 1` against the compiler of the release `benchmarks/BASE` names, built from its tag by the same recipe (`cost-ab-release-base`, cached per tag). It runs once a day in `daily.yml`, not on pull requests; a red one opens the `daily-failure` issue.

`tools/pkg-cost-ab.py <base-tree> <branch-tree>` covers what `cost-ab` cannot: the wall time of `kai build` on a generated 41-module package (native, `KAI_BIN_MEMO=0`, each side with its own warm cache, alternating rounds, medians), which exercises the wrapper's per-module work (cache lookups, object holds, link). The `pkg-cost-ab` job of `tier1-native.yml` runs it on PRs that reach the native build and fails above +3 % on the median; it is not in the aggregator's `needs`.

`tools/edit-cost.py <tree>` holds the incremental cache to its purpose: after an edit, a default `kai build` is not slower than one with `KAI_CACHE=0`. It generates packages of about 800, 12 000 and 112 000 lines, alternates the two after a new body-level edit each round, and also prints the cold and unchanged builds and the disk each side took; `--package DIR --edit FILE` measures a real package. The same `pkg-cost-ab` job runs the first two sizes on pull requests, and `make test-edit-cost` (the `edit-cost` job of `daily.yml`, which builds its own native `kaic2`) all three; both fail above +3 % on the median and on the fastest round. A new cache layer earns its place here.

### Where the cost goes — `KAI_PASS_CLOCK`

`KAI_PASS_CLOCK=1 kaic2 …` prints one `pass-clock <pass> <monotonic ns>` line per driver pass to stderr (`core` is the core load, then `open` … `emit`); a pass costs the difference from the previous line. It reads the runtime's monotonic clock (the `PassClock` effect), so it is wall time, not instructions: use it to see which pass a cost sits in, and `cost-ab` to size it. The variable is left out of the native-core pre-key. Without it each pass boundary costs one `Env.get`.

Inference types bodies on `KAI_THREADS` threads (default: every core); every other pass before native emission uses one. The output does not depend on the count: `make -C stage2 test-check-threads` compares the compiler's own C, and the diagnostics and holes of `examples/check_threads`, at 1, 4 and 16. Why the threads share frozen tables: [`docs/decisions/function-bodies-typed-in-parallel-2026-12-25.md`](decisions/function-bodies-typed-in-parallel-2026-12-25.md).

What a native build spends after the front end (lowering, the runtime bitcode, O2, codegen) is broken down in [`docs/native-cold-build-cost.md`](native-cold-build-cost.md).

## The compile-slot budget

Every place `kai` runs a C or LLVM compile (the C units of a build, the single-TU C compile, runtime owner objects, `[native]` objects, the link lines, and the native backend's per-module emit threads inside `kaic2`) draws a slot from one budget shared by all `kai` processes of the user, so harness workers x per-build fan-out cannot multiply: 14 workers each fanning out 14 compiles is how a 24 GB machine ran out of memory.

- **Under `make -j`** (`MAKEFLAGS` carries `--jobserver-auth=fifo:PATH` or `R,W`; recipes need the `+` prefix or `$(MAKE)` for make to pass the pipe), `kai` is a jobserver client: a process's first compile uses make's implicit token, each further one reads a token and writes it back when the compile is reaped, on exit, and on SIGINT/SIGTERM/SIGHUP.
- **Otherwise** the pool is `N` `flock`ed files `<cache>/jobs/slot-<i>`. The kernel drops the lock when the holder dies, so a crash never leaks a slot. `N` is `KAI_JOBS` when set, else `min(CPUs, RAM / 1 GiB)`.
- **Waiting** costs about the same however many processes wait: one of them, the holder of the lock on `<cache>/jobs/turn-<N>`, tries the slots every 10 ms on descriptors it keeps open; the others block in the kernel on that lock and look at the slots once a second, so a suspended holder does not stop them.
- **No deadlock:** a process blocks for a slot only while it holds none; with compiles in flight it reaps the oldest first. A `kaic2` native build takes one slot blocking plus up to `KAI_NATIVE_JOBS` - 1 more without waiting, and runs with `KAI_NATIVE_JOBS` set to the number it got; the slots return before the link asks for its own.
- A lone `kai build` on an idle machine gets every slot. One slot per GiB of RAM comes from the measured peaks (serial, `/usr/bin/time -l`): a runtime owner object 68-103 MiB (host C `-O0`/`-O2`) and 80 MiB (wasm32), a cold hello 146 MiB, the largest compiler module TU 492 MiB, a native build of the `kai` CLI 598 MiB (511 MiB on one emit thread). The `kaic2` front end is the one heavy process, 1.8-2.6 GiB on the compiler's own sources; each emit run holds a single slot.

Gate: `make -C stage2 test-job-budget` (`tools/test-job-budget.sh`) starts several cold `kai build` at once and asserts, by sampling the process table, that compilers running together never exceed `KAI_JOBS`, that two builds starting at the same instant under `KAI_JOBS=2` both finish, that three builds under `make -j3` never exceed 3, and, with `tests/slot_wait.c`, what waiting costs and that a freed slot is taken when the polling process is killed or suspended.

## ThinLTO on the C link

One TU per module keeps cc from inlining across modules, so a call through a forwarder in another module costs what whole-program C does not. A ship build (`kai build --release`) therefore compiles each TU with `-flto=thin` and links with the linker's incremental LTO cache, under `<cache root>/lto` (trimmed with the other shared caches), so a warm relink re-optimises only what changed. `cli_lto.plan` turns it on only when a probe of the toolchain shows both: the compiler is clang (`__clang__`) and a trivial program links with the cache option — `-Wl,-cache_path_lto` on a Mach-O target (ld64), `-fuse-ld=lld -Wl,--thinlto-cache-dir` elsewhere. gcc, or a linker without a cache option, gets the plain build: gcc's LTO has no incremental cache, so every relink would re-optimise the whole program. The probe's answer is kept per compiler identity (`probe-<key>` in the same directory); the flags enter the object-cache key through `cflags_compile`, so a toolchain change never reuses stale objects.

A dev build (`kai build`, `kai run`, `kai test`, `--optimized`) links without LTO and never runs the probe: the thin link costs about 80 ms on a 41-module edit loop. `KAI_LTO=1` asks for it in any mode (`make kaic2-fast` does, so the compiler it builds keeps its cross-module inlining), `KAI_LTO=0` refuses it; a `CFLAGS` that carries its own `-flto*` or `-O0`, and a debug build, leave it off. Gate: `examples/cache/wrapper_modular_lto.sh` (in `make test-core-cache`) builds as dev (no bitcode, no probe), as `--release` and as `--release` with `KAI_LTO=0` under the default `cc` and `clang`, and asserts equal output, bitcode objects exactly when the probe found a cache, and a warm relink that recompiles nothing and links the same code.

## The pruning differential — `KAI_CORE_PRUNE=off`

Every layer of core pruning (the early cut, demand-driven typing, the typed cut, lazily completed core impl bodies) is off when kaic2 runs with `--full-core` or with `KAI_CORE_PRUNE=off` in the environment. The variable is a test knob, not a user flag: it reaches kaic2 through `bin/kai` unchanged, and the wrapper's binary memo and the store of units both fold every `KAI_*` variable, so a whole-core build never shares a cached artefact with a pruned one.

`tools/prune-differential.sh` compiles and runs each program both ways and fails on any difference in exit code, stdout or stderr (paths normalised), and on any `references a core function pruning dropped` in the pruned build even when the whole-core build fails too. Sets: `corpus` (every `examples/**` program with an `.out.expected`, run, tested and under `--json --coverage` where it has test blocks), `combos` (every pair of demand routes from `tools/prune-combos.sh`: operators on primitives, united values, lists, tuples and Option; `sum`/`product`/`max`/`min`/`sort`/`contains`; interpolation; protocol calls; derived `Eq`/`Show`/`Ord`; closures over operators) and `combos-subset`. `make test-prune-differential` runs the subset; `make prune-differential-combos` sweeps every pair on both backends and runs in `daily-tail` as a diagnostic; `make prune-differential` adds the whole corpus and runs in the nightly `prune-differential` workflow, which uploads its report. A program that cannot be compared (nondeterministic output) is listed in `tools/prune-differential-skips.txt`.

## Prebuilt kaic2 — one build per commit, shared by worktrees

A fresh worktree has no compiler, and `make kaic2` boots one in minutes (more for a native-capable one). `tools/prebuilt-kaic2.sh` builds kaic2 + `bin/kai` once per commit and hands the build to every worktree of the repo:

```sh
tools/prebuilt-kaic2.sh build            # once per origin/main commit (native-capable where llvm-config is found)
tools/prebuilt-kaic2.sh seed             # in a worktree: the build of its HEAD, in seconds
tools/prebuilt-kaic2.sh has || tools/prebuilt-kaic2.sh build
tools/prebuilt-kaic2.sh path <ref>   # a stored build's root; <root>/bin/kai runs on its own
```

`seed` restores the build of the commit the worktree branched from `origin/main` at, building it first if it is missing (concurrent seeds wait for one build); commits on top of that base are rebuilt by `make kaic2-fast`, which is C-backend only. An older commit's kaic2 is never used: it may not compile a newer tree. After seeding, edit and rebuild as usual (`make kaic2-fast`). The store is `$KAI_PREBUILT_STORE`, else `${XDG_CACHE_HOME:-~/.cache}/kaikai-prebuilt`, and keeps the newest three builds. A build is keyed `<sha>-<boot release>` (the same source booted from another release is another binary) and is stored only once one more hop of its kaic2 over its own source reproduces its C; an entry keyed by the sha alone is never looked up. A stored root is a dev layout (`bin/kai`, `stage2/kaic2`, and the commit's `stage0/`, `stdlib/`, `stage2/runtime.h`), so a lane can run another commit's compiler from it to compare outputs. Nothing CI or the selfhost oracle trusts comes from it: it is a dev convenience over the same `make kaic2`. The worktree's repository may be a normal clone or a bare one. Gate: `make test-prebuilt-kaic2`.

## Before the first push — the gates that turn CI red

Each runs in seconds with a built kaic2. Run the ones a change can touch; a red that one of these would have caught costs a whole CI round.

| Gate | Catches | The fix |
|---|---|---|
| `make test-symid-names-static` | a name's text kept beside an id; a `written_text` read not in `tools/baselines/symid-written-readers/` | key by the id; list a legitimate read with its reason (the file header defines them) |
| `tools/compiler-lint-ratchet.sh` | a new `kai lint` finding in the compiler | fix the finding; its entry file goes with it |
| `make test-walker-catchall-audit` | a new `match` over many AST constructors closed by `_` | explicit arms for a walker; a pure recognizer gets an entry in `tools/baselines/walker-catchall/` with its reason |
| `make test-diag-channel-audit` | a function printing an `error:`/`warning:` line itself instead of building the diagnostic with `mk_diag` and printing it with `render_diag` | return the `Diagnostic`; a function that must print by hand is pinned in `tools/baselines/diag-channel/` with its reason |
| `make test-gates-fire`, `make test-lost-status` | a gate that passes over the defect it exists to catch; a status read after `set -e` already exited | make the gate fail, and add a case to `tests/gates_fire.py` that breaks its subject |
| `make test-errno-audit` | a raw `errno` in the runtime sources (a fiber resumes on another thread, so a cached `errno` address reads the wrong thread's value) | read it with `kai_errno()` into a local, write it with `kai_set_errno()` |
| `tools/test-check-parity.sh` | `--diags-json` disagreeing with `kai build` on a negative fixture | report the same diagnostic on both paths |
| `make -C stage2 test-copy-policies` | a program whose behaviour depends on which copies of generic functions are made (`--copies none`, `default`, `all`); it runs `examples/copies`, `examples/mono_growth` and one in forty of the runnable fixtures, and `make copy-policies-full` runs them all | the shared copy lacks something its callers know: hand it over (`shared_copy.kai`), or settle the type parameter (`instance_params.kai`) |
| `make -C stage2 test-unit-edits` | a build over a kept store whose units or messages are not those of an empty one, after random edits to a generated package (`tools/unit-edit-gate.py`; `make unit-edits-full` runs more) | a name the build reaches is not seen by `core_reach.kai`, or a function the compiler calls on its own is missing from `unit_load.kai` |
| `make -C stage2 test-unit-text` | a unit whose C changes when a module it never mentions is added, renamed or reordered, or when one it calls rewrites a body too large to be pasted; a diagnostic about a unit that changes with a body of another one | take the fact from the declaration the module names (`back_door.kai`, and `decl_iface.kai` before typing), or give it to the program unit (`program_unit.kai`) |
| `tools/test-record-layout.sh` | a `layout:` line of `stage2/runtime/record_layout.h` disagreeing with the kaikai record it mirrors | fix the line or the enumerators that read the record by slot |
| `make test-km-new-files` | a new file below `km score` C- | simplify or split along a cohesive seam |
| `examples/cache/*.sh`, `tests/*.sh` | cache keys, memo and trim behaviour of the wrapper | run the ones next to the code touched |
| `tools/baselines/rc-leak/<fixture>` | an RC leak in a new `examples/perceus` fixture | pin the measured ledger line with the fixture |

## Verification targets (root)

- `make tier0` — fast pre-commit sanity: `selfhost` + `tier0-gates` (the no-compiler audits, plus the gates that need a built `kaic2`: demos baseline, arena, heap ceiling, …). Run before committing compiler changes.
- `make tier1` — full suite, the CI merge gate (sharded as the `tier1-shard-N` targets in CI; `make test` + demos + fmt + negatives + stdlib-modules + audits + …).
- `make selfhost` — the byte-identity fixed point: `kaic2` compiles its own source to `kaic2b.c`, that compiles to `kaic2b`, which recompiles the source to `kaic2c.c`; asserts `kaic2b.c == kaic2c.c`. The definitive "did I break the compiler" check.
- `make test-pkg-cost` — `tools/pkg-test-cost.py` on a generated package of 700 modules and 400 test files: `kai test <file>` costs what the file reaches, and `--only` of three blocks a small part of a whole run. Runs in `daily-tail`; `--dirs` and `--tests` shrink the package.
- `make test-derive-linearity` — checking a program's derives allocates in proportion to its types.
- `make -C stage2 KAI_LLVM=1 test-tail-report-linearity` — reporting the tail calls that stay calls allocates in proportion to the program.
- **Trust CI for the full battery.** Locally run the minimum gate (`make selfhost` + the smoke of your change); leave `tier1`/`tier1-native` to CI.

## Adding a test target or a pin — files that do not conflict

**A fixture needs no wiring.** Drop `<name>.kai` (plus `<name>.out.expected`, or `<name>.err.expected` for a negative) into an `examples/<dir>` that has a `FIXTURES` manifest and CI runs it: `tools/fixture-dir.sh` enumerates the directory, and the directory is one `test-dir-<slug>` unit of the tier1 light pool (`/` in the path written `-`). The stdlib path is always passed.

- **Stdlib values** — a `test` block in `tests/stdlib/<module>_test.kai`; `make test-stdlib-values` finds the file by its name. `docs/testing-tiers.md` §*Stdlib tests* says when a golden program is the right form instead.
- **`FIXTURES`** — two keys, both required: `backends:` (`c`, `native`, or `c native`) and `diagnostics: fixed|regex` (how `.err.expected` lines match stderr). An optional `opt: 0` builds every fixture of the directory at -O0 on each backend (`-O0` for the C compile, `KAI_NATIVE_OPT=0` for native), the level at which an optimiser cannot hide a missing tail call, and runs each binary on an 8 MiB main stack (`KAI_MAIN_STACK_SIZE=8388608`) so a missing loop overflows on every host. A new directory of plain run-and-diff fixtures is one such file; nothing else is edited. A directory that lists `native` is also one `test-dir-native-<slug>` unit of the `native-wrapper` pool, run by tier1-native through `bin/kai` with `KAI_BACKEND=native`; native supports no in-file marks.
- **In-file marks** — a line `# fixture: test` compiles the fixture with `--test` and diffs stdout+stderr; `# fixture: no-stdlib` drops the stdlib path for a fixture that tests its absence; `# fixture: threads=<n>` runs it with `KAI_THREADS=<n>`, for output that holds only on one scheduler thread. `# fixture: negative` and `.fmt-class` (`negative` / `nonsubject`, per directory) classify a file for `tests/fmt_property.sh`; `.err.expected` already marks a negative.
- **Per-fixture facts** live in a sibling env file (`<name>.env`, or `main.env` beside a package `main.kai`), one `KEY=value` per line: `KAI_THREADS=<n>` pins the scheduler, `KAI_NATIVE_OPT=<n>` builds the fixture natively at that level, `CFLAGS=<path>...` links root-relative C shims, `KAI_TIME_SCALE=<n>` runs a fixture-directory program under that time factor. `kai_corpus_meta` in `tools/lib/corpus.sh` is the one reader (`tools/fixture-meta.sh` for a Makefile recipe); backend parity, the M:N corpus, the effects goldens and `tools/prune-differential.sh` all go through it.
- **Backend gates** (`-native`, `-asan`: one fixture, or a list, built on that backend, run and diffed against its golden, optionally with an RC-ledger bound) are rows of `stage2/gate-variants.txt` run by `tools/fixture-gate.sh`; the target name stays the one the registry lists. The script's header documents the options.
- **Anything that is not a plain fixture directory** (a script, a gate, a bespoke recipe) is one row in `stage2/test-registry.txt`: `<target> <pool>`, pools `light`, `native-wrapper`, `native-gates-1`, `native-gates-2`. Order is irrelevant; `test-light-partition` (tier0) fails on a repeated row or an unknown pool.
- **Shards** — `tools/tier1-light-plan.sh` assigns units to shards by measured cost from `tools/tier1-light-costs.txt` (generated by `tools/tier1-light-costs-refresh.sh`; an unmeasured unit gets the default cost, and every `test-dir-*` unit is elastic). The same planner splits the `native-wrapper` pool over the two `native-shard-1` slices from `tools/native-wrapper-costs.txt` (refresh: `tools/tier1-light-costs-refresh.sh --native-wrapper` on `tier1-native` logs).
- **`.PHONY`** — registry targets are phony through `.PHONY: $(TEST_LIGHT_TARGETS) $(TEST_NATIVE_WRAPPER_TARGETS)`. Any other new target declares its own `.PHONY:` line next to its recipe; never extend the long `.PHONY: all …` line.
- **Audit** — `tools/audit-test-wiring.sh` (tier0) fails on a `test-*` target no tier runs, a fixture directory with neither a manifest nor a harness mention, and a recipe that runs the compiler over an `examples/` glob without `--path ../stdlib`.
- **Gate pins** — `tools/baselines/<gate>/<key>`, one file per entry (see `tools/baselines/README.md`). Add a file to pin, edit it to lower, delete it to retire. A baseline, allowlist or ratchet that more than one open change is likely to edit is a directory of one-row files, never a single shared file: two changes touching different entries then never conflict. A ratchet reads the directory and is strict per entry: a finding with no file fails, a file with no finding fails.

## Backend parity — one fixture

To diff a fixture's output between backends, use the harness, do not hand-roll native-vs-C:

```
TARGET_BACKEND=native ORACLE_BACKEND=c BACKEND_PARITY_JOBS=1 \
  BACKEND_PARITY_DIRS="examples/perceus" tools/test-backend-parity.sh
```

`BACKEND_PARITY_JOBS=1` = serial (the parallel ratchet is false-green; serial is authoritative). `BACKEND_PARITY_DIRS` scopes the corpus. The ratchet gates against `tools/native-parity-baseline.txt` (must stay empty = full parity).

`NATIVE_PARITY_DEBUG=1` builds the native side with `--debug` over the same corpus and drops the stack trace such a binary prints on a panic before comparing. No CI job runs it; run it after a change to the debug info the native backend emits.

`BACKEND_PARITY_REFERENCE_OUT=<dir>` also stores the C result of each fixture (normalized stdout+stderr and exit code, at the fixture's thread pin or one thread); `BACKEND_PARITY_REFERENCE_IN=<dir>` lets a wasm or wasi walk compare against that instead of building the oracle. A corpus fixture without a stored result fails the gate by name; it is never rebuilt silently. `examples/web` and `examples/wasi` are walked by one gate each, which builds their oracle itself. Rechecks of a new gap always build a fresh oracle.

## Host facilities — the `KAI_HOST_*` macros

`stage2/runtime.h` puts each facility a small host cannot provide behind one macro, defined to 1 unless the build says otherwise:

| macro | facility | at 0 |
|---|---|---|
| `KAI_HOST_FIBERS` | context switch by `ucontext` | one thread, one fiber; a spawn stops the program |
| `KAI_HOST_STACK_GUARD` | mapped stacks, the guard page, the overflow handler | no stack segment: a handler that keeps `resume` stops with the message a target without the switch already prints |
| `KAI_HOST_REACTOR` | self-pipes, `poll`, the file pool | a wait (`Clock.sleep_ns`, a `File` read, `Stdin.read_line`) stops the program |
| `KAI_HOST_SOCKETS` | sockets and DNS | every `NetTcp` / `NetUdp` / `NetUnix` / `NetDns` op stops the program |
| `KAI_HOST_PROCESS` | child processes | every `Process` op but `exit` stops the program |
| `KAI_HOST_SIGNALS` | signal subscription | every `Signal` op stops the program |
| `KAI_HOST_BACKTRACE` | the stack trace of a debug build's panic | the panic prints, then one line saying there is no trace |
| `KAI_HOST_UNWIND` | the frame unwinder | a contained trap lands at once; the frames it crosses keep their references |

A stop is `kai: this host has no <facility>` on stderr and status 1. With a macro at 0 the runtime includes none of the facility's headers and imports none of its libc entry points, so nothing is left for the host to stub. Three combinations are refused at compile time: fibers without mapped stacks, sockets / processes / signals without the reactor, and `KAI_MAIN_STACK_SIZE` without fibers.

The macros are a C-backend configuration, passed through `CFLAGS` (the wrapper's own flags must then be repeated, since `CFLAGS` replaces them):

```
CFLAGS="-std=c99 -Wno-unused-function -Wno-unused-variable -O2 -DKAI_HOST_FIBERS=0 -DKAI_HOST_STACK_GUARD=0" \
  bin/kai build --backend=c app.kai -o app
```

The native runtime is two halves — the owner object, compiled per build with `CFLAGS`, and the hot bitcode, generated when the compiler is built — and only the first sees the macros; the two would disagree on the layout of a fiber.

- **Gate**: `make -C stage2 test-host-minimal` (tier 1) runs `tools/test-host-minimal.sh`: the `examples/runtime/host_minimal_*` fixtures with every macro at 0, the import check on each binary, and the runtime compiled with each facility off on its own.
- **A change to `runtime.h` that must not reach existing platforms** is checked with `tools/runtime-preprocess-diff.sh`: `cc -E -P` of the runtime at the base against the working tree, in every shape a build instantiates it, equal up to blank lines. Equal text is equal object code, so such a change needs no runtime or compile-cost measurement. The text depends on the host's headers; run it on each platform. A PR labelled `runtime-text-identical` is held to it in CI on Linux x86_64 (`tier1`, under GCC and clang); the label is read when the step runs, so one set after the PR opened counts on a re-run.

## WebAssembly — a module and its host

Under `__wasm__` the eight `KAI_HOST_*` macros default to 0 (a build may still define one); `File` runs its work in place, since there is no reactor and one fiber has nothing to hold. WebAssembly is reached through the C backend and a cross compiler, or through the native backend (below); wasi-sdk 34 is pinned in `tier1.yml` by URL and checksum. The wrapper honours `CC` and `CFLAGS`; the cache and the link flags of a macOS host do not apply to wasm, so the build is single-unit:

```
CC=$WASI_SDK/bin/clang \
CFLAGS="--target=wasm32-wasip1 -O2 -mexception-handling -mtail-call -mllvm -wasm-enable-sjlj -mllvm -wasm-use-legacy-eh=false \
        -D_WASI_EMULATED_SIGNAL -D_WASI_EMULATED_MMAN -D_WASI_EMULATED_PROCESS_CLOCKS -D_WASI_EMULATED_GETPID \
        -lwasi-emulated-signal -lwasi-emulated-mman -lwasi-emulated-process-clocks -lwasi-emulated-getpid -lsetjmp" \
KAI_BACKEND=c bin/kai build app.kai -o app.wasm
node stage2/web/kai_host.mjs app.wasm
```

`stage2/web/kai_host.mjs` instantiates the module with the `wasi_snapshot_preview1` imports it uses, line-buffers fd 1 and 2 to the console (and to `#kai-stdout` when the page has one) and resolves `run(wasm, opts)` with the exit status. It needs a node with exnref (24.15 or later; an older node takes `--experimental-wasm-exnref`, set through `WASM_NODE_FLAGS`). A module that spawns fibers or keeps continuations also needs JSPI; the host refuses it at load on an engine without, and the gate retries such a program with `--experimental-wasm-jspi`.

- **Gate**: `TARGET_BACKEND=wasm WASI_SDK=<dir> NATIVE_PARITY_RATCHET=1 tools/test-backend-parity.sh` builds each corpus fixture for the oracle (C backend on the host) and for wasm, runs the second under node at `KAI_THREADS=1`, and compares output and exit status. `tools/wasm-parity-baseline.txt` lists the fixtures allowed to differ: a new difference fails, a closed one must be removed. CI runs it as `tier1-wasm` in the scheduled runs of `main` (`docs/testing-tiers.md` §Jobs that a pull request does not run), on the corpus plus `examples/web/`, one fixture per class of program.
- The host grants no filesystem and no stdin: fixtures that read files, stdin, `PATH` or `/tmp` differ and sit in the baseline.

### wasm32-wasi

`kai build --target=wasm32-wasi` compiles the same way with `-DKAI_HOST_JS=0`: no `kai` or `kai_js` import, no stack exports, and `KAI_HOST_FIBERS` defaults to 0, so the module is one file a WASI runtime loads. A program whose link still imports the `kai` context switch (fibers, actors, kept continuations) is rebuilt with `-DKAI_WASM_SWITCH=1` (through the backend that was requested; the native one links the `wasm32-wasi-switch` bitcode) and merged with `stage2/wasi/switch.wat` by binaryen's `wasm-merge` (CI pins binaryen 133); it runs only on an engine with the stack-switching proposal (`wasmtime -W stack-switching=y`, x86_64). `kai run --target=wasm32-wasi` runs it on `wasmtime` from `PATH` with the current directory preopened (`KAI_WASI_DIRS` replaces the list).

- **Gate**: `TARGET_BACKEND=wasi NATIVE_PARITY_RATCHET=1 tools/test-backend-parity.sh` builds each corpus fixture with `bin/kai build --target=wasm32-wasi` and runs it under `wasmtime` (with `-W stack-switching=y` where the engine has it) with `.` and `/tmp` preopened. A fixture whose `main` the target refuses (sockets, signals, `Js`, `Process` beside a fiber effect) is counted `refused`, not as a failure; `tools/wasi-parity-baseline.txt` lists only real differences. CI runs it in the `tier1-wasm` job, after the wasm walk whose C results it reads, together with `tools/test-wasi.sh`, which checks `kai run`'s arguments, environment, stdin, exit status, preopens and diagnostics.

### The native backend for WebAssembly

`KAI_NATIVE_TARGET=wasm32-wasi|wasm32-browser` (set by `kai` from `--target`) makes kaic2 build the module for `wasm32-unknown-wasip1` / `wasm32-unknown-unknown` instead of the host: the triple and target machine come from the target, relocation is static, `_setjmp` becomes `setjmp` for the wasm sjlj lowering, and cleanup pads take `__gxx_wasm_personality_v0`. LLVM keeps `invoke` only under the wasm exception model, which the C API cannot select, so `stage2/llvm/llvm_wasm_eh.cpp` (compiled by `stage2/Makefile` when `llvm-config` lists WebAssembly, `-DKAI_LLVM_WEBASSEMBLY`) sets it on the target machine. A kaic2 without that target stops with "this kai was built without the WebAssembly LLVM target".

The layout follows 32-bit pointers through two rules: the evidence blob and node are `i64` cells, indexed by `kaix_ev_op_at` / `kaix_ev_set_op` at an 8-byte stride; and `cons` cells keep an 8-byte stride between `head` and `tail`, because the emitter reads them as variant slots.

`tools/gen-runtime-bc.sh` writes `stage0/runtime_{llvm,inline}.<target>.bc` for `wasm32-wasi`, `wasm32-wasi-switch` (the same runtime built with `-DKAI_WASM_SWITCH=1`) and `wasm32-browser` when a wasi-sdk sysroot is found (`WASI_SYSROOT`, `KAI_WASI_SDK`, `WASI_SDK`, or the `kai` cache), using the clang that matches the libLLVM (wasi-sdk's own clang is newer and cannot write them). Each `runtime_inline` twin is written trimmed by `tools/runtime-bc-trim.c`, built against the same libLLVM, so a partition does not trim it again. The `.macros` file beside each records its `-DKAI_*` macros; `kai` stops a build whose `CFLAGS` set others, and kaic2 refuses bitcode of another architecture than the target.

- **Gate**: `TARGET_BACKEND=wasi|wasm WASM_BACKEND=native NATIVE_PARITY_RATCHET=1 tools/test-backend-parity.sh` against `tools/{wasi,wasm}-native-parity-baseline.txt`; it prints `SKIP` when the kaic2 has no WebAssembly target. CI runs it as `native-wasm` in `tier1-native.yml`, on the same terms as `tier1-wasm`, against the C results the `native-parity` jobs store.

## Traps (verified, recurring)

- **`stage2/main.kai` is a stub**, not the compiler. The compiler is the hundreds of modules it reaches through `import compiler.driver`.
- **`kai fmt` is in-place destructive** — never run it on compiler/stdlib sources; redirect output to `/tmp`.
- **`runtime.h` has TWO copies** (`stage0/runtime.h` + `stage2/runtime.h`). A runtime prim/handler added to one must be added to BOTH; they change together.
- **`stage2/runtime.h` is an umbrella over `stage2/runtime/*.h`.** The parts are fragments with no guards of their own; anything that reads the runtime by path (tarball, bootstrap seed, bitcode staleness key, `runtime-global-audit`, build-cache keys) takes the umbrella and every part, and `cli_runtime_headers` is the one helper the `kai` caches key through. The compiler's own libLLVM C-API glue (`llvm_bridge.h` and the files it includes, plus `llvm_wasm_eh.cpp`) lives in `stage2/llvm/`, outside the user runtime: `runtime.h` includes the bridge only under `KAI_LLVM` or `-DKAI_LLVM_BRIDGE`, which `stage2/Makefile` passes (`COMPILER_DEFS`) to every build of kaic2 itself and no user build sets; the installed `share/kaikai/include` does not carry the directory. The bootstrap seed ships `llvm/` beside `runtime.h` because its C-only build of the compiler needs the stubs. Anything that reads the compiler's runtime text (bitcode staleness key, `runtime-global-audit`, the namespace gates, the seed) takes `stage2/llvm/*.h` too.
- **Header prerequisites are hand-declared.** Stage 1 and stage 2 compile a *generated* `.c` whose `#include "runtime.h"` make cannot see, so each rule names the header it actually binds under its own `-I` order (`stage2` → `stage2/runtime.h`, `stage1` → `stage0/runtime.h`). Adding a rule that compiles either translation unit means adding that prerequisite too, and only that one — naming a header the TU never reaches turns unrelated edits into a ~70 s `-O2` rebuild. `make test-header-deps` (tier 0) asserts both directions.
- **The native paths compile a COPY of the entry file**, not the file the user named — under the run's `$tmp` — because `kaic2` derives the object path and the cache keys from the path it is handed. Anything that renders that path back to the user (diagnostics, DWARF) must map it to the real source: `kai` corrects the captured stderr (`cli_plan.rewrite_paths`), and `KAI_DEBUG_SRC` does the same for the DIFile. The C path never copies. Gate: `make test-native-diag-path` (tier 1, and the tier1-native shard 2).
- **A `KAI_LLVM=1` link does not prove native works.** A `kaic2` compiled by `kaic2` can link libLLVM and still crash emitting native, and neither `selfhost` nor a C-backend run notices. The link recipe runs `tools/native-probe.sh` (a one-line `--emit=native`) on the fresh binary and deletes it when the probe fails; `KAI_NATIVE_PROBE=0` skips the probe to keep a broken binary for diagnosis. Gate: `make test-native-probe` (tier 0).
- **mtime trap**: make decides rebuilds by timestamps, which don't survive a checkout or artifact download. After such, the binary chain may look stale; `make` rebuilds what it thinks is needed.
- **Doc-only changes** (diff confined to `docs/`, root `*.md`, `LICENSE`) skip every tier locally and in CI (`paths-ignore`). Code paths always trigger tiers.
