#!/bin/sh
# scripts/build-release.sh — package a kaikai release tarball.
#
# Boots kaic2 from the newest bootstrap seed, assembles the installed-layout
# directory tree, and produces a gzipped tarball plus a SHA-256 checksum
# file, and the seed the next release boots from. Designed to be invoked from
# CI on a tag push or locally for smoke-testing; the seed tags must be fetched.
#
# Usage:
#   scripts/build-release.sh [<output-dir>]
#
# Default output: dist/  (created if missing).
#
# Outputs:
#   dist/kaikai-v<VERSION>-<os>-<arch>.tar.gz
#   dist/kaikai-v<VERSION>-<os>-<arch>.tar.gz.sha256
#   dist/bootstrap-seed-v<VERSION>/bootstrap/{stage2.c,runtime.h,runtime/,llvm/,runtime_llvm.c}
#
# Layout inside the tarball:
#   kaikai-v<VERSION>-<os>-<arch>/
#     bin/kai
#     libexec/kaikai/{kaic2,kai-pkg,kai-lsp,plugins/kai-upgrade}
#     share/kaikai/
#       VERSION
#       EDITION
#       stdlib/...
#       include/runtime.h, include/runtime/, include/runtime_llvm.c
#       include/runtime_*.bc       # native runtime bitcode
#       wasi/switch.wat            # stack-switching dispatcher for wasm32-wasi
#       info/...                   # `kai info` reference pages
#       web/kai_host.mjs           # the browser host `kai build --target=wasm32-browser` copies
#       REQUIRES                   # Linux: the glibc and libstdc++ it needs
#       prepared/                  # the runtime object and the core, already made
#     README.md
#     LICENSE-APACHE, LICENSE-MIT
#     LICENSE-jemalloc           # Linux, where kaic2 links jemalloc

set -eu

