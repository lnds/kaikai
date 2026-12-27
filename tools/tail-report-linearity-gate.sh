#!/bin/bash
# Reporting the tail calls that stay calls must cost O(program), not a pass
# over every function for each call, nor an edge from each call through a
# closure to each closure.
#
# The gate compiles N and 2N pairs of mutually recursive functions, each pair
# reported, with the native backend, and compares the compiler's own
# allocation ledger: the growth exponent is pinned, not a count or a time.
# Each pair also makes a closure and calls one.

set -u

cd "$(dirname "$0")/.."
ROOT="$(pwd)"
KAIC2="${KAIC2:-$ROOT/stage2/kaic2}"
WORK="$ROOT/stage2/build/tail-report-linearity"
N="${KAI_TAIL_REPORT_N:-600}"
# Linear is 200; the slack admits the depth of the balanced indexes.
MAX_RATIO="${KAI_TAIL_REPORT_MAX_RATIO:-235}"

[ -x "$KAIC2" ] || { echo "tail-report-linearity: kaic2 not built" >&2; exit 1; }

rm -rf "$WORK"; mkdir -p "$WORK"

# The functions of a pair check a postcondition after their call, so the pair
# is reported. The record keeps the pairs out of the purity table and
# out of closure specialisation, which have costs of their own.
gen() { # pairs out
  local n="$1" out="$2" i=1
  printf 'type Step = { go: (Int) -> Int }\n' > "$out"
  while [ "$i" -le "$n" ]; do
    printf 'fn a%d(n: Int, s: Step) : Int ensures n >= 0 = if n == 0 { (s.go)(1) + (s.go)(2) + (s.go)(3) + (s.go)(4) } else { b%d(n - 1, s) }\n' "$i" "$i"
    printf 'fn b%d(n: Int, s: Step) : Int ensures n >= 0 = if n == 0 { 0 } else { a%d(n - 1, Step { go: (x) => x + n }) }\n' "$i" "$i"
    i=$((i + 1))
  done >> "$out"
  printf 'fn main() : Unit / Stdout = Stdout.print("#{a1(3, Step { go: (x) => x })}")\n' >> "$out"
}

# `alloc_total` of one native emit; a program whose pairs are not reported
# measures nothing.
allocs() { # program pairs
  local objs="$WORK/objs" err="$WORK/err" warned
  rm -rf "$objs"; mkdir -p "$objs"
  KAIKAI_STDLIB_PATH="$ROOT/stdlib" KAI_TRACE_RC=1 "$KAIC2" --emit=native-modular \
    --native-obj-dir "$objs" --path "$ROOT/stdlib" "$1" >/dev/null 2>"$err" \
    || { echo "tail-report-linearity: $1 does not compile" >&2; head -5 "$err" >&2; return 1; }
  warned="$(grep -c 'but not as a guaranteed tail call' "$err")"
  [ "$warned" -ge "$2" ] || { echo "tail-report-linearity: $warned reports for $2 pairs" >&2; return 1; }
  sed -n 's/.*alloc_total=\([0-9]*\).*/\1/p' "$err" | head -1
}

gen 1        "$WORK/base.kai"
gen "$N"     "$WORK/n.kai"
gen $((N*2)) "$WORK/n2.kai"

a0="$(allocs "$WORK/base.kai" 1)" || exit 1
a1="$(allocs "$WORK/n.kai" "$N")" || exit 1
a2="$(allocs "$WORK/n2.kai" $((N*2)))" || exit 1

for v in "$a0" "$a1" "$a2"; do
  case "$v" in ''|*[!0-9]*) echo "tail-report-linearity: no ledger from kaic2" >&2; exit 1 ;; esac
done

[ "$a1" -gt "$a0" ] || { echo "tail-report-linearity: no allocations of the pairs at n=$N" >&2; exit 1; }

ratio=$(( (a2 - a0) * 100 / (a1 - a0) ))
if [ "$ratio" -gt "$MAX_RATIO" ]; then
  echo "tail-report-linearity: FAIL — allocations grow ${ratio}% from n=$N to n=$((N*2)) pairs (max ${MAX_RATIO}%)"
  echo "  n=1 $a0, n=$N $a1, n=$((N*2)) $a2"
  exit 1
fi
echo "tail-report-linearity: OK (${ratio}% growth for 2x the pairs, max ${MAX_RATIO}%)"
