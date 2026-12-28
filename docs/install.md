# Installing kaikai

`kai` is the driver binary: it runs the compiler (`kaic2`), resolves the
stdlib and the backend, and drives the `cc` / link step. From a git
checkout:

```sh
git clone https://github.com/lnds/kaikai
cd kaikai
make             # builds kaic1, kaic2 (from the previous release) and bin/kai
./bin/kai run examples/minimal/hello.kai
```

`bin/kai` is the `kai` binary, built from `tools/kai/` by `make` (and by
`make kaic2`); after editing `tools/kai/`, `make bin/kai` rebuilds it.
`kaic2` is built by the previous release's compiler, downloaded once per
release; with only `cc` and no network, `make kaic2 KAIC_BOOT=seed` boots
from the frozen C seed instead (see `docs/build-system.md`).

## Backends

kaikai targets native binaries via one of two backends:

| Backend  | Toolchain        | When it runs       |
|----------|------------------|--------------------|
| `native` | in-process libLLVM | **Default.** Builds the LLVM module via the C API and emits a native object directly (no `.ll` text, no `clang`). libLLVM is linked into `kaic2` (statically in a release), so it runs with no system LLVM. Needs a `kaic2` built with libLLVM (`make -C stage2 KAI_LLVM=1`; release tarballs ship one). |
| `c`      | `cc`             | Portable C with the in-tree runtime header. The bootstrap path and the parity oracle, supported across the whole corpus. Select with `--backend=c`. |

`kai` resolves the backend at every invocation:

1. The `--backend=<c|native>` CLI flag wins, if passed.
2. Otherwise, the `KAI_BACKEND` environment variable wins (must be
   `c` or `native`; anything else is an error).
3. Otherwise the default is `native`.

A `kaic2` built without libLLVM (the cc-only bootstrap) cannot run
`native`. When `native` is the *implicit* default, such a `kaic2`
degrades to `c` with a note, so a checkout without LLVM keeps building.
An *explicit* `--backend=native` / `KAI_BACKEND=native` on that `kaic2`
errors instead — it never silently falls back on an explicit request.

### Forcing the C path

```sh
kai build src/app.kai --backend=c -o app
# or, for an entire shell session:
export KAI_BACKEND=c
```

### Environment knobs

| Variable        | Effect |
|-----------------|--------|
| `KAI_BACKEND`   | Default backend (`c` or `native`); overridden by `--backend`. |
| `CC`            | C compiler invoked by the C backend / the native object link (default: `cc`). |
| `CFLAGS`        | Extra flags appended to `CC`. |
| `KAI_NATIVE_OPT`| Optimisation level for the native backend's in-process LLVM pipeline (`0|1|2|3|s|z`; default `2`). |
| `KAI_LTO` | The modular C link uses ThinLTO on clang with a linker that keeps an LTO cache (ld64, lld) for `--release` only. `1` asks for it in any mode, `0` turns it off. |
| `KAI_C_OPT` | Optimisation level of the C compile when `CFLAGS` is unset (`0\|1\|2\|3\|s`; default `2`, `kai test` defaults to `0`). |
| `KAI_JOBS`      | Compile slots shared by every `kai` process on the machine (default: the CPU count, at most one per GiB of RAM). Under `make -j` kai uses the make jobserver's tokens instead. `KAI_MODULAR_JOBS` caps one build below it. |
| `KAI_NATIVE_JOBS`| Threads the native backend optimises and emits module objects on (default: the `-j` of `kai test`, else the CPU count). The objects are identical for any value. |
| `KAI_GUARD_MEMO`| The memo of `kai test`'s per-file checks, kept in the package's user cache: `0` turns it off, `shadow` also runs every hit and fails the run on any difference (default: on in a package). |
| `KAI_BIN_MEMO`  | The memo of the binaries `kai build`, `kai test` and `kai run` build, kept in the package's user cache, else the shared core cache; a hit prints the compiler's diagnostics as the build did. `0` turns it off, and a run with `KAI_CORE_CACHE_STATS=1` or `KAI_MODULAR_STATS=1` always compiles (default: on). |

## The native backend and libLLVM

The native backend does **not** shell out to `clang` and does **not**
need a system LLVM on `PATH`. It builds the LLVM module in-process via
the C API, and libLLVM is linked directly into `kaic2` — statically in a
release tarball / brew install. The brew formula therefore declares no
`depends_on "llvm"`: a `kai` installed from a release runs the native
default out of the box.

A C compiler (`cc`) is still needed to link the emitted native object
against the runtime and to drive the C backend; the Xcode Command Line
Tools (macOS) or your distro's `build-essential` / `gcc` (Linux) provide
it.

