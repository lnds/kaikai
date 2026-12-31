#!/bin/sh
# tools/kaic2-pgo.sh <llvm-config> — relink stage2/kaic2 with the clang of that
# libLLVM, optimised from a profile of it building the tools in this tree.
# Needs stage2/build/stage2.c, bin/kai, taskset and clang's profile runtime.
set -eu

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
LLVM_CONFIG="$1"
export LLVM_CONFIG
CC="$("$ROOT/tools/gen-runtime-bc.sh" --clang)"
PROFDATA="$("$ROOT/tools/gen-runtime-bc.sh" --tool llvm-profdata)"
FLAGS="-std=c99 -w -O2"

work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT

relink() {
  rm -f "$ROOT/stage2/kaic2"
  make -C "$ROOT/stage2" KAI_LLVM=1 LLVM_CONFIG="$LLVM_CONFIG" CC="$CC" CFLAGS="$FLAGS $1" kaic2
}

relink "-fprofile-generate=$work/raw"
rm -rf "$work/raw"

# One CPU: threads sharing the profile counters spend their time on those lines.
for tool in kai-lsp kai-pkg; do
  for profile in --debug --optimized; do
    XDG_CACHE_HOME="$work/cache-$tool$profile" \
      taskset -c 0 "$ROOT/bin/kai" build "$profile" "$ROOT/tools/$tool/main.kai" -o "$work/out"
  done
done

"$PROFDATA" merge -o "$work/kaic2.profdata" "$work"/raw/*.profraw
relink "-fprofile-use=$work/kaic2.profdata"
