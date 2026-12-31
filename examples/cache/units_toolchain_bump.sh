#!/bin/sh
# The compiler is part of a compiled unit's key: a rebuilt compiler may emit
# other code for the same source, so it never links what the old one left. A
# two-module project is built twice (the second build compiles nothing), then
# kaic2 gets another build id and the third build compiles every unit again.
# The kaic2 it touches is a copy in a development layout of its own: other
# builds may be using the tree's.

set -eu

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
KAIC2="$ROOT/stage2/kaic2"

PROJ="$(mktemp -d)"
trap 'rm -rf "$PROJ"' EXIT INT TERM

if ! "$ROOT/tools/kaic2-native-capable.sh" "$KAIC2" > /dev/null 2>&1; then
  echo "units_toolchain_bump SKIP — kaic2 has no libLLVM native backend"
  exit 0
fi

TREE="$PROJ/tree"
KAI="$TREE/bin/kai"
mkdir -p "$TREE/bin" "$TREE/stage2"
cp "$ROOT/bin/kai" "$TREE/bin/kai"
cp "$KAIC2" "$TREE/stage2/kaic2"
cp "$ROOT/VERSION" "$ROOT/EDITION" "$TREE/"
for d in stage0 stdlib tools stage2/runtime.h stage2/runtime; do
  ln -s "$ROOT/$d" "$TREE/$d"
done

cat > "$PROJ/dom.kai" <<'EOF'
#[derive(Show)]
pub type Mov = { id: Int, glosa: String }
EOF
cat > "$PROJ/main.kai" <<'EOF'
import dom

fn main() {
  let ms = [dom.Mov { id: 1, glosa: "uno" }]
  println("#{ms}")
}
EOF

store="$PROJ/units"
out="$PROJ/out"

build() {
  KAI_BIN_MEMO=0 KAI_UNITS_CACHE_DIR="$store" KAI_CORE_CACHE_DIR="$PROJ/core-cache" \
    KAI_BACKEND=native "$KAI" build "$PROJ/main.kai" -o "$out" 2>"$PROJ/$1.err" 1>/dev/null \
    || { echo "units_toolchain_bump FAIL ($1) — build failed"; cat "$PROJ/$1.err"; exit 1; }
  got="$("$out")"
  [ "$got" = "[Mov { id: 1, glosa: uno }]" ] \
    || { echo "units_toolchain_bump FAIL ($1) — wrong output: '$got'"; exit 1; }
}

build cold
objs1=$(find "$store" -name '*.o' -not -path '*/runtime/*' | wc -l | tr -d ' ')
[ "$objs1" -ge 2 ] || { echo "units_toolchain_bump FAIL — cold build cached $objs1 objects (want >= 2)"; exit 1; }

touch "$PROJ/stamp"
build warm
rewritten=$(find "$store" -name '*.o' -not -path '*/runtime/*' -newer "$PROJ/stamp" | wc -l | tr -d ' ')
[ "$rewritten" = "0" ] || { echo "units_toolchain_bump FAIL — warm build rewrote $rewritten objects (want 0: all hits)"; exit 1; }

# Perturb the toolchain id: a new kaic2 mtime is a new build id.
touch -t 200001010000 "$TREE/stage2/kaic2"
touch "$PROJ/stamp2"
build bumped
fresh=$(find "$store" -name '*.o' -not -path '*/runtime/*' -newer "$PROJ/stamp2" | wc -l | tr -d ' ')
[ "$fresh" -ge "$objs1" ] || { echo "units_toolchain_bump FAIL — bumped build re-emitted only $fresh objects (want $objs1: every unit)"; exit 1; }

echo "units_toolchain_bump OK — a warm build compiles nothing, another compiler compiles every unit"
exit 0