On macOS the first run of each newly built binary waits for the system's assessment of new executables; adding your terminal under System Settings → Privacy & Security → Developer Tools skips it.

If you build `kaic2` yourself from a checkout, native capability is
auto-detected from `llvm-config`: present → native-capable, absent →
a cc-only `kaic2` whose implicit default degrades to the C backend.
Force it on with `make -C stage2 KAI_LLVM=1`.

## Released platforms

A release publishes one tarball per platform: `darwin-arm64`,
`linux-x86_64` and `linux-aarch64`. `install.sh` and `kai upgrade` pick
the one `uname` names and refuse any other platform with a message.

A tarball carries the runtime and the core stdlib already compiled for its
platform (`share/kaikai/prepared/`), so the first build after an install, an
upgrade or in a fresh container costs about what a later one does. `kai` checks
those files and compiles its own when they are damaged, or when `$CC`,
`$CFLAGS` or the compiler's environment ask for others.

The Linux tarballs are built on a current distribution, and their
binaries bind that distribution's system libraries. The release build
reads the newest glibc and libstdc++ symbol versions they bind and ships
them in the tarball as `share/kaikai/REQUIRES`:

| Platform | glibc | libstdc++ |
|---|---|---|
| `linux-x86_64` | 2.38 | `GLIBCXX_3.4.30` |
| `linux-aarch64` | 2.38 | `GLIBCXX_3.4.30` |

On a system older than that the binaries do not start. `install.sh` and
`kai upgrade` run them from the unpacked tarball before replacing
anything; when they do not start, both stop, print what the release
needs and what the system has, and leave any existing install as it was.
Build from source there (`make kaic2 KAIC_BOOT=seed` needs only `cc`).

### Windows

Out of scope for the MVP. WSL with the Linux instructions above is the
supported path.

## Upgrading

`kai upgrade` self-updates a `curl | sh` install under `$KAIKAI_HOME`
(default `~/.kaikai`). A Homebrew-managed install is refused with a
pointer to `brew upgrade kaikai`.

The version is resolved from a static manifest published as a release
asset, reached through the `latest` redirect:

```
https://github.com/kaikailang-org/kaikai/releases/latest/download/latest.json
```

One file, no API call. That URL is on `github.com`, not
`api.github.com`, so the unauthenticated API's
60-requests-per-hour-per-IP quota is not on the install path — the same
unmetered path the tarball download already used. GitHub repoints
`latest` at the newest non-draft release automatically, so the manifest
follows each version bump with no separate publishing step.

The manifest names the current release and, per platform, the tarball URL
and its SHA-256:

```json
{
  "schema": 1,
  "version": "0.106.0",
  "tag": "v0.106.0",
  "platforms": {
    "darwin-arm64": {
      "url": "https://github.com/kaikailang-org/kaikai/releases/download/v0.106.0/kaikai-v0.106.0-darwin-arm64.tar.gz",
      "sha256": "68f6534af84834b6b52033a9d399593c2bcc6b12e5130dd839401b5ee2f738d2"
    }
  }
}
```

`platforms` carries only what the release actually built, so a platform
absent from the manifest is one with no artifact — not a broken URL. The
digest is always verified before anything is unpacked, on either path.

If the manifest is unreachable — a mirror without one, or a release
predating it — both `kai upgrade` and `install.sh` fall back to the
GitHub tags API, which is how they resolved the version before.

| Variable            | Effect |
|---------------------|--------|
| `KAIKAI_DIST_BASE`  | Base URL serving `latest.json` (default: the newest release's assets). Point it at a mirror to resolve *and* download from your own host. |
| `GITHUB_TOKEN`      | Lifts the 60/h rate limit on the fallback path. |
| `KAIKAI_HOME`       | Install prefix (default `~/.kaikai`). |

`release.yml` generates the manifest from the very tarballs it is about
to publish and uploads it alongside them in the same `gh release` call.
Manifest and artifacts are therefore always the same release: there is
no window in which they disagree, and no separate publishing step that
could leave `kai upgrade` pinned to the previous version.

## Verifying the install

```sh
kai --version
# kaikai <version> - hanga-roa (stage 2, self-hosted)

kai run examples/minimal/hello.kai
# Hello, kaikai

kai build --backend=c      examples/minimal/hello.kai -o /tmp/hello-c
kai build --backend=native examples/minimal/hello.kai -o /tmp/hello-native
diff <(/tmp/hello-c) <(/tmp/hello-native) && echo "backends match"
```

The backend-parity harness (`tools/test-backend-parity.sh`) cross-builds
every fixture with the native backend and the C oracle and diffs their stdout — run it
locally to confirm the toolchain is wired correctly.
