#!/bin/sh
# scripts/llvm-pgo.sh — the static libLLVM of a Linux release, built by clang
# from a profile of kaic2 compiling with it: an instrumented libLLVM first,
# kaic2 booted against it and run over this tree's tools, then the archives
# again, from the profile. `make llvm-build` runs it.
#
# Without a clang of the pinned major, its profile tools, the bootstrap seed
# tags or with KAI_LLVM_PGO=0, the archives are built plain.
set -eu

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
MAKE="${MAKE:-make}"
major="$(sed -n 's/^LLVM_VERSION ?= *\([0-9]*\)\..*/\1/p' mk/llvm.mk)"

plain() {
  echo "llvm-pgo: $1; building libLLVM without a profile" >&2
  exec "$MAKE" llvm-compile
}

# The command among the candidates that is of the pinned major.
pinned() {
  for c in "$@"; do
    if command -v "$c" >/dev/null 2>&1 && "$c" --version 2>/dev/null | grep -Eq "version $major\."; then
      command -v "$c"
      return 0
    fi
  done
  return 1
}

[ "${KAI_LLVM_PGO:-1}" != 0 ] || plain "KAI_LLVM_PGO=0"
clang="$(pinned "clang-$major" "/usr/lib/llvm-$major/bin/clang" clang)" || plain "no clang $major"
clangxx="$(pinned "clang++-$major" "/usr/lib/llvm-$major/bin/clang++" clang++)" || plain "no clang++ $major"
profdata="$(pinned "llvm-profdata-$major" "/usr/lib/llvm-$major/bin/llvm-profdata" llvm-profdata)" \
  || plain "no llvm-profdata $major"
git tag -l 'bootstrap-seed-v*' 2>/dev/null | grep -q . || plain "no bootstrap seed tag to boot kaic2 from"

work="$(mktemp -d)"
gen=stage0/third_party/llvm/build-gen
# Everything the training compiles links the instrumented archives, so none of
# it may stay for the build that follows.
clean() {
  rm -rf "${work:?}" "$ROOT/stage0/third_party/llvm/build-gen"
  rm -f stage2/build/stage2.c stage2/build/llvm_lld.o stage2/build/llvm_wasm_eh.o \
    stage2/build/runtime-bc-trim stage2/kaic2 bin/kai \
    stage0/runtime_llvm*.bc stage0/runtime_llvm*.stamp stage0/runtime_llvm*.macros \
    stage0/runtime_inline*.bc
}
trap clean EXIT

"$MAKE" llvm-compile LLVM_BUILD_NAME=build-gen LLVM_CC="$clang" LLVM_CXX="$clangxx" \
  LLVM_OPT_FLAGS="-fprofile-generate=$work/raw"

# The C++ objects and tools linked against these archives need the profile runtime.
printf '#!/bin/sh\nexec "%s" -fprofile-generate="%s" "$@"\n' "$clangxx" "$work/raw" > "$work/cxx"
chmod +x "$work/cxx"
(
  export LLVM_CONFIG="$ROOT/$gen/bin/llvm-config" CC="$clang" CXX="$work/cxx"
  export KAIC_BOOT=seed KAIC_BOOT_MODULAR='' HOP_CC="$clang" HOP_OPT=-O0
  "$MAKE" -C stage0 kaic0
  "$MAKE" -C stage1 kaic1
  rm -f stage2/build/stage2.c stage2/build/llvm_lld.o stage2/build/llvm_wasm_eh.o stage2/kaic2
  "$MAKE" -C stage2 KAI_LLVM=1 LLVM_CONFIG="$LLVM_CONFIG" \
    CFLAGS="-std=c99 -w -O2 -fprofile-generate=$work/raw" kaic2
  "$MAKE" -C tools/kai kai
  rm -rf "${work:?}/raw"
  tools/kaic2-train.sh
) >&2
"$profdata" merge -o "$work/llvm.profdata" "$work"/raw/*.profraw

"$MAKE" llvm-compile LLVM_CC="$clang" LLVM_CXX="$clangxx" \
  LLVM_OPT_FLAGS="-fprofile-use=$work/llvm.profdata -Wno-profile-instr-unprofiled -Wno-profile-instr-out-of-date -Wno-backend-plugin"
