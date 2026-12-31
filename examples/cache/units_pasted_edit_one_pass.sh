#!/bin/sh
# An edit to a body other units compile into theirs reads those units whole
# from the start: the build makes one pass of the front end.

set -eu
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
KAIC2="$ROOT/stage2/kaic2"
EDITION_FLAG="--edition $(cat "$ROOT/EDITION")"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT INT TERM
TID="fixture-$(cksum < "$KAIC2" | cut -d' ' -f1)"

fail() { echo "units_pasted_edit_one_pass: FAIL — $1"; exit 1; }

printf 'pub fn tag(n: Int) : Int = n + 1\n' > "$WORK/leaf.kai"
printf 'import leaf\n\npub fn twice(n: Int) : Int = leaf.tag(n) + leaf.tag(n)\n' > "$WORK/user.kai"
printf 'import user\n\nfn main() : Unit / Stdout = Stdout.print("n=#{user.twice(3)}")\n' > "$WORK/main.kai"

# $1: store, $2: stderr out
build() {
  mkdir -p "$1"
  # shellcheck disable=SC2086
  (cd "$WORK" && KAI_PASS_CLOCK=1 "$KAIC2" $EDITION_FLAG --emit=c-units --path "$ROOT/stdlib" \
     --core-cache-dir "$WORK/cc" --native-obj-dir "$1" --toolchain-id "$TID" main.kai > "$1.units" 2> "$2") \
    || { cat "$2"; fail "build failed"; }
}

passes() { grep -c '^pass-clock units ' "$1"; }

mkdir "$WORK/cc"
build "$WORK/store" "$WORK/first.err"
printf 'pub fn tag(n: Int) : Int = n + 2\n' > "$WORK/leaf.kai"
build "$WORK/store" "$WORK/edit.err"
[ "$(passes "$WORK/edit.err")" = 1 ] || fail "$(passes "$WORK/edit.err") passes after the edit, want 1"
build "$WORK/clean" "$WORK/clean.err"
for u in $(cat "$WORK/store.units"); do cat "$u"; done > "$WORK/edited.c"
for u in $(cat "$WORK/clean.units"); do cat "$u"; done > "$WORK/fresh.c"
cmp -s "$WORK/edited.c" "$WORK/fresh.c" || fail "the units differ from those of an empty store"

echo "units_pasted_edit_one_pass OK"
