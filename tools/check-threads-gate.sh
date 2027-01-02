#!/bin/bash
# Function bodies are typed on every scheduler thread, and nothing the
# compiler writes may depend on how many there are. Programs compiled at one
# thread and at several must give the same output:
#
#   self         the compiler's own package: the emitted C.
#   units        the same package compiled by units, which go through the back
#                half and the emitter on every thread: the text of each unit.
#   diagnostics  examples/check_threads: errors, and holes, spread over
#                modules and over private fns typed in later waves. The text
#                is also held to its golden, so a change that reorders every
#                thread count alike shows too. A few bodies are typed on one
#                thread, so each program is also compiled COPIES modules wide.
set -u
cd "$(dirname "$0")/.."
ROOT="$(pwd)"
KAIC2="$ROOT/stage2/kaic2"
# `emit` checks the emitted C, the diagnostics and the holes; `units` the unit
# texts; no argument runs both. Each is several whole-compiler compiles.
PART="${1:-all}"
case "$PART" in all|emit|units) ;; *) echo "check-threads: unknown part '$PART'" >&2; exit 2 ;; esac
WORK="$ROOT/stage2/build/check-threads-$PART"
FIXTURE=examples/check_threads
EDITION="$(cat EDITION)"
THREADS="4 16"
COPIES=60
[ -x "$KAIC2" ] || { echo "check-threads: FAIL — no stage2/kaic2"; exit 1; }
rm -rf "$WORK"; mkdir -p "$WORK"
export KAIKAI_STDLIB_PATH="$ROOT/stdlib"
fail=0

# same <what>: every thread count wrote what one thread did.
same() {
  local t
  for t in $THREADS; do
    cmp -s "$WORK/$1.1" "$WORK/$1.$t" && continue
    echo "check-threads: FAIL — $1 differs between 1 and $t threads"
    diff "$WORK/$1.1" "$WORK/$1.$t" | head -20
    fail=1
  done
}

self() { # threads
  (cd stage2 && KAI_THREADS=$1 "$KAIC2" --edition "$EDITION" --path . --path "$ROOT/stdlib" main.kai) \
    > "$WORK/self.$1" 2> "$WORK/self-err.$1" || : > "$WORK/self-failed.$1"
}

units() { # threads
  (cd stage2 && KAI_THREADS=$1 "$KAIC2" --edition "$EDITION" --emit=c-modular --path . --path "$ROOT/stdlib" main.kai) \
    > "$WORK/units.$1" 2> "$WORK/units-err.$1" || : > "$WORK/units-failed.$1"
}

diags() { # threads <name> <file> [flag]
  KAI_THREADS=$1 "$KAIC2" --edition "$EDITION" --path stdlib ${4:+"$4"} "$3" > "$WORK/$2.$1" 2>&1
}

# widen <module>: a program importing COPIES copies of the fixture module.
widen() {
  local i dir="$WORK/wide-$1"
  mkdir -p "$dir"
  for ((i = 0; i < COPIES; i++)); do
    sed '/^fn main() {/,$d' "$FIXTURE/$1.kai" > "$dir/$1_$i.kai"
    echo "import $1_$i"
  done > "$dir/main.kai"
  echo 'fn main() { print("wide") }' >> "$dir/main.kai"
}

if [ "$PART" != emit ]; then
for t in 1 $THREADS; do units "$t"; done
for t in 1 $THREADS; do
  if [ -e "$WORK/units-failed.$t" ] || [ ! -s "$WORK/units.$t" ]; then
    echo "check-threads: FAIL — the compiler does not compile by units at $t threads"
    head -20 "$WORK/units-err.$t"
    exit 1
  fi
done
for what in units units-err; do same "$what"; done
fi
if [ "$PART" = units ]; then
  [ "$fail" -eq 0 ] || exit 1
  echo "check-threads OK (1, $(echo $THREADS | sed 's/ /, /g') threads: unit texts are identical)"
  exit 0
fi
widen shapes
widen holes
for t in 1 $THREADS; do self "$t" & done
wait
for t in 1 $THREADS; do
  if [ -e "$WORK/self-failed.$t" ] || [ ! -s "$WORK/self.$t" ]; then
    echo "check-threads: FAIL — the compiler does not compile at $t threads"
    head -20 "$WORK/self-err.$t"
    exit 1
  fi
  diags "$t" text "$FIXTURE/main.kai"
  diags "$t" json "$FIXTURE/main.kai" --diags-json
  diags "$t" holes "$FIXTURE/holes.kai" --holes-json-scope
  diags "$t" wide-text "$WORK/wide-shapes/main.kai"
  diags "$t" wide-json "$WORK/wide-shapes/main.kai" --diags-json
  diags "$t" wide-holes "$WORK/wide-holes/main.kai" --holes-json-scope
done
for what in self self-err text json holes wide-text wide-json wide-holes; do same "$what"; done

# expect <what> <pattern> <count>: the program still has what it is here to order.
expect() {
  local n; n="$(grep -o "$2" "$WORK/$1.1" | wc -l | tr -d ' ')"
  [ "$n" -ge "$3" ] || { echo "check-threads: FAIL — $1 shows $n of '$2', expected at least $3"; fail=1; }
}
expect wide-text '^error:' $((COPIES * 3))
expect wide-holes '"in_scope"' $((COPIES * 4))

sed "s|$ROOT/||g" "$WORK/text.1" > "$WORK/text.shown"
diff -u "$FIXTURE/main.err.expected" "$WORK/text.shown" \
  || { echo "check-threads: FAIL — the diagnostics of $FIXTURE changed"; fail=1; }

[ "$fail" -eq 0 ] || exit 1
echo "check-threads OK (1, $(echo $THREADS | sed 's/ /, /g') threads: emitted C, diagnostics and holes are identical)"
