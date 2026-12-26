#!/bin/bash
# tier1-native: the native-backend parity harness (docs/kir-design.md §7.2).
#
# The in-process libLLVM native backend (`kaic2 --emit=native`) builds an LLVM
# module IN MEMORY via the C API and emits a native object — no `.ll` text, no
# `clang` subprocess — which is linked against the effects runtime. For each
# examples/native/*.kai this harness:
#   1. builds the object with the native backend, links it against the runtime,
#      runs it;
#   2. builds the same fixture with the C-direct backend (the oracle), runs it;
#   3. diffs stdout + exit code. Any divergence is a native-backend bug.
#
# The C-only tier1 jobs cannot see native breakage; tier1-native runs this.
#
# REQUIRES libLLVM: the native kaic2 links against libLLVM (discovered
# via llvm-config). With no llvm-config in PATH the harness SKIPs with
# success — the C/default path is unaffected and gated elsewhere.

set -eu

cd "$(dirname "$0")/.."
ROOT="$(pwd)"

LLVM_CONFIG="${LLVM_CONFIG:-llvm-config}"
if ! command -v "$LLVM_CONFIG" >/dev/null 2>&1; then
  echo "test-native-parity: SKIP (llvm-config not in PATH; native backend needs libLLVM)"
  exit 0
fi

CC="${CC:-cc}"
FIXDIR="examples/native"
KAIC2="$ROOT/stage2/kaic2"

# A flagless kaic2 runs the oldest edition; the repo's EDITION is what
# this gate must exercise.
EDITION_FLAG="--edition $(cat "$ROOT/EDITION")"
RUNTIME_LLVM_C="$ROOT/stage0/runtime_llvm.c"
# When the runtime bitcode is present (the stage2 KAI_LLVM build generates it),
# point kaic2 at the .bc so it links it before O2, and link the self-contained
# object without runtime_llvm.c; otherwise cc links runtime_llvm.c. The oracle
# is C-direct either way.
RUNTIME_LLVM_BC="$ROOT/stage0/runtime_llvm.bc"
[ -f "$RUNTIME_LLVM_BC" ] || RUNTIME_LLVM_BC=""

# The compiler under test is the one already built: relinking it here would
# recompile the whole compiler. A kaic2 without the native backend fails now.
if [ ! -x "$KAIC2" ] || ! "$ROOT/tools/native-probe.sh" "$KAIC2"; then
  echo "test-native-parity FAIL — no native-capable kaic2 at $KAIC2; build it with KAI_LLVM=1"
  exit 1
fi
if [ ! -f "$RUNTIME_LLVM_C" ]; then
  echo "test-native-parity FAIL — runtime_llvm.c not found at $RUNTIME_LLVM_C"
  exit 1
fi

WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT

# The runtime bitcode is LEAF-ONLY: a native object references main, the
# singletons, the scheduler, and every non-leaf kaix_* as external — they come
# from the cc-compiled runtime OWNER object (KAI_RUNTIME_OWNER), exactly as
# bin/kai's native link resolves them. Compile it ONCE here (not per fixture).
OWNER_O=""
if [ -n "$RUNTIME_LLVM_BC" ]; then
  OWNER_O="$WORK/native-parity-owner.o"
  "$CC" -std=c99 -Wno-unused-function -O2 \
    -DKAI_SEPARATE_COMPILATION=1 -DKAI_RUNTIME_OWNER=1 \
    -I "$ROOT/stage2" -I "$ROOT/stage0" -c "$RUNTIME_LLVM_C" -o "$OWNER_O" \
    || { echo "test-native-parity FAIL — runtime owner object build failed"; exit 1; }
fi

pass=0
fail=0

for fix in "$FIXDIR"/*.kai; do
  [ -e "$fix" ] || { echo "test-native-parity: no fixtures in $FIXDIR"; exit 1; }
  name="$(basename "$fix" .kai)"

  # --- native backend: emit object in-process, link, run ---
  obj="$WORK/$name.o"
  nbin="$WORK/$name-native"
  env KAI_NATIVE_RUNTIME_BC="$RUNTIME_LLVM_BC" "$KAIC2" $EDITION_FLAG --emit=native "$fix" >/dev/null 2>"$WORK/$name.nemit.err" || :
  # The spine derives the object path from the source: foo.kai -> foo.o.
  src_obj="${fix%.kai}.o"
  if [ -f "$src_obj" ]; then
    mv "$src_obj" "$obj"
  fi
  if [ ! -f "$obj" ]; then
    echo "FAIL $name — native backend produced no object"
    cat "$WORK/$name.nemit.err" 2>/dev/null || true
    fail=$((fail + 1))
    continue
  fi
  # With the leaf-only hot bitcode linked in-process, the object needs the cc
  # runtime OWNER object for main + the singletons + the scheduler + non-leaf
  # kaix_* (compiled once above). Without the bitcode, link runtime_llvm.c
  # whole as before (self-contained legacy path).
  if [ -n "$RUNTIME_LLVM_BC" ]; then
    nlink_cmd='"$CC" "$obj" "$OWNER_O" -o "$nbin" -lm'
  else
    nlink_cmd='"$CC" "$obj" "$RUNTIME_LLVM_C" -I "$ROOT/stage2" -I "$ROOT/stage0" -o "$nbin" -lm'
  fi
  if ! eval "$nlink_cmd" >"$WORK/$name.nlink.err" 2>&1; then
    echo "FAIL $name — native object did not link"
    cat "$WORK/$name.nlink.err"
    fail=$((fail + 1))
    continue
  fi
  nout="$("$nbin" 2>/dev/null)" && nrc=0 || nrc=$?

  # --- C-direct backend (the oracle): emit C, compile, run ---
  cfile="$WORK/$name.c"
  cbin="$WORK/$name-c"
  if ! "$KAIC2" $EDITION_FLAG "$fix" >"$cfile" 2>"$WORK/$name.cemit.err"; then
    echo "FAIL $name — C-direct backend failed to emit"
    cat "$WORK/$name.cemit.err"
    fail=$((fail + 1))
    continue
  fi
  if ! "$CC" "$cfile" -I "$ROOT/stage2" -I "$ROOT/stage0" -o "$cbin" -lm \
       >"$WORK/$name.clink.err" 2>&1; then
    echo "FAIL $name — C-direct object did not link"
    cat "$WORK/$name.clink.err"
    fail=$((fail + 1))
    continue
  fi
  cout="$("$cbin" 2>/dev/null)" && crc=0 || crc=$?

  # --- diff exit code + stdout ---
  if [ "$nrc" != "$crc" ] || [ "$nout" != "$cout" ]; then
    echo "FAIL $name — native vs C-direct diverged"
    echo "  native: rc=$nrc stdout=[$nout]"
    echo "  C-dir : rc=$crc stdout=[$cout]"
    fail=$((fail + 1))
    continue
  fi
  echo "ok   $name (rc=$nrc)"
  pass=$((pass + 1))
done

echo "test-native-parity: $pass passed, $fail failed"
[ "$fail" -eq 0 ]
