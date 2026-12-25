#!/bin/sh
# Two imported modules that declare the same name resolve the same way from
# their cached blobs as from source: the warm C is the cold C, and the warm
# program prints the fixture's golden.

set -eu

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
KAIC2="$ROOT/stage2/kaic2"
FIX="$ROOT/examples/namespace-collisions/cache_warm_same_result"
PROJ="$(mktemp -d)"
trap 'rm -rf "$PROJ"' EXIT INT TERM

fail() { echo "userb_homonym_modules_warm: FAIL — $1"; exit 1; }

cp "$FIX"/*.kai "$PROJ/"
mkdir "$PROJ/cache"

build() {
  "$KAIC2" --edition "$(cat "$ROOT/EDITION")" "$@" --path "$ROOT/stdlib" --path "$PROJ" "$PROJ/main.kai" > "$PROJ/out.c" 2> "$PROJ/err" \
    || { cat "$PROJ/err"; fail "build exited non-zero ($*)"; }
}

build
mv "$PROJ/out.c" "$PROJ/plain.c"
build --user-cache --user-cache-dir "$PROJ/cache"
blobs="$(find "$PROJ/cache" -name '*.kab')"
[ -n "$blobs" ] || fail "the cold build cached nothing"
# Set in the past, a blob the warm build writes again shows by its mtime.
find "$PROJ/cache" -name '*.kab' -exec touch -t 200001010000 {} +
build --user-cache --user-cache-dir "$PROJ/cache"
[ -z "$(find "$PROJ/cache" -name '*.kab' -newermt 2001-01-01)" ] || fail "the warm build read no cached module: it wrote the blobs again"
cmp -s "$PROJ/plain.c" "$PROJ/out.c" || fail "the warm C differs from the uncached C"

${CC:-cc} -std=c99 -O1 -w -I "$ROOT/stage2" -I "$ROOT/stage0" "$PROJ/out.c" -o "$PROJ/bin" -lm || fail "the warm C does not compile"
[ "$("$PROJ/bin")" = "$(cat "$FIX/main.out.expected")" ] || fail "the warm program prints the wrong modules' names"
echo "userb_homonym_modules_warm: OK"
