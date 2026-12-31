#!/bin/sh
# tools/binserialize-budget-gate.sh — wall time of 100 BinSerialize decodes,
# held under the ceiling (ms) of tools/binserialize-budget.txt. A benchmark
# that does not build, crashes or decodes wrong fails: it has no time to compare.
set -eu
# Measures optimised code.
export KAI_PROFILE="${KAI_PROFILE:-optimized}"

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
KAI="${KAI:-$ROOT/bin/kai}"
work="$ROOT/stage2/build/binserialize-budget"
mkdir -p "$work"

fail() { echo "binserialize-budget FAIL — $1"; exit 1; }

"$KAI" build "$ROOT/tools/bench-binserialize-roundtrip.kai" -o "$work/bench" > "$work/build.log" 2>&1 \
  || { cat "$work/build.log"; fail "build error"; }
/usr/bin/time -p "$work/bench" > "$work/out" 2> "$work/time" \
  || { cat "$work/out" "$work/time"; fail "the benchmark did not run to completion"; }

ceiling="$(grep -v '^#' "$ROOT/tools/binserialize-budget.txt" | head -1)"
wall_ms="$(awk '/^real/ { printf "%d", $2 * 1000 }' "$work/time")"
[ -n "$wall_ms" ] || { cat "$work/time"; fail "time(1) reported no wall time"; }
per_decode="$(awk -v ms="$wall_ms" 'BEGIN { printf "%.2f", ms / 100 }')"
[ "$wall_ms" -le "$ceiling" ] \
  || fail "100 decodes took $wall_ms ms ($per_decode ms per decode) > ceiling $ceiling ms"
echo "binserialize-budget OK — 100 decodes in $wall_ms ms ($per_decode ms/decode <= $((ceiling / 100)) ms ceiling)"
