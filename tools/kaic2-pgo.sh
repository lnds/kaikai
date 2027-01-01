#!/bin/sh
# tools/kaic2-pgo.sh <llvm-config> — relink stage2/kaic2 with the clang of that
# libLLVM, optimised from two profiles of it building the tools in this tree.
# The second is context-sensitive: counted after the first has inlined.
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

# One CPU, since threads sharing the profile counters spend their time on those
# lines, but several scheduler threads: code the training never runs is optimised
# for size. Each program is built, then built again after an edit, so the paths
# that read what a build stored are in the profile too.
train() {
  for tool in kai-lsp kai-pkg; do
    rm -rf "$work/src-$tool" "$work/cache-$tool--debug" "$work/cache-$tool--optimized"
    cp -R "$ROOT/tools/$tool" "$work/src-$tool"
    for profile in --debug --optimized; do
      for round in scratch edit; do
        [ "$round" = scratch ] || printf '\nfn trained_%s() : Int = 0\n' "${profile#--}" >> "$work/src-$tool/main.kai"
        KAI_THREADS=4 XDG_CACHE_HOME="$work/cache-$tool$profile" \
          taskset -c 0 "$ROOT/bin/kai" build "$profile" "$work/src-$tool/main.kai" -o "$work/out"
      done
    done
  done
}

relink "-fprofile-generate=$work/raw"
rm -rf "$work/raw"
train
"$PROFDATA" merge -o "$work/kaic2.profdata" "$work"/raw/*.profraw

# A second, context-sensitive profile, counted after the first has inlined.
relink "-fprofile-use=$work/kaic2.profdata -fcs-profile-generate=$work/cs"
rm -rf "$work/cs"
train
"$PROFDATA" merge -o "$work/kaic2-cs.profdata" "$work/kaic2.profdata" "$work"/cs/*.profraw
relink "-fprofile-use=$work/kaic2-cs.profdata"
