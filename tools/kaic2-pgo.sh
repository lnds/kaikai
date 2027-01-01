#!/bin/sh
# tools/kaic2-pgo.sh <llvm-config> — relink stage2/kaic2 with the clang of that
# libLLVM, optimised from a profile of it building the tools in this tree; on
# x86_64, where llvm-bolt is installed, BOLT then lays the binary out from a
# second run. Needs stage2/build/stage2.c, bin/kai, taskset and clang's profile
# runtime.
set -eu

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
LLVM_CONFIG="$1"
export LLVM_CONFIG
CC="$("$ROOT/tools/gen-runtime-bc.sh" --clang)"
PROFDATA="$("$ROOT/tools/gen-runtime-bc.sh" --tool llvm-profdata)"
FLAGS="-std=c99 -w -O2"
BIN="$ROOT/stage2/kaic2"

BOLT=
MERGE_FDATA=
if [ "$(uname -m)" = x86_64 ]; then
  BOLT="$("$ROOT/tools/gen-runtime-bc.sh" --tool llvm-bolt || true)"
  MERGE_FDATA="$("$ROOT/tools/gen-runtime-bc.sh" --tool merge-fdata || true)"
fi
# BOLT moves functions only in a binary that keeps its relocations.
LAYOUT=
if [ -n "$BOLT" ] && [ -n "$MERGE_FDATA" ]; then
  LAYOUT="-Wl,--emit-relocs"
else
  BOLT=
  echo "kaic2-pgo: no llvm-bolt and merge-fdata for this host, the layout stays the linker's" >&2
fi

work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT

relink() {
  rm -f "$BIN"
  make -C "$ROOT/stage2" KAI_LLVM=1 LLVM_CONFIG="$LLVM_CONFIG" CC="$CC" CFLAGS="$FLAGS $1" kaic2
}

relink "-fprofile-generate=$work/raw"
rm -rf "$work/raw"
"$ROOT/tools/kaic2-train.sh"
"$PROFDATA" merge -o "$work/kaic2.profdata" "$work"/raw/*.profraw
relink "-fprofile-use=$work/kaic2.profdata $LAYOUT"

[ -n "$BOLT" ] || exit 0
mv "$BIN" "$work/kaic2.linked"
mkdir "$work/fdata"
"$BOLT" "$work/kaic2.linked" -instrument -instrumentation-file="$work/fdata/kaic2" \
  -instrumentation-file-append-pid -o "$BIN"
"$ROOT/tools/kaic2-train.sh"
"$MERGE_FDATA" "$work"/fdata/* > "$work/kaic2.fdata"
"$BOLT" "$work/kaic2.linked" -data="$work/kaic2.fdata" -o "$work/kaic2.bolt" \
  -reorder-blocks=ext-tsp -reorder-functions=cdsort -split-functions \
  -split-all-cold -split-eh -icf=all -use-gnu-stack -use-old-text
mv "$work/kaic2.bolt" "$BIN"
"$ROOT/tools/native-probe.sh" "$BIN"
