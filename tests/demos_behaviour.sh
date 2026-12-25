#!/bin/sh
# tests/demos_behaviour.sh — what the demos compute, beyond `make -C demos
# verify`: the `test` blocks of the demos that hold them, and the exit status
# and message of the ones that read a file.
set -eu

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
KAI="$ROOT/bin/kai"
OUT="$ROOT/stage2/build/demos-behaviour"
mkdir -p "$OUT"
cd "$ROOT"

fail() { echo "demos-behaviour: FAIL — $1"; exit 1; }

for demo in blackjack toquefama 9d9l/huffman 9d9l/weather; do
  "$KAI" test --backend=c "demos/$demo/main.kai" > "$OUT/log" 2>&1 \
    || { cat "$OUT/log"; fail "the test blocks of demos/$demo"; }
  grep -qE '^([1-9][0-9]*)/\1 tests passed' "$OUT/log" \
    || { cat "$OUT/log"; fail "demos/$demo ran no test block"; }
done

"$KAI" build --backend=c demos/wc.kai -o "$OUT/wc" > "$OUT/log" 2>&1 || { cat "$OUT/log"; fail "demos/wc.kai does not build"; }
printf 'one\ttwo three\n\n' > "$OUT/tabs.txt"
got="$("$OUT/wc" "$OUT/tabs.txt")"
[ "$got" = "2 3 15 $OUT/tabs.txt" ] || fail "wc counted '$got' in a tab-separated file"

# reports_missing <file> <binary> [args]: exits 1, names the file on stderr, prints nothing.
reports_missing() {
  file="$1"; shift
  rc=0
  "$@" > "$OUT/out" 2> "$OUT/err" || rc=$?
  [ "$rc" -eq 1 ] || fail "$(basename "$1") exits $rc on a file it cannot open"
  [ ! -s "$OUT/out" ] || fail "$(basename "$1") prints a result for a file it cannot open"
  grep -qF "$file" "$OUT/err" || fail "$(basename "$1") does not name the file it cannot open"
}
reports_missing absent.txt "$OUT/wc" "$OUT/absent.txt"

"$KAI" build --backend=c demos/9d9l/vectores/main.kai -o "$OUT/vectores" > "$OUT/log" 2>&1 \
  || { cat "$OUT/log"; fail "demos/9d9l/vectores does not build"; }
reports_missing vectores/tests/input.txt "$OUT/vectores"

echo "demos-behaviour: OK"
