#!/bin/sh
# A warm build reads what a collection literal calls in a kept unit.
#
# The store holds `map` and `set` from a program that calls neither builder.
# The next one writes them only as literals, so no text spells `from`.

set -eu
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
KAI="$ROOT/bin/kai"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT INT TERM

fail() { echo "units_sugar_reach_warm: FAIL — $1"; exit 1; }

cat > "$WORK/warm.kai" <<'EOK'
import collections.map
import collections.set

fn main() : Unit / Stdout = println("#{map.size(map.empty())} #{set.size(set.empty())}")
EOK
cat > "$WORK/lit.kai" <<'EOK'
import collections.map
import collections.set

fn main() : Unit / Stdout = {
  let m = %{ "a": 1 }
  let n = %{ ...m, "b": 2 }
  let s = %[ 1, 2 ]
  let t = %[ ...s, 3 ]
  let v = match n["b"] {
    Some(x) -> x
    None -> 0
  }
  println("#{v} #{set.size(t)}")
}
EOK

export KAI_BIN_MEMO=0

# $1: backend
build() {
  export KAI_UNITS_CACHE_DIR="$WORK/store-$1"
  mkdir -p "$KAI_UNITS_CACHE_DIR"
  "$KAI" build --backend="$1" "$WORK/warm.kai" -o "$WORK/warm" > "$WORK/log" 2>&1 \
    || { cat "$WORK/log"; fail "the $1 build of warm.kai failed"; }
  "$KAI" build --backend="$1" "$WORK/lit.kai" -o "$WORK/lit" > "$WORK/log" 2>&1 \
    || { cat "$WORK/log"; fail "the $1 build over a warm store failed"; }
  got="$("$WORK/lit")" || fail "the $1 program stopped"
  [ "$got" = "2 3" ] || fail "the $1 program printed $got, not 2 3"
}

build c
if "$ROOT/tools/kaic2-native-capable.sh" "$ROOT/stage2/kaic2" > /dev/null 2>&1; then build native; fi

echo "units_sugar_reach_warm: OK — a literal's builder is read from a kept unit"
