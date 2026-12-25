# Package management

> **v1 status (2026-05-09):** the v1 surface in this document is
> live (issue #405). Manifest parsing, lockfile, cache, git-based
> resolution with transitive deps + minimum-version selection,
> and the full `kai init` / `add` / `fetch` / `install` /
> `update` / `show` command surface ship together. Out-of-scope
> items are listed at the end and pinned to follow-up issues.

kaikai uses a Go-style package manager: a `kai.toml` manifest
declares dependencies, the driver resolves them on demand, and
each dependency exposes `pub` modules that the consumer imports
under the dep's declared name.

## Manifest format (`kai.toml`)

The minimal manifest:

```toml
name = "myapp"
version = "0.1.0"

[dependencies]
greet = { path = "../lib_greet" }
manutara = { source = "github.com/lnds/manutara", ref = "v0.1.0" }
kohau = "github.com/lnds/kohau@v0.2.0"
```

Three forms are accepted for a dependency value:

1. **String shorthand** — `"<source>@<ref>"`. Equivalent to the
   inline-table form below; the `@` splits at the first
   occurrence.
2. **Inline table with `source` + `ref`** — explicit form, useful
   when the source URL itself contains `@`.
3. **Local path override** — `{ path = "../local-thing" }`. The
   driver resolves the path relative to the manifest's directory
   and injects an absolute `--path` flag for it. Useful for
   workspace-style development before publishing.

Top-level keys recognised by the v1 parser:
`name`, `version`, `[dependencies]`, `[native]`, `[completions]`,
`[fmt]`. Any other
top-level keys are ignored (forwards-compatible with future
extensions).

`[fmt]` holds the formatter's settings for the package. Its one key
today is `width`, the line width `kai fmt` lays every file under the
manifest out against (`docs/fmt-width.md`); `kai fmt --width N`
overrides it for one run, and 100 applies when neither is given:

```toml
[fmt]
width = 80
```

The manifest is parsed by `stdlib/encoding/toml.kai` (a hand-
written subset decoder; see the module header for the supported
subset). The driver shells out to `tools/kai-pkg` (a
kaikai-compiled CLI) for everything that touches the manifest.

## Native dependencies (`[native]`)

A package that binds C ships the binding as part of its dependency
contract, so a consumer never wires a shim in by hand:

```toml
[native]
sources = ["c/terevaka_term.c"]   # vendored C, relative to this package
include = ["c"]                   # -I dirs for compiling those sources
libdirs = ["lib"]                 # -L dirs at link, relative or absolute
libs = ["sqlite3"]                # system libraries, -l<name> at link
pkg-config = ["libpq"]            # --cflags for the sources, --libs at link
```

The table lives in the layer that resolves dependencies, *below*
every verb: `kai build`, `run`, `test`, and `install` all honour it,
including a library running its own tests against its own shim.
Declarations propagate transitively — the consumer names the package,
and the toolchain knows where the files are because it put them there.
Paths stay relative to the declaring package, so the cache layout
never leaks into a consumer's build.

**`sources` vs `libs` are different problems, kept apart.** A vendored
source always works: the `.c` travels with the package and compiles on
the consumer's machine. A system library may be absent there through
nobody's fault; when a link fails, the driver names the package and
the library so the failure is actionable (`kai: note: package 'kohau'
links system library 'sqlite3'`), and points at `libdirs`/`pkg-config`
for a library that is installed but off the linker's search path.

**Locating a system library.** `libdirs` adds `-L` dirs to the link,
spelled like `include` (relative to the package, absolute allowed) — a
keg-only Homebrew formula or a Postgres.app install is the usual case.
`pkg-config` names `.pc` files; at build time the driver asks
`pkg-config --cflags` and `--libs` for each one (`$PKG_CONFIG` names
another tool), compiles the declaring package's sources with the
former and adds the latter to the link. A missing tool or an unknown
name fails the build before anything compiles, naming the package and
the `.pc`.

**Per-module tables.** A package that binds independent libraries
keys its tables by module, so a shim travels with whatever imports
it and nothing else:

```toml
[native.sqlite]                   # this package's sqlite.kai
sources = ["c/sqlite_shim.c"]
libs = ["sqlite3"]

[native."db.pg"]                  # db/pg.kai: a nested path is quoted
sources = ["c/postgres_shim.c"]
pkg-config = ["libpq"]
```

A module table takes the same keys as `[native]`, and its sources
compile and its libraries link only when the consumer's build imports
that module, directly or transitively; a consumer of `sqlite` never
needs libpq. The module path is relative to the package, resolved
under the directory of its entry or its root. The driver learns what
a build imports from the compiler's import-closure listing (`kaic2
--guard-inputs`), queried only when the graph declares a module table.
A bare `[native]` keeps applying to the whole package; its `include`
and `pkg-config` also reach the module tables' sources, while a module
table's own reach only its own. An unquoted `[native.db.pg]` is a TOML
table nested below `[native.db]`, not a module, and fails the build
naming the quoted form. Failures name the table: `failed to compile
native source c/postgres_shim.c (package 'kohau' [native."db.pg"])`.

**One compile per shim.** Sources compile to objects cached by content:
compiler, flags, target arch, source path and text, the headers under the
declaring package's `include` dirs, and every file the C compiler lists
as read (`-MD`), system headers and `#include`d `.c` files alike. The
binary memo keys on the same list. Two consumers with the same
toolchain share one compile of a fetched dependency; a change to the
toolchain or to a file read re-keys. The
cache extends the *build* cache (`nativedep/` beside the modular object
caches), not the sha-keyed package cache — the object depends on the
consumer's toolchain, which the package cache must not.

**Diamond dedup.** Native entries are keyed by resolved package and table, and
the lockfile already resolves one entry per source. When A and B both
depend on the same shim-binding package, its shim compiles and links
exactly once.

**Scope: declarative only.** `sources`, `include`, `libdirs`, `libs`,
and `pkg-config` — no build scripts, no arbitrary compile flags. A
build script is code running on the consumer's machine at install time
(attack surface, a reproducibility hole), and free-form flags turn the
manifest into a build system. Shim sources must be self-contained C99 compiling with
default flags; a binding that needs detection or codegen is out of
scope for the manifest.

**Precedence.** `CFLAGS` stays the escape hatch and wins: shim
compiles put `$CFLAGS`-derived flags before the package's own `-I`
dirs, and a `.c` passed on `CFLAGS` still rides the link line as
before. `KAI_NATIVE_DEPS=0` disables the whole channel, restoring the
pre-`[native]` behaviour for A/B comparison.

**Diagnostics.** A machine without a C compiler fails before anything
compiles, with one sentence naming the packages whose shims require
one. A link that fails while a resolved dependency ships `.c` files
its manifest does not declare gets a note naming the package and the
missing `[native]` contract.

Both backends receive the declarations: the shim objects and the
`-L`/`-l`/pkg-config flags join every link line (C and native alike). The `[native]` table
is an additive `kai.toml` schema change — per `docs/editions.md`,
additions are non-breaking, so no edition bump is involved.

## Shell completions (`[completions]`)

A CLI is not usable from its binary alone. A package declares the
completion scripts it ships and `kai install` places them, the same
way `[native]` declares vendored C:

```toml
[completions]
zsh  = "completions/_foo"
bash = "completions/foo.bash"
fish = "completions/foo.fish"
```

Paths are relative to the declaring package. Each file goes to the
vendor directory its shell already searches, under the toolchain
prefix — no root, no system directory to detect:

```
$KAIKAI_HOME/share/zsh/site-functions/_foo
$KAIKAI_HOME/share/bash-completion/completions/foo
$KAIKAI_HOME/share/fish/vendor_completions.d/foo.fish
```

The destination filename comes from the manifest's `name`, not from
the source path, so the file lands under the name the shell looks for
regardless of how the package spells it in its repository.

**The directory is wired once, not per package.** `install.sh` adds
the three directories to the shell's search path when it installs the
toolchain, so every later `kai install` just works. `kai install`
prints the line for the user's shell when that wiring is absent — a
Homebrew prefix, a hand-built checkout — and never edits a startup
file itself: that is the installer's job, done once with consent.

**zsh prepends.** The directory goes at the *front* of `fpath`.
Appended, a stock function of the same name still wins, and zsh ships
functions that claim short names: `_mh` claims `mark`, and when MH is
absent it returns non-zero rather than declining, which suppresses
even the default file completion. A user of such a package sees
`mark <TAB>` offer nothing at all. Prepending is what fixes it.

**Scope: declarative only**, on the same grounds as `[native]`. Three
known shells, a fixed destination each, no hooks — a post-install
script is code running on the consumer's machine, which the manifest
does not do. A key naming a shell this release cannot place is
ignored, so a manifest is free to name a fourth one early. A path that
escapes the package (absolute, or with a `..` hop) or names a file the
package does not ship is skipped with a warning; the binary still
installs, because a manifest typo is not a reason to withhold a
working command.

`kai upgrade` and a re-run of `install.sh` replace `share/kaikai/` and
leave these three directories alone: the toolchain ships none of them,
so everything there is what an installed package put there.

`[completions]` is an additive `kai.toml` schema change: no edition
bump, and a manifest without it installs exactly as before.

## Driver commands

### `kai init <name>`

Writes a stub `kai.toml` in the current directory with the given
package name, version `0.1.0`, and an empty `[dependencies]`
section. Errors out if `kai.toml` already exists.

```sh
$ kai init myapp
kai-pkg: wrote kai.toml for package 'myapp'
```

The package name must match the grammar

```
package_name := [a-z][a-z0-9_-]*
```

i.e. lowercase ASCII alphanumerics plus `_` and `-`, starting
with a letter. The same shape is used by Cargo, Go modules, and
Hex.pm and avoids every downstream pitfall: spaces and slashes
break import resolution, `@` collides with the `kai add foo@v1`
syntax, leading dashes parse as flags, and `..` enables path
traversal in the cache layout. `kai init` rejects names that
fall outside this grammar with a non-zero exit and leaves
`kai.toml` untouched (issue #419).

### `kai fetch`

Reads `kai.toml` from the current directory (or the nearest
ancestor) and resolves dependencies. Local-path deps are reported
as resolved; git-source deps are cloned (via
`git clone --depth 1 --branch <ref>`) into the package cache, the
HEAD commit is captured, and `kai.lock` is rewritten with each
package's `(name, source, ref, sha)`. Idempotent: a second run
with a populated cache prints `cached <name>` instead of
`fetching`.

```sh
$ kai fetch
kai-pkg: resolving 2 dependency(ies)
  resolved local: greet -> ../lib_greet
  fetching manutara (github.com/lnds/manutara @ v0.1.0)
kai-pkg: wrote kai.lock with 1 entry(ies)
```

`kai run` and `kai build` fetch automatically when they detect a
manifest with git deps but no `kai.lock` (or when a pinned cache
directory has gone missing). Users do not need to run `fetch`
manually before the first `run`; it exists for prefetching in CI
and for regenerating a lockfile without building.

> This capability was called `kai install` before the name was
> given to binary installation. `kai install` with no argument
> still resolves dependencies and prints a deprecation notice; it
> changes meaning at the next edition boundary.

### `kai install [<spec>]`

Builds a package and installs its binary into `$KAIKAI_HOME/bin`
(default `~/.kaikai/bin`) — the directory the `curl | sh`
installer already put on `PATH`. The Rust and Go analogues are
`cargo install` and `go install`.

```sh
$ kai install .                                # the cwd's package
$ kai install github.com/lnds/pepito           # a git source
$ kai install github.com/lnds/pepito@v1.2.0    # pinned to a ref
$ kai install --list                           # what is installed
```

The binary is named after the manifest's `name`, not the source
URL, so `kai install github.com/lnds/pepito` yields `pepito`. The
`@<ref>` suffix is the same form `kai add` parses and accepts a
tag, branch, or SHA; without it a git source resolves to `main`.

Overwriting an installed binary requires `--force`, matching
Cargo. Without it a second install of the same name exits
non-zero and leaves the existing binary in place, so a
half-finished build never replaces a working command.

Two guards exist because this directory is shared with the
toolchain, which is not true of `~/.cargo/bin`:

- **Reserved names.** A package whose `name` collides with a
  toolchain binary (`kai`, `kaic2`, `kai-pkg`, `kai-lsp`, and
  anything else the prefix ships) is refused rather than silently
  renamed. The set is derived by listing the prefix's `bin/` and
  `libexec/kaikai/`, so a binary added to a future release is
  reserved the day it ships instead of when someone remembers to
  update a list.
- **`kai upgrade` and `install.sh` preserve installed binaries.** Both
  replace what the release ships and leave the rest of the prefix in
  place. A name the new toolchain has since claimed becomes the
  toolchain's; `kai upgrade` reports that conflict, and removes a
  `bin/` file that is neither shipped nor in the install ledger. A
  failure or an interrupt leaves one whole version, never a mix.

A package that declares `[completions]` also gets its completion
scripts installed under `$KAIKAI_HOME/share`, with the line the user's
shell needs printed when that directory is not searched yet.

A library has no entry point, so there is nothing to install: the
command says so directly rather than failing at link time.

```
$ kai install .
kai: error: package 'mylib' has no entry point (main.kai not found)
  a library has no binary to install; only packages with an entry
  point can be installed
```

#### The install ledger

`$KAIKAI_HOME/.kai-installed` records one tab-separated
`<name>\t<source>\t<ref>` line per installed binary — the
analogue of Cargo's `.crates.toml`. It is what `--list` reads,
what `kai upgrade` consults to know which binaries are the
user's, and what makes a name in `bin/` distinguishable from a
toolchain file. A future `kai uninstall` reads the same file.

### `kai add <source>[@<ref>]`

Append a dependency to `kai.toml` and refresh the lockfile in
one step. Source forms:

```sh
kai add github.com/lnds/manutara@v0.1
kai add github.com/lnds/kohau                # ref defaults to "main"
kai add git@github.com:lnds/kohau@v0.2       # SSH; also ssh://git@host/path
kai add /abs/path/to/local-bare-repo@v1.0    # local clone for testing
```

The ref follows the first `@` of the path: one before the host names
the user of an SSH or HTTP source. The package name is derived from
the last segment of the source URL. The rest of `kai.toml`, comments
included, stays as it was written.

`kai add` is atomic with respect to manifest mutation: the source
is cloned first, and `kai.toml` is only updated if the clone
succeeds. A failed clone (bad URL, missing ref, network error)
exits non-zero and leaves `kai.toml` and `kai.lock` untouched, so
the working tree never drifts into an inconsistent state.

### `kai update [<name>]`

Re-fetch dependencies and refresh `kai.lock`. With no argument,
all deps are refreshed; with one argument, only that package is
re-resolved and every other one keeps the commit the lock pins. A
failed update leaves `kai.lock` as it was.

### `kai show`

Reads `kai.toml` and prints its parsed contents. Useful for
debugging the parser; not part of the long-term command surface.

### Manifest parse errors

When `kai.toml` fails to parse, every kai-pkg subcommand
(`show`, `install`, `add`, `update`, `paths`) prints a one-line
diagnostic of the form `kai-pkg: kai.toml: parse error` to stderr
and exits with status 2. The manifest is never silently treated
as empty — a broken manifest is a hard error, not a fallback into
"no dependencies", because masking the parse failure leads CI
scripts to believe `kai fetch` succeeded and proceed to a
downstream `kai run` / `kai build` that fails with a less obvious
error elsewhere (issue #420).

### `kai run` / `kai build` (auto-resolution)

`kai run` and `kai build` walk up from the entry file looking
for a `kai.toml`. If found, the driver:

1. Reads both manifest and `kai.lock`.
2. If git deps are declared but the lock is missing or any
   pinned cache directory has gone missing, resolves them
   first (transparent auto-fetch).
3. Invokes `kai-pkg paths` to emit one `<name>\t<abs-path>` line
   per local-path dep AND every entry in the lockfile (so
   transitive git deps are included automatically).
4. Injects `--path <abs>` flags for kaic2.

No flag is needed on the user's part; the manifest is the single
source of truth.

```sh
$ kai run examples/packages/local_path/app/main.kai
Hello, kaikai!

$ kai run examples/packages/transitive/main.kai
  fetching util (... @ v0.1.0)
  fetching greet (... @ v0.1.0)
kai-pkg: wrote kai.lock with 2 entry(ies)
Hello from git, transitive! (shouted)
```

## Package-aware build (issue #658)

`kai build`, `kai run`, `kai test`, `kai bench`, `kai check`,
`kai fmt`, and `kai watch` accept a **package spec** in place of a
single `.kai` file. The spec is one of:

| Spec                | Meaning                                                     |
| ------------------- | ----------------------------------------------------------- |
| (omitted)           | The cwd package. Reads `kai.toml`, uses `entry` (default    |
|                     | `main.kai`), and writes the binary to the package name.     |
| `.`                 | Same as omitting — the dot is an explicit, scriptable form. |
| `./<sub>`           | A sub-package. `<sub>` must carry its own `kai.toml`; the   |
|                     | binary lands inside `<sub>/` so the surrounding tree stays  |
|                     | undisturbed.                                                |
| `./...` (test only) | Walk the cwd subtree and run `kai test` for every directory |
|                     | with a `kai.toml`. Exit code is the OR of every sub-run.    |
| `<file>.kai`        | Legacy file mode — unchanged from earlier versions, so      |
|                     | every prior invocation keeps working byte-for-byte.         |

The shape mirrors `go build`, `go run .`, and `go test ./...`. The
distinction between package and file is made explicit by the
leading `./` (or absent argument); a bare token without an
extension is rejected with a clear diagnostic.

### `entry` field

The manifest may override the conventional `main.kai`:

```toml
name = "notes"
version = "0.1.0"
entry = "src/main.kai"
```

If the manifest declares an entry that does not exist, the driver
errors out before invoking the compiler:

```
kai: error: kai.toml declares entry = 'src/main.kai' but
src/main.kai does not exist
```

Layouts that keep sources under `src/`, `app/`, etc. configure
the entry once and forget about it.

### Sub-packages

A sub-directory becomes a sub-package by carrying its own
`kai.toml`. `kai build ./sub` resolves `./sub/kai.toml`, picks its
entry (default `main.kai`), and writes the binary into `./sub/`.
The parent package is unaffected — both can ship independent
binaries from the same checkout. A directory without `kai.toml` is
rejected:

```
$ kai build ./not_a_package
kai: error: ./not_a_package has no kai.toml — sub-packages must
declare their own manifest
```

### Module-qualified imports

When a package is named `notes` in `kai.toml`, a file inside the
package can write either form:

```text
import store          # bare — resolves against the manifest dir
import notes.store    # qualified — resolves against the parent dir
                      # via the existing dotted-path rule (a.b -> a/b.kai)
```

The driver makes the manifest's parent directory a search path so
the qualified form lands on `<parent>/notes/store.kai` (= the
manifest dir's `store.kai`) on the first try. No changes to
`kaic2` were needed — the existing `module_to_path` already
translates dots to slashes. Both forms continue to work; the
qualified form is recommended when a package wants to be explicit
about the package boundary it is crossing.

### Transitive test discovery

`kai test ./...` walks the cwd subtree and runs `kai test` once
per `kai.toml`. Packages are visited in `find`'s default order
(lexicographic per level); aggregate exit code is the OR of every
sub-run, so CI fails the moment any package's tests do. A package
with no entry file is visited like any other when it owns
`*_test.kai` files — a library's suite is discovered from the files
it owns, not from an entry graph. Only a package with neither an
entry nor tests is skipped, with a `SKIP <pkg>` line on stderr; the
run continues.

### Report modes over a package

`kai typecheck` and `kai lint` take the same specs `kai build` does
(nothing, `.`, `./<sub>`, or a file). Over a package with an entry
they run once from that entry, so the whole import graph is covered
in a single pass. Over a package with no entry there is no graph to
walk, so every module the package owns — plus the `tests/` sibling —
is checked as its own root, the way `kai fmt` formats them. A
directory with no manifest and no entry is still a usage error: the
package form widens what a package reaches, it does not make every
directory a target.

The exit codes are unchanged by this: `kai typecheck` exits 1 when
any module fails the front end, and `kai lint` keeps the exit code
it has in file mode — 0 over a module whose types do not check,
because a lint never blocks on a diagnosis it did not make.

### Fixtures

The reference fixtures for the package-aware shape live under
`examples/packages/`:

- `build_hello/` — `kai build` with no arguments.
- `build_entry_override/` — `entry = "src/main.kai"`.
- `build_sub_package/` — `kai build ./sub` against a sibling
  manifest.
- `build_module_qualified/` — `import <pkgname>.<module>` shape.

Each fixture has its own `README.md` with the reproducer.

## Architecture

The package manager is split across three components:

1. **`stdlib/encoding/toml.kai`** — hand-written TOML decoder for
   the manifest / lockfile subset. Exposed publicly so user code
   can also parse TOML; **not** loaded by `stage2/Makefile`
   (kaic2 self-host doesn't depend on it). Style mirrors
   `stdlib/encoding/json.kai`.
2. **`tools/kai-pkg/main.kai`** — kaikai-compiled CLI that owns
   `kai.toml` reads/writes and dependency resolution. The driver
   auto-builds it on first use (dev layout) or relies on a
   pre-built binary at `libexec/kaikai/kai-pkg` (installed
   layout).
3. **`kai`** (`tools/kai/`) — the driver. `cli_manifest.find_dir`
   walks up looking for `kai.toml`; `cli_pkg.path_flags` consumes
   `kai-pkg paths` and emits absolute `--path` flags for kaic2, each
   with a `--package-root` flag naming the manifest directory that
   owns it. kaic2 gives every module the id of the deepest declared
   root that holds its file (the standard library has its own), so a
   dependency vendored under the package is a package of its own.
   `kai init` / `kai install` / `kai show` drive the kai-pkg
   binary.

This split keeps the parser reusable as a stdlib component, gives
the package manager a real type system to work with (instead of
shell), and avoids touching kaic2 itself.

## Cache layout

```
$KAIKAI_CACHE / $XDG_CACHE_HOME/kai/pkg /
~/.cache/kai/pkg (Linux) / ~/Library/Caches/kai/pkg (macOS)
  └── <slug-of-source>/
      └── <sha>/
          └── (clone of the repo pinned at that commit)
```

Slugification: protocol prefixes (`https://`, `ssh://`,
`file://`, `git@`) and leading `/` are stripped; remaining
filesystem-unfriendly characters become `_`. Path separators
inside the source are kept so the cache mirrors upstream
structure (`github.com/lnds/manutara/abc123def456.../`).

A clone is made beside its entry and renamed into place once it is
complete, so a failed or interrupted fetch leaves no entry.

The leaf is the resolved commit SHA, not the user-facing ref
(issue #421). Content addressing means each entry's name matches
its contents: branch refs that move upstream do not overwrite
older cached SHAs, and a lockfile-pinned SHA always finds its own
tree on disk regardless of where the branch tip is now.

The `cache` field is **not** written to `kai.lock` — it is
derived from `KAIKAI_CACHE_ROOT + source + sha` at install time.
This keeps the lockfile reproducible across machines with
different cache roots.

## Lockfile format

`kai.lock` is generated TOML with one `[[package]]`
array-of-tables entry per resolved git dependency. Local-path
deps are not pinned (they have no SHA).

```toml
# kai.lock — generated by kai-pkg. Do not edit by hand.

[[package]]
name = "manutara"
source = "github.com/lnds/manutara"
ref = "v0.1.0"
sha = "abc123def456..."
```

The lockfile is canonical: parsing then re-encoding via
`toml_round_trip` produces a byte-identical file (the
`lockfile_reproducibility` fixture asserts this across two
clean caches).

## Minimum-version selection

For each unique `source`, the resolver picks the **maximum** of
all declared `ref` values (Go MVS). This handles diamond deps
where two transitive deps require different versions of the
same module: the resolution promotes everyone to the higher
version. A run of digits compares as a number and the rest byte by
byte, so `v0.1.0` < `v0.2.0` < `v0.10.0`. Pre-release tags have no
rule of their own: `v1.0.0-rc1` is above `v1.0.0`.

When another package raises a dependency above the ref your manifest
names, its lock entry also records that ref as `wanted`. Changing the
ref in `kai.toml`, up or down, makes the entry stale, and the next
build resolves again.

## Reference fixtures

Fixtures live under `examples/packages/` and run via
`tools/test-packages.sh` (`make test-packages`). The ones worth
knowing by name:

| Fixture | Demonstrates |
|---|---|
| `local_path/` | `{ path = "..." }` override; relative path resolved against the manifest dir. |
| `simple_dep/` | Single git-source dependency cloned to cache, SHA pinned in lock. |
| `transitive/` | `util` depends on `greet`; both fetched, lockfile contains both, transitive `--path` injection works. |
| `lockfile_reproducibility/` | Two clean `kai fetch` runs from the same manifest produce byte-identical `kai.lock`. |
| `install_binary/` | `kai install <spec>` from a local path and a git source, `@<ref>` pinning, `--force`, `--list`, and the two refusals (reserved name, library with no entry point). |
| `library_report_modes/` | `kai typecheck` / `kai lint` over a package with no entry point: every module is reached, an ill-typed one fails typecheck, and lint still exits 0. |
| `upgrade_preserves_installed/` | `kai upgrade` replaces the toolchain without evicting binaries `kai install` put in the shared `bin/`. |

Git-based fixtures depend on bare repos generated by
`tests/fixtures/git-fixtures/setup.sh`; manifest paths render
from `*.toml.template` via `examples/packages/render-fixtures.sh`.
This setup keeps fixtures self-contained and free of external
network dependencies.

```sh
# One-time setup:
tests/fixtures/git-fixtures/setup.sh
examples/packages/render-fixtures.sh

# Then any fixture works:
bin/kai run examples/packages/transitive/main.kai
```

## Out of scope (post-1.0)

- **Registry / publish / search**.
- **HTTP-based sources** beyond git (raw archives, etc.).
- **Workspace mode** (multi-package monorepos with shared lock).
- **Build-time scripts** / generated code.
- **Pre-`kai fetch` SHA-256 of the cloned tree** for tamper
  detection — the git SHA already pins the content, but a
  post-clone hash would catch local cache corruption.
- **Full semver ref comparison**: pre-release and build-metadata
  precedence, version ranges.

## Publishing a package — migration guide

For an existing kaikai project that wants to become a publishable
package others can `kai add`, the migration is mostly file layout.

### Recommended layout

```
mypkg/
├── kai.toml              # manifest of the package
├── README.md
├── LICENSE
├── lib/                  # importable code; this is what consumers see
│   ├── core.kai
│   ├── parser.kai
│   └── ...
└── examples/             # demos using the package locally
    ├── kai.toml          # manifest with `mypkg = { path = ".." }`
    └── basic/
        └── main.kai
```

The resolver looks for the package's importable code under `lib/`.
When a consumer runs `kai add github.com/<owner>/mypkg@<ref>`, the
driver injects `<cache>/mypkg/<sha>/lib` into the compile path, so
`import mypkg.core` resolves to `<cache>/mypkg/<sha>/lib/core.kai`.

If your project today has lib + demos at the repo root (a common
pre-package-manager pattern), the migration is:

1. Move every `.kai` file that is part of the public surface into
   `lib/`.
2. Move demos / showcases into `examples/<name>/main.kai`.
3. Write a `kai.toml` at the repo root with `name`, `version`, and
   any dependencies the library itself needs.
4. Write `examples/kai.toml` declaring the package as a local-path
   dependency: `mypkg = { path = ".." }`. This lets your demos
   compile during development against the in-tree code, using the
   same import paths an external consumer will use.
5. Verify a demo compiles: `cd examples/basic && kai run main.kai`.
6. Tag the release: `git tag v0.1.0 && git push origin v0.1.0`.
7. Announce the source URL: `github.com/<owner>/mypkg@v0.1.0`.

Source code does **not** change — `import mypkg.core` works
identically pre- and post-migration. Only the file layout shifts.

### Internal imports inside the package

A file in `lib/parser.kai` that needs `lib/core.kai` writes
`import mypkg.core` — same as an external consumer would. The
package always names itself by the manifest `name`. This keeps
your code uniform: no special "internal" import paths.

### Versioning

Pre-1.0, follow `0.MINOR.PATCH` with breaking changes bumping
MINOR (cz convention). Tag every release. Consumers pin to a tag
(`@v0.2.0`), a branch (`@main`), or a SHA (`@abc1234`). Tags are
the convention; branches and SHAs are escape hatches.

## Consuming a package — quick reference

### New project from scratch

```sh
mkdir myapp && cd myapp
kai init myapp                                      # writes kai.toml
kai add github.com/<owner>/uira@v0.1.0              # adds dep + writes lock
echo 'import uira.core
fn main() = println("hi")' > main.kai
kai run main.kai                                    # auto-resolves
```

`kai run` and `kai build` walk up from the entry file looking for
`kai.toml`. When found, they read `kai.lock` (resolving deps
first if it is missing or stale) and inject every cached
dependency's `lib/` directory into the compile path.

### Local-path dependency for cross-development

Editing `uira` and `myapp` simultaneously? Skip the cache by
using a path override:

```toml
# myapp/kai.toml
[dependencies]
uira = { path = "../uira" }
```

`kai run main.kai` compiles against the live source tree of
`../uira/lib/`. Edits in `uira` show up immediately in `myapp`
without reinstall, retag, or recommit.

When ready for release, swap the path entry for a git source
entry. Code does not change; only the manifest does.

### Updating

```sh
kai update              # refetches all deps to latest matching ref
kai update uira         # refetches just uira
kai add github.com/<owner>/uira@v0.2.0    # explicit version bump
```

`kai update` rewrites `kai.lock`. Commit the new lock to share
the resolution with your team.

### Transitive resolution

If `uira` depends on `kupenga`, your project pulls both
automatically. Minimum-version selection picks the highest
required ref across the graph. Pin
specific versions in your own manifest to override.

## See also

- `docs/effects-stdlib.md` §`File` and §`Process` — the effects
  the package manager rides on.
- `stdlib/encoding/toml.kai` (header) — supported TOML subset.
- `tools/kai-pkg/main.kai` (header) — CLI subcommand catalog.
- `examples/packages/local_path/` — minimal worked example of a
  package + consumer pair, useful as a template.
- `examples/packages/transitive/` — multi-level dependency
  resolution example.