# Resolve repo root (script lives at <root>/scripts/).
SCRIPT="$0"
case "$SCRIPT" in
  /*) ;;
  *)  SCRIPT="$(pwd)/$SCRIPT" ;;
esac
SCRIPT_DIR="$(cd "$(dirname "$SCRIPT")" && pwd)"
ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"

cd "$ROOT"

VERSION="$(cat VERSION)"
OS="$(uname -s | tr '[:upper:]' '[:lower:]')"   # darwin / linux
ARCH="$(uname -m)"                                # arm64 / x86_64

case "$OS-$ARCH" in
  darwin-arm64|darwin-x86_64|linux-x86_64|linux-aarch64) ;;
  *)
    echo "build-release.sh: unsupported platform $OS-$ARCH" >&2
    exit 2
    ;;
esac

DIST="${1:-$ROOT/dist}"
mkdir -p "$DIST"

NAME="kaikai-v$VERSION-$OS-$ARCH"
STAGE="$DIST/$NAME"

echo "==> building kaikai $VERSION for $OS-$ARCH"

# Wipe any prior staging tree (clean slate per run).
rm -rf "$STAGE"
mkdir -p "$STAGE/bin" \
         "$STAGE/libexec/kaikai/plugins" \
         "$STAGE/share/kaikai/stdlib" \
         "$STAGE/share/kaikai/include" \
         "$STAGE/share/kaikai/info" \
         "$STAGE/share/kaikai/web" \
         "$STAGE/share/kaikai/wasi"

# Static libLLVM for the in-process native backend, the default of
# `kai build`: the shipped kaic2 runs with no system LLVM and the brew
# formula needs no `depends_on llvm`. `make llvm-prebuilt` fetches the
# archives published for this host and configuration (gitignored under
# stage0/third_party/llvm), else compiles them from source.
#
# LLVM_CONFIG must point at the vendored STATIC llvm-config, so the stage2
# link resolves --link-static --libs against those archives and not a
# system/Homebrew dynamic libLLVM.
echo "==> vendored static libLLVM (prebuilt asset, else source build)"
make llvm-prebuilt >&2
LLVM_CONFIG="$ROOT/stage0/third_party/llvm/build/bin/llvm-config"
if [ ! -x "$LLVM_CONFIG" ]; then
  echo "build-release.sh: vendored llvm-config missing at $LLVM_CONFIG after make llvm-prebuilt" >&2
  exit 2
fi
export LLVM_CONFIG
echo "    using $LLVM_CONFIG ($("$LLVM_CONFIG" --version)), targets: $("$LLVM_CONFIG" --targets-built)"
case " $("$LLVM_CONFIG" --targets-built) " in
  *" WebAssembly "*) ;;
  *) echo "build-release.sh: the vendored libLLVM lacks the WebAssembly target" >&2; exit 1 ;;
esac

# A release anchors the chain of trust in cc: kaic2 boots from the newest
# bootstrap seed up to VERSION, C that a C compiler alone builds. The frozen
# kaic0 → kaic1 chain no longer compiles stage 2; it is still built and
# self-hosted below. kaic2 is built KAI_LLVM=1 — FORCE native-capable so a
# missing/broken vendored libLLVM breaks the release loudly instead of
# silently shipping a C-only binary that cannot honour the native default.
KAIC_BOOT=seed
# One translation unit, the form kaic2 emits: the fixed point compares the two.
KAIC_BOOT_MODULAR=
export KAIC_BOOT KAIC_BOOT_MODULAR
# A hop runs at most once, to emit C, and is thrown away. On Linux the clang
# that writes the runtime bitcode compiles it: GCC takes minutes on a hop's
# single unit.
if [ "$OS" = linux ]; then
  HOP_CC="$(tools/gen-runtime-bc.sh --clang)" || {
    echo "build-release.sh: no clang of the vendored libLLVM's major to compile the boot hops" >&2
    exit 2
  }
  HOP_OPT=-O0
  export HOP_CC HOP_OPT
  echo "==> boot hops compiled by $HOP_CC $HOP_OPT"
fi
echo "==> building the frozen chain kaic0 → kaic1"
make -C stage0 kaic0 >&2
make -C stage1 kaic1 >&2
echo "==> booting kaic2 from the bootstrap seed (KAI_LLVM=1, static libLLVM)"
# The fixed point below holds only for a kaic2 linked from this stage2.c.
rm -f stage2/build/stage2.c stage2/kaic2
make -C stage2 KAI_LLVM=1 LLVM_CONFIG="$LLVM_CONFIG" kaic2 >&2

# Stage 1 self-hosts here. Stage 2 emits its own source, without a warning.
# When that C is the C kaic2 was built from, compiling it yields the same
# compiler again: a fixed point, with no need to run the second one.
echo "==> verifying the stage 1 selfhost and the stage 2 fixed point"
make -C stage1 selfhost >&2
make -C stage2 selfhost-emit >&2
if ! cmp stage2/build/stage2.c stage2/build/kaic2b.c >&2; then
  echo "build-release.sh: kaic2 does not emit the C it was built from (stage2.c != kaic2b.c)" >&2
  exit 2
fi

# The next release's seed: the C this kaic2 emits for its own source and the
# runtime it includes (runtime.h, runtime/ and runtime_llvm.c). It must link
# from those files alone, as a rescue would: that proves none is missing.
SEED="$DIST/bootstrap-seed-v$VERSION"
echo "==> linking bootstrap-seed-v$VERSION against its own headers"
rm -rf "$SEED"
mkdir -p "$SEED/bootstrap"
cp stage2/build/kaic2b.c "$SEED/bootstrap/stage2.c"
cp stage2/runtime.h      "$SEED/bootstrap/runtime.h"
cp -R stage2/runtime     "$SEED/bootstrap/runtime"
mkdir "$SEED/bootstrap/llvm"
cp stage2/llvm/*.h       "$SEED/bootstrap/llvm/"
cp stage0/runtime_llvm.c "$SEED/bootstrap/runtime_llvm.c"
if ! make -s -C stage2 boot-hop HOP_C="$SEED/bootstrap/stage2.c" HOP_BIN="$SEED/kaic2" HOP_INC="$SEED/bootstrap" >&2; then
  echo "build-release.sh: the seed does not link against its bundled headers alone" >&2
  exit 2
fi
rm -f "$SEED/kaic2"

# The kai binary, built into bin/kai by its own Makefile, which drives kaic2
# directly. Every step below that runs ./bin/kai needs it.
echo "==> building kai"
make -C tools/kai kai >&2

# On Linux cc is GCC, whose kaic2 compiles markedly slower: the one that ships
# is built by clang from a profile. The boot and its fixed point stay on cc.
if [ "$OS" = linux ]; then
  # jemalloc, statically linked, is the compiler's allocator. An empty
  # KAI_JEMALLOC keeps glibc's.
  if [ -z "${KAI_JEMALLOC+set}" ]; then
    KAI_JEMALLOC="$("$HOP_CC" -print-file-name=libjemalloc_pic.a)"
    if [ ! -f "$KAI_JEMALLOC" ]; then
      echo "build-release.sh: no libjemalloc_pic.a (apt-get install libjemalloc-dev); kaic2 keeps glibc's allocator" >&2
      KAI_JEMALLOC=
    fi
  fi
  export KAI_JEMALLOC
  echo "==> relinking kaic2 with clang and a profile"
  tools/kaic2-pgo.sh "$LLVM_CONFIG" >&2
fi

# Build kai-pkg (the package-manifest helper). A checkout builds it on first
# use, but an installed prefix expects it pre-shipped at
# libexec/kaikai/kai-pkg — without it, any project with a kai.toml fails
# with "installation is corrupt". Built with the C backend.
echo "==> building kai-pkg"
KAI_BACKEND=c ./bin/kai build --optimized tools/kai-pkg/main.kai -o tools/kai-pkg/kai-pkg >&2

# Build kai-lsp (the Language Server): installed mode looks for
# libexec/kaikai/kai-lsp, dev mode auto-builds. Built with the C backend.
echo "==> building kai-lsp"
KAI_BACKEND=c ./bin/kai build --optimized tools/kai-lsp/main.kai -o tools/kai-lsp/kai-lsp >&2

# Copy artifacts.
echo "==> assembling installed layout at $STAGE"
cp bin/kai             "$STAGE/bin/kai"
chmod +x               "$STAGE/bin/kai"
cp stage2/kaic2        "$STAGE/libexec/kaikai/kaic2"
chmod +x               "$STAGE/libexec/kaikai/kaic2"
# kaic2 under this name is the linker of a Linux debug build.
if [ "$OS" = linux ]; then
  mkdir -p "$STAGE/libexec/kaikai/ld"
  ln -s ../kaic2 "$STAGE/libexec/kaikai/ld/ld.lld"
  "$STAGE/libexec/kaikai/ld/ld.lld" --version >&2
fi
cp tools/kai-pkg/kai-pkg "$STAGE/libexec/kaikai/kai-pkg"
chmod +x               "$STAGE/libexec/kaikai/kai-pkg"
cp tools/kai-lsp/kai-lsp "$STAGE/libexec/kaikai/kai-lsp"
chmod +x               "$STAGE/libexec/kaikai/kai-lsp"
cp tools/kai/plugins/kai-upgrade "$STAGE/libexec/kaikai/plugins/kai-upgrade"
chmod +x               "$STAGE/libexec/kaikai/plugins/kai-upgrade"

# Stdlib: copy the whole tree preserving structure.
(cd stdlib && tar -cf - .) | (cd "$STAGE/share/kaikai/stdlib" && tar -xf -)

# Runtime header + LLVM-path runtime shim. The one runtime.h shipped is
# stage2/runtime.h: the C the compiler emits and the shim (runtime_llvm.c)
# both bind to it, through kai's include dir share/kaikai/include.
cp stage2/runtime.h        "$STAGE/share/kaikai/include/runtime.h"
cp -R stage2/runtime       "$STAGE/share/kaikai/include/runtime"
cp stage0/runtime_llvm.c   "$STAGE/share/kaikai/include/runtime_llvm.c"

# The native-runtime bitcode, which `kai build --backend=native` links before
# O2 to inline the runtime ops. It encodes this build host's data layout, so it
# is correct only for a tarball of the same platform. Asserted present: a
# missing one would silently ship the slow native default.
if ! "$ROOT/tools/assert-runtime-bc.sh" >&2; then
  need="$("$LLVM_CONFIG" --version | cut -d. -f1)"
  echo "build-release.sh: native P2 bitcode not generated — clang $need missing on the release host." >&2
  echo "  Install clang $need (brew install llvm@$need / apt-get install clang-$need) before releasing," >&2
  echo "  or the shipped native backend would run the slow legacy path." >&2
  exit 2
fi
cp stage0/runtime_llvm.bc  "$STAGE/share/kaikai/include/runtime_llvm.bc"
# The separate-compilation twin: the native backend merges THIS bitcode
# into each unit. Without it every kaix_* op in user code stays an out-of-line
# call — an order-of-magnitude slowdown on hot loops.
cp stage0/runtime_inline.bc "$STAGE/share/kaikai/include/runtime_inline.bc"
# The WebAssembly twins and the macros each was built with, which kai checks
# against CFLAGS; generated when the release host has a wasi-sdk sysroot.
for f in stage0/runtime_llvm.wasm32-*.bc stage0/runtime_llvm.wasm32-*.bc.macros stage0/runtime_inline.wasm32-*.bc; do
  [ -f "$f" ] && cp "$f" "$STAGE/share/kaikai/include/$(basename "$f")"
done
[ -f stage0/runtime_llvm.bc.macros ] && cp stage0/runtime_llvm.bc.macros "$STAGE/share/kaikai/include/runtime_llvm.bc.macros"

# Metadata.
cp VERSION             "$STAGE/share/kaikai/VERSION"
cp EDITION             "$STAGE/share/kaikai/EDITION"

# `kai info` reference pages. Source lives at docs/info/*.md; the
# installed layout puts them under share/kaikai/info/ where `kai info`
# looks for them. Distributing through the
# tarball means brew tap users get them automatically — the formula
# only bumps version+url+sha and never touches contents.
if [ -d docs/info ]; then
  (cd docs/info && tar -cf - .) | (cd "$STAGE/share/kaikai/info" && tar -xf -)
fi

# The browser host the wasm32-browser target ships beside every module.
cp stage2/web/kai_host.mjs "$STAGE/share/kaikai/web/kai_host.mjs"
[ -s "$STAGE/share/kaikai/web/kai_host.mjs" ] || { echo "build-release: web host missing from the stage" >&2; exit 1; }

# The stack-switching dispatcher `kai build --target=wasm32-wasi` links into a program with fibers.
cp stage2/wasi/switch.wat "$STAGE/share/kaikai/wasi/switch.wat"
[ -s "$STAGE/share/kaikai/wasi/switch.wat" ] || { echo "build-release: wasi dispatcher missing from the stage" >&2; exit 1; }

# User-visible docs.
cp README.md           "$STAGE/README.md"
cp LICENSE-APACHE      "$STAGE/LICENSE-APACHE"
cp LICENSE-MIT         "$STAGE/LICENSE-MIT"
# The notice a binary carrying jemalloc must travel with.
if [ -n "${KAI_JEMALLOC:-}" ]; then
  cp LICENSE-jemalloc  "$STAGE/LICENSE-jemalloc"
fi

# The runtime object and the core entries every user's first build would make.
echo "==> preparing the runtime object and the core"
"$STAGE/bin/kai" __prepare
du -sk "$STAGE/share/kaikai/prepared"

# The newest glibc and libstdc++ symbol versions the staged binaries bind,
# read from the binaries: the oldest system this tarball starts on.
if [ "$OS" = linux ]; then
  echo "==> reading the glibc and libstdc++ versions the staged binaries require"
  bound="$DIST/.bound"
  # A program linked whole binds what the prepared runtime object needs.
  printf 'fn main() : Unit = ()\n' > "$DIST/.linked.kai"
  "$STAGE/bin/kai" build --debug "$DIST/.linked.kai" -o "$DIST/.linked"
  : > "$bound"
  for b in "$STAGE/bin/kai" "$STAGE/libexec/kaikai/kaic2" \
           "$STAGE/libexec/kaikai/kai-pkg" "$STAGE/libexec/kaikai/kai-lsp" \
           "$DIST/.linked"; do
    objdump -T "$b" >> "$bound" \
      || { echo "build-release.sh: objdump -T failed on $b" >&2; exit 2; }
  done
  newest_bound() {
    grep -o "$1_[0-9][0-9.]*" "$bound" | sed "s/^$1_//" \
      | sort -u -t. -k1,1n -k2,2n -k3,3n | tail -n 1
  }
  req_glibc="$(newest_bound GLIBC)"
  req_glibcxx="$(newest_bound GLIBCXX)"
  rm -f "$bound" "$DIST/.linked" "$DIST/.linked.kai"
  if [ -z "$req_glibc" ] || [ -z "$req_glibcxx" ]; then
    echo "build-release.sh: no GLIBC_/GLIBCXX_ version read from the staged binaries" >&2
    exit 2
  fi
  printf 'glibc %s\nglibcxx %s\n' "$req_glibc" "$req_glibcxx" > "$STAGE/share/kaikai/REQUIRES"
  echo "    requires glibc >= $req_glibc, libstdc++ >= GLIBCXX_$req_glibcxx"
fi

# Assert the staged kaic2 carries the native backend (static libLLVM linked
# in): a C-only kaic2 would pass the C smoke below and ship a binary that
# degrades on every user's first `kai build`. A C-only kaic2 rejects
# `--emit=native` with a known sentinel; grep for it and fail if present.
echo "==> verifying staged kaic2 carries the native backend (static libLLVM)"
CAP_OUT="$(printf 'fn main():Unit=()\n' > "$DIST/.cap.kai"; \
  "$STAGE/libexec/kaikai/kaic2" --emit=native "$DIST/.cap.kai" 2>&1 || true)"
rm -f "$DIST/.cap.kai" "$DIST/.cap.o" 2>/dev/null || true
if printf '%s' "$CAP_OUT" | grep -q "not built into this compiler"; then
  echo "build-release.sh: staged kaic2 is C-only — static libLLVM did NOT link in." >&2
  echo "  The release must ship a native-capable kaic2 (native is the default backend)." >&2
  echo "  Check 'make llvm-prebuilt' produced the vendored archives and KAI_LLVM=1 was honoured." >&2
  exit 2
fi
echo "    staged kaic2: native backend present"

# Smoke test: assert the staged tree resolves itself correctly without
# falling back to the dev checkout.
echo "==> smoke test: hello.kai through the staged kai"
SMOKE_DIR="$(mktemp -d)"
trap 'rm -rf "$SMOKE_DIR"' EXIT
cat > "$SMOKE_DIR/hello.kai" <<'HEREDOC'
fn main() : Unit / Console = print("hola installed mode")
HEREDOC
# PATH is restricted so the staged kai must resolve itself. Both backends are
# smoked: `native` (the default) and `c` (the portable oracle); a broken one
# fails the release. `|| true` lets the output be logged before the verdict.
run_smoke() {
  backend="$1"
  out="$SMOKE_DIR/out.$backend"
  echo "==> smoke test: $backend backend"
  PATH="$STAGE/bin:/usr/bin:/bin" KAI_BACKEND="$backend" \
    "$STAGE/bin/kai" run "$SMOKE_DIR/hello.kai" > "$out" 2>&1 || true
  echo "--- staged kai output ($backend) ---" >&2
  cat "$out" >&2 || true
  echo "--- end staged kai output ($backend) ---" >&2
  if grep -q 'hola installed mode' "$out"; then
    echo "    $backend backend OK"
    return 0
  else
    echo "build-release.sh: smoke test failed ($backend backend)" >&2
    return 1
  fi
}
smoke_failed=0
run_smoke native || smoke_failed=1
run_smoke c      || smoke_failed=1

# Smoke test #2 — kai.toml project. A release that ships without kai-pkg
# breaks every multi-file project, and single-file `kai run` never touches it.
echo "==> smoke test: kai.toml project (manifest resolution)"
PROJ_DIR="$SMOKE_DIR/proj"
mkdir -p "$PROJ_DIR"
printf 'name = "smoke"\nversion = "0.1.0"\n' > "$PROJ_DIR/kai.toml"
cat > "$PROJ_DIR/main.kai" <<'HEREDOC'
fn main() : Unit / Console = print("hola manifest mode")
HEREDOC
PATH="$STAGE/bin:/usr/bin:/bin" KAI_BACKEND=c \
  "$STAGE/bin/kai" run "$PROJ_DIR/main.kai" > "$SMOKE_DIR/out.proj" 2>&1 || true
echo "--- staged kai output (manifest) ---" >&2
cat "$SMOKE_DIR/out.proj" >&2 || true
echo "--- end staged kai output (manifest) ---" >&2
if grep -q 'hola manifest mode' "$SMOKE_DIR/out.proj"; then
  echo "    manifest project OK"
else
  echo "build-release.sh: smoke test failed (kai.toml project) — issue #512?" >&2
  smoke_failed=1
fi

# Smoke test #3 — the kai binary resolves the staged prefix, not the
# checkout it was built in.
echo "==> smoke test: kai env"
env_home="$(PATH="$STAGE/bin:/usr/bin:/bin" "$STAGE/bin/kai" env KAIKAI_HOME 2>&1 || true)"
if [ "$env_home" = "$STAGE" ]; then
  echo "    kai env OK"
else
  echo "build-release.sh: smoke test failed (kai env printed '$env_home', expected '$STAGE')" >&2
  smoke_failed=1
fi

if [ "$smoke_failed" -ne 0 ]; then
  exit 2
fi

echo "==> checking the prepared files: same programs, damaged and swapped sets, first-build time"
tests/prepared_files.sh "$STAGE"

# Pack the tarball.
echo "==> packing $NAME.tar.gz"
(cd "$DIST" && tar -czf "$NAME.tar.gz" "$NAME")
# `shasum` is the macOS spelling, `sha256sum` the coreutils one. Both emit
# "<hash>  <filename>", which install.sh and `kai upgrade` parse with awk.
if command -v shasum >/dev/null 2>&1; then
  (cd "$DIST" && shasum -a 256 "$NAME.tar.gz" > "$NAME.tar.gz.sha256")
elif command -v sha256sum >/dev/null 2>&1; then
  (cd "$DIST" && sha256sum "$NAME.tar.gz" > "$NAME.tar.gz.sha256")
else
  echo "build-release.sh: no sha256 tool (shasum or sha256sum) found" >&2
  exit 2
fi

# Drop the staging tree — the tarball is the artifact.
rm -rf "$STAGE"

echo
echo "==> release artifact:"
ls -lh "$DIST/$NAME.tar.gz"
echo "==> sha256:"
cat "$DIST/$NAME.tar.gz.sha256"
echo "==> bootstrap seed:"
ls -l "$SEED/bootstrap"
