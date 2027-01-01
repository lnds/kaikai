#!/bin/sh
# A warm build keeps the `#[constructor]` fn of a kept unit.
#
# The store holds `geo` from the first build. The second edits only the root,
# which calls `make` through the type's name, so no text spells `make`.

set -eu
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
KAI="$ROOT/bin/kai"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT INT TERM

fail() { echo "units_constructor_warm: FAIL — $1"; exit 1; }

cat > "$WORK/geo.kai" <<'EOK'
pub type Point = { x: Int }

#[constructor]
pub fn make(x: Int) : Point = Point { x: x * 2 }
EOK

export KAI_BIN_MEMO=0

# $1: backend, $2: the constructor's spelling, $3: argument, $4: output
build() {
  printf 'import geo\n\nfn main() : Unit / Stdout = println("#{%s(%s).x}")\n' "$2" "$3" > "$WORK/main.kai"
  "$KAI" build --backend="$1" "$WORK/main.kai" -o "$WORK/main" > "$WORK/log" 2>&1 \
    || { cat "$WORK/log"; fail "the $1 build of $2($3) failed"; }
  got="$("$WORK/main")" || fail "the $1 program stopped"
  [ "$got" = "$4" ] || fail "the $1 program printed $got, not $4"
}

# $1: backend
warm() {
  export KAI_UNITS_CACHE_DIR="$WORK/store-$1"
  mkdir -p "$KAI_UNITS_CACHE_DIR"
  build "$1" Point 1 2
  build "$1" Point 3 6
  build "$1" geo.Point 4 8
}

warm c
if "$ROOT/tools/kaic2-native-capable.sh" "$ROOT/stage2/kaic2" > /dev/null 2>&1; then warm native; fi

echo "units_constructor_warm: OK — a marked constructor is read from a kept unit"
