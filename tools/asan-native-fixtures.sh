#!/usr/bin/env bash
# Build fixtures with the native backend under ASAN with the cell pool off,
# run each against its .out.expected, and fail on any sanitizer diagnostic,
# crash or difference. Fixtures fan out over the host's cores.
#
#   tools/asan-native-fixtures.sh <label> <dir> <fixture>...
#
# RUN_THREADS sets KAI_THREADS for the fixtures' runs (unset: the default);
# ASAN_NATIVE_JOBS the worker count.
set -euo pipefail

LABEL="${1:?usage: asan-native-fixtures.sh <label> <dir> <fixture>...}"
DIR="${2:?missing fixture directory}"
shift 2
[ "$#" -gt 0 ] || { echo "$LABEL FAIL — no fixtures given"; exit 1; }

cd "$(dirname "$0")/.."
WORK="$PWD/stage2/build/asan-native-$LABEL"
mkdir -p "$WORK"

JOBS="${ASAN_NATIVE_JOBS:-$( { nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null; } | head -n1 )}"
case "$JOBS" in ''|*[!0-9]*) JOBS=4 ;; esac

# The runtime bitcodes are uninstrumented, and the inline one would splice its
# hot paths past ASAN: without them the runtime is compiled from source.
restore_bc() {
  local bc
  for bc in runtime_llvm.bc runtime_inline.bc; do
    [ ! -f "$WORK/$bc.hidden" ] || mv "$WORK/$bc.hidden" "stage0/$bc"
  done
}
trap restore_bc EXIT
trap 'exit 130' INT TERM
for bc in runtime_llvm.bc runtime_inline.bc; do
  [ ! -f "stage0/$bc" ] || mv "stage0/$bc" "$WORK/$bc.hidden"
done

export CFLAGS="-std=c99 -O1 -g -fsanitize=address -fno-omit-frame-pointer -DKAI_NO_CELL_POOL -Wno-unused-function -Wno-unused-variable"

check() {
  local name="$1" out="$WORK/$1" rc=0
  if ! KAI_BACKEND=native bin/kai build "$DIR/$name.kai" -o "$out" 2> "$out.build"; then
    echo "$LABEL FAIL $name (native ASAN build errored)"; cat "$out.build"; return 1
  fi
  ASAN_OPTIONS="abort_on_error=0:halt_on_error=1:detect_leaks=0" \
    env ${RUN_THREADS:+KAI_THREADS="$RUN_THREADS"} "$out" > "$out.out" 2> "$out.err" || rc=$?
  if grep -qE 'AddressSanitizer|heap-use-after-free|runtime error:' "$out.err"; then
    echo "$LABEL FAIL $name — sanitizer diagnostic:"; cat "$out.err"; return 1
  fi
  if [ "$rc" -ne 0 ]; then
    echo "$LABEL FAIL $name (run crashed, exit $rc)"; tail -20 "$out.err"; return 1
  fi
  if ! diff "$DIR/$name.out.expected" "$out.out" > "$out.diff"; then
    echo "$LABEL DIFF $name"; cat "$out.diff"; return 1
  fi
  echo "$LABEL OK $name"
}

# A worker prints its report in one piece, so reports do not interleave.
worker() {
  local report rc=0
  report="$(check "$1")" || rc=$?
  printf '%s\n' "$report"
  return "$rc"
}
export LABEL DIR WORK
export -f check worker

# The first fixture runs alone: it fills the caches the others share.
status=0
{
  worker "$1" || status=1
  shift
  printf '%s\n' "$@" | xargs -P "$JOBS" -I{} bash -c 'worker "$1"' _ {} || status=1
  echo "$status" > "$WORK/status"
} | tee "$WORK/report"

[ "$(cat "$WORK/status")" -eq 0 ] || exit 1
passed="$(grep -c "^$LABEL OK " "$WORK/report")"
[ "$passed" -eq "$#" ] || { echo "$LABEL FAIL — $passed of $# fixtures reported"; exit 1; }
echo "$LABEL OK — $passed fixtures clean"
