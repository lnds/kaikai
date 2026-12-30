#!/bin/sh
# Compiled units versus the build mode. A debug build emits DWARF naming the
# source files, so its objects are its own: a debug build links no object of
# another mode (it would lose the debug info), and no other mode links one of
# its objects (it would carry DWARF it never asked for).

set -eu
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
KAIC2="$ROOT/stage2/kaic2"
EDITION_FLAG="--edition $(cat "$ROOT/EDITION")"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT INT TERM
TID="fixture-$(cksum < "$KAIC2" | cut -d' ' -f1)"

fail() { echo "units_build_mode: FAIL — $1"; exit 1; }

"$ROOT/tools/kaic2-native-capable.sh" "$KAIC2" > /dev/null 2>&1 || {
  echo "units_build_mode: SKIP — native backend unavailable"; exit 0; }
printf 'fn main() : Unit / Stdout = Stdout.print("n=#{[3, 1, 2] |> list.reverse |> list.length}")\n' > "$WORK/main.kai"

# $1: store, $2: build mode, $3: objects list out
build() {
  mkdir -p "$1"
  src=""; [ "$2" != debug ] || src="$WORK/main.kai"
  # shellcheck disable=SC2086
  (cd "$WORK" && KAI_BUILD_MODE="$2" KAI_DEBUG_SRC="$src" "$KAIC2" $EDITION_FLAG --emit=native \
     --native-obj-dir "$1" --toolchain-id "$TID" main.kai > "$3" 2> "$3.err") \
    || { cat "$3.err"; fail "$2 build failed"; }
  [ "$(wc -l < "$3")" -ge 2 ] || { cat "$3"; fail "a $2 build made one object"; }
}

# Whether every object of the list $1 carries DWARF, or none does.
dwarf() {
  with=0; without=0
  while read -r o; do
    if objdump -h "$o" 2> /dev/null | grep -q debug_info; then with=$((with + 1)); else without=$((without + 1)); fi
  done < "$1"
  if [ "$with" = 0 ]; then echo none; elif [ "$without" -le 1 ]; then echo all; else echo some; fi
}

# One store for both modes, in either order.
for order in "default debug" "debug default"; do
  store="$WORK/store-${order%% *}"
  for mode in $order; do
    build "$store" "$mode" "$store.$mode"
    want=none; [ "$mode" != debug ] || want=all
    got="$(dwarf "$store.$mode")"
    [ "$got" = "$want" ] || fail "'$order': $got of the objects of the $mode build carry DWARF, want $want"
  done
  [ -z "$(sort "$store.default" "$store.debug" | uniq -d)" ] || fail "'$order': an object is in both builds"
done

echo "units_build_mode OK — a debug build and the others share no object"
