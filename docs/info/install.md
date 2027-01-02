# install

Install and self-update the kaikai compiler.

## Description

Two ways to get a prebuilt `kai`: the installer, on macOS arm64 and on
Linux x86_64 and aarch64, and Homebrew, on macOS. The binary is
self-contained — no system LLVM needed. The two methods coexist; pick
whichever fits your setup.

## curl | sh

A rustup-style installer that needs no Homebrew:

```sh
curl -fsSL https://raw.githubusercontent.com/kaikailang-org/kaikai/main/install.sh | sh
```

It downloads the latest release tarball, verifies its SHA-256 (and
aborts on any mismatch), extracts it to `~/.kaikai/`, and appends
`~/.kaikai/bin` to the `PATH` your shell sets at startup (zsh, bash and
fish). Re-running it is safe: it replaces the toolchain's own files and
keeps the packages `kai install` put in the prefix. Then:

```sh
export PATH="$HOME/.kaikai/bin:$PATH"   # this shell now; profile persists it
kai --version
```

Set `KAIKAI_HOME` to install somewhere other than `~/.kaikai`. Like
`kai upgrade`, the installer resolves the version from git tags and
honours `GITHUB_TOKEN`/`GH_TOKEN` if the unauthenticated API rate limit
gets in the way.

## Homebrew

```sh
brew install kaikailang-org/kaikai/kaikai
```

## Self-update

```sh
kai upgrade
```

`kai upgrade` resolves the newest version from the repository's git
tags and, if it is newer than the running version, downloads + verifies
+ replaces the binaries in place under `~/.kaikai/`. If already current,
it says so and exits.

Version discovery reads the GitHub *tags* API, not `releases/latest`.
Tags are created by every release bump, so a published GitHub Release is
not a prerequisite for `kai upgrade` (or `install.sh`) to see a new
version — only for the tarball assets it then downloads. The
unauthenticated GitHub API allows 60 requests/hour per IP; if you hit
that limit, `kai upgrade` says so and suggests retrying or exporting
`GITHUB_TOKEN` (or `GH_TOKEN`), which raises the limit to 5000/hour.

On a Homebrew install, `kai upgrade` does not touch the Cellar — it
prints a pointer to `brew upgrade kaikai` and exits. This is distinct
from `kai update`, which refreshes package dependencies in `kai.toml`.

## `kai env` and plugins

`kai env` prints the installation `kai` resolves — the one place the
install prefix, the stdlib, and the compiler identity are worked out:

```sh
$ kai env
KAIKAI_HOME=/Users/x/.kaikai
KAI_STDLIB=/Users/x/.kaikai/share/kaikai/stdlib
KAI_TOOLCHAIN_ID=1790102223-92641704
KAI_KAIC2=/Users/x/.kaikai/libexec/kaikai/kaic2
$ kai env KAI_STDLIB             # just the value, one per name
/Users/x/.kaikai/share/kaikai/stdlib
```

A command `kai` does not know runs as a plugin, the git/cargo model:
`kai foo a b` executes `kai-foo` with `a b`, the variables above
already exported, and exits with its status. `KAI_KAIC2` is how a
plugin reaches the compiler, which is not on `PATH`. The plugins the toolchain
ships (`libexec/kaikai/plugins/`, `kai upgrade` among them) come first,
then the first executable `kai-foo` on `PATH`. A plugin run directly
recovers the same values with `kai env`. A plugin never shadows a
built-in command; with no `kai-foo` found, `kai foo` reports the unknown
command.

## Build profiles

`kai build` and `kai run` have three profiles. The default is `--debug`: the
fast-to-compile one, which the edit loop needs. `--release` is the fast-to-run
one. Measure and ship with `--release`.

How much longer a program built with no flag runs than its `--release` build
depends on what it does. Over the paired programs of `benchmarks/run-speed`
and others like them, by instructions retired, half take under twice as long:

| the program spends its time in | default / `--release` |
|---|--:|
| output, string building, appending to lists, spawning fibers | about 1 |
| lookups in maps and sets, indexing, integer and float arithmetic, recursion | 1.5 to 3.5 |
| higher-order calls, `Option`, `Result`, pipes, generics | 4 to 12 |
| returning tuples | about 23 |
| loops `--release` removes altogether (constants, records that never leave the loop) | 40 to 60 |

On a terminal, a build that names no profile says so in one line on stderr.

```sh
kai build app.kai              # debug (same as --debug)
kai build --optimized app.kai  # -O2, symbols kept, no DWARF
kai build --release app.kai    # -O2, stripped + smaller: ship this
```

- **`--debug`** (no flag) — `-O0`, full DWARF keyed to the `.kai` source.
  `lldb`/`gdb` break on kaikai lines, and a panic prints a
  `<file>.kai:<line>` stack trace. An installed standard library's files are
  named `/kaikai/stdlib/…`; `lldb` finds them after `settings set
  target.source-map /kaikai/stdlib <prefix>/share/kaikai/stdlib`. On Linux the DWARF stays in the
  executable. On macOS it stays in the objects kai keeps in its cache, which
  the executable names, so traces and `lldb` need that cache: `kai clean --cache`
  or copying the binary to another machine loses the line numbers. Run
  `dsymutil <binary>` to get a self-contained `.dSYM`. The
  program runs slower: nothing is inlined and the runtime is called, not
  merged. On Linux the program
  is linked by the `lld` that a release carries in its compiler, and otherwise by
  `mold`, `lld` or `gold`, the first one installed; each takes a fraction of the
  time GNU `ld` does after an edit. A build with its own `CC`, `CFLAGS` or native
  libraries links as before.
- **`--optimized`** — `-O2`, symbols kept, no DWARF. For measuring or using a
  program while you still work on it.
- **`--release`** — `-O2`, and the binary is stripped, so it is smaller. The C
  backend also gets LTO where the toolchain has a cache for it.

`KAI_PROFILE=debug|optimized|release` names the profile of a build that
passes no flag, for a script or a CI job. A `KAI_NATIVE_OPT` or `KAI_C_OPT`
level above 0 also asks for an optimised build. A `--target=wasm32-*` build
that names no profile is an optimised one.

`kai test` and `kai check` choose their own levels, `kai bench` measures
optimised code, and `kai install` builds what it installs with `--optimized`.

## Platforms

Released tarballs cover `darwin-arm64`, `linux-x86_64` and
`linux-aarch64`. The platform token comes from `uname`, and names the
release asset `kaikai-v<version>-<platform>.tar.gz`.

On a platform with no published tarball — macOS Intel, for one — the
installer and `kai upgrade` exit with a clear message instead of
downloading a URL that does not exist; build from source (see the
README) meanwhile. The Homebrew formula is macOS-only.

A Linux tarball needs the glibc and libstdc++ of the distribution it was
built on, or newer, and records the versions in
`share/kaikai/REQUIRES`. On an
older system the installer and `kai upgrade` stop before replacing
anything and name what the release needs and what the system has.
