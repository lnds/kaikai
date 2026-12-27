#!/bin/bash
# Checking a program's derives must cost O(types), not a pass over every
# type and impl for each field.
#
# Every module a program reaches adds its derives, so a cost per field that
# grows with the program makes a check of one small file as slow as the
# package it reaches. The gate checks N and 2N types, each holding the one
# before it, and compares the compiler's own allocation ledger: the growth
# exponent is pinned, not a count or a time.

set -u

cd "$(dirname "$0")/.."
ROOT="$(pwd)"
KAIC2="${KAIC2:-$ROOT/stage2/kaic2}"
WORK="$ROOT/stage2/build/derive-linearity"
N="${KAI_DERIVE_N:-100}"
# Linear is 200; the slack admits the depth of the balanced indexes.
MAX_RATIO="${KAI_DERIVE_MAX_RATIO:-235}"

[ -x "$KAIC2" ] || { echo "derive-linearity: kaic2 not built" >&2; exit 1; }

rm -rf "$WORK"; mkdir -p "$WORK"

gen() {
  local n="$1" out="$2" i=1
  printf '#[derive(Eq, Show)]\ntype T0 = { a: Int }\n' > "$out"
  while [ "$i" -le "$n" ]; do
    printf '#[derive(Eq, Show)]\ntype T%d = { a: Int, b: String, c: T%d }\n' "$i" "$((i - 1))" >> "$out"
    i=$((i + 1))
  done
  printf 'fn main() : Unit / Stdout = Stdout.print("#{T0 { a: 1 } == T0 { a: 1 }}")\n' >> "$out"
}

allocs() {
  KAIKAI_STDLIB_PATH="$ROOT/stdlib" KAI_TRACE_RC=1 "$KAIC2" --check --path "$ROOT/stdlib" "$1" 2>&1 >/dev/null \
    | sed -n 's/.*alloc_total=\([0-9]*\).*/\1/p' | head -1
}

gen 0        "$WORK/base.kai"
gen "$N"     "$WORK/n.kai"
gen $((N*2)) "$WORK/n2.kai"

a0="$(allocs "$WORK/base.kai")"
a1="$(allocs "$WORK/n.kai")"
a2="$(allocs "$WORK/n2.kai")"

for v in "$a0" "$a1" "$a2"; do
  case "$v" in ''|*[!0-9]*) echo "derive-linearity: no ledger from kaic2" >&2; exit 1 ;; esac
done

d1=$((a1 - a0))
d2=$((a2 - a0))
[ "$d1" -gt 0 ] || { echo "derive-linearity: no allocations of the derives at n=$N" >&2; exit 1; }

ratio=$(( d2 * 100 / d1 ))
if [ "$ratio" -gt "$MAX_RATIO" ]; then
  echo "derive-linearity: FAIL — allocations grow ${ratio}% from n=$N to n=$((N*2)) types (max ${MAX_RATIO}%)"
  echo "  n=0 $a0, n=$N $a1, n=$((N*2)) $a2"
  exit 1
fi
echo "derive-linearity: OK (${ratio}% growth for 2x the types, max ${MAX_RATIO}%)"
