#!/bin/sh
# The uses of a deprecated name are counted over the units read and the units
# kept: whichever module was edited, the build prints and reports what a build
# from an empty store does.

set -eu
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
KAI="$ROOT/bin/kai"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT INT TERM

fail() { echo "units_warned_count: FAIL — $1"; exit 1; }

PKG="$WORK/pkg"
mkdir "$PKG"
# $1: module, $2: text of the module's own string, $3: uses after the first
module() {
  {
    printf 'pub fn %s(s: String) : Int = {\n  let own = "%s"\n  string_length(s ++ own)' "$1" "$2"
    i=0
    while [ "$i" -lt "$3" ]; do printf ' + string_length(s)'; i=$((i + 1)); done
    printf ' + list_length([s])\n}\n'
  } > "$PKG/$1.kai"
}
cat > "$PKG/main.kai" <<'EOK'
import one
import two
import three

fn main() : Unit / Stdout = Stdout.print("#{one.one("a") + two.two("b") + three.three("c")}")
EOK

export KAI_BIN_MEMO=0
# $1: store, $2: output, then the flags of the build
build() {
  store="$1"; out="$2"; shift 2
  mkdir -p "$store"
  KAI_UNITS_CACHE_DIR="$store" "$KAI" build "$@" "$PKG/main.kai" > "$out" 2>&1 \
    || { cat "$out"; fail "the build failed"; }
}
# $1: what changed
check() {
  rm -rf "$WORK/empty"
  build "$WORK/empty" "$WORK/cold" -o "$WORK/out"
  build "$WORK/store" "$WORK/got" -o "$WORK/out"
  cmp -s "$WORK/cold" "$WORK/got" || { diff "$WORK/cold" "$WORK/got" || true; fail "$1: other diagnostics"; }
  build "$WORK/empty" "$WORK/cold.json" --diags-json
  build "$WORK/store" "$WORK/got.json" --diags-json
  cmp -s "$WORK/cold.json" "$WORK/got.json" || fail "$1: --diags-json differs"
}

module one a 1; module two b 2; module three c 3
build "$WORK/store" "$WORK/first" -o "$WORK/out"
grep -q '8 more like this' "$WORK/first" || { cat "$WORK/first"; fail "the uses of string_length are not counted"; }
grep -q '2 more like this' "$WORK/first" || { cat "$WORK/first"; fail "the uses of list_length are not counted"; }
check "nothing changed"
module one x 4; check "the first module edited"
module two y 0; check "the second module edited"
module three z 5; check "the last module edited"

echo "units_warned_count: OK — kept and read units are counted together"
