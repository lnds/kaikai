#!/bin/sh
# The test blocks a build keeps are part of what a unit is.
#
# One store serves, in turn, a package under test, a package that depends on
# it, a build and the first package again. Each run has exactly the blocks of
# its own package, whatever the store already holds, and a test after a build
# at the same level compiles the core no second time.

set -eu
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
KAI="$ROOT/bin/kai"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT INT TERM

fail() { echo "units_test_blocks: FAIL — $1"; exit 1; }

"$ROOT/tools/kaic2-native-capable.sh" "$ROOT/stage2/kaic2" > /dev/null 2>&1 || {
  echo "units_test_blocks: SKIP — native backend unavailable"; exit 0; }

mkdir -p "$WORK/shape" "$WORK/user" "$WORK/store"
cat > "$WORK/shape/kai.toml" <<'EOF'
name = "shape"
version = "0.1.0"
entry = "main.kai"
EOF
cat > "$WORK/shape/area.kai" <<'EOF'
pub fn area(w: Int, h: Int) : Int = w * h
test "area of a square" { assert area(3, 3) == 9 }
EOF
cat > "$WORK/shape/main.kai" <<'EOF'
import area
fn main() : Unit / Console = print("#{area.area(2, 5)}")
test "area of nothing" { assert area.area(0, 7) == 0 }
EOF
cat > "$WORK/user/kai.toml" <<'EOF'
name = "user"
version = "0.1.0"
entry = "main.kai"

[dependencies]
shape = { path = "../shape" }
EOF
cat > "$WORK/user/main.kai" <<'EOF'
import shape.area
fn main() : Unit / Console = print("#{area.area(4, 5)}")
test "area of a strip" { assert area.area(1, 6) == 6 }
EOF

export KAI_BIN_MEMO=0 KAI_UNITS_CACHE_DIR="$WORK/store" KAI_BACKEND=native KAI_NATIVE_OPT=1

# $1: label, $2: directory, the rest: the names of the blocks that must run
blocks_are() {
  label="$1"; dir="$2"; shift 2
  (cd "$dir" && "$KAI" test) > "$WORK/$label.out" 2>&1 \
    || { cat "$WORK/$label.out"; fail "$label: the tests did not pass"; }
  sed -n 's/^ *ok  *//p' "$WORK/$label.out" | sort > "$WORK/$label.got"
  printf '%s\n' "$@" | sort | cmp -s - "$WORK/$label.got" \
    || { cat "$WORK/$label.out"; fail "$label: other blocks ran"; }
}
big_objects() { find "$WORK/store" -name '*.o' -size +100k ! -path '*/runtime/*' | wc -l | tr -d ' '; }

(cd "$WORK/shape" && "$KAI" build -o "$WORK/shape-bin") > "$WORK/build.log" 2>&1 \
  || { cat "$WORK/build.log"; fail "the build failed"; }
[ "$("$WORK/shape-bin")" = 10 ] || fail "the program printed something else"
core=$(big_objects)
[ "$core" -ge 1 ] || fail "the build kept no object of the core"

blocks_are user-first "$WORK/user" "area of a strip"
blocks_are shape-first "$WORK/shape" "area of a square" "area of nothing"
blocks_are user-again "$WORK/user" "area of a strip"
blocks_are shape-again "$WORK/shape" "area of a square" "area of nothing"
[ "$(big_objects)" -eq "$core" ] || fail "a test build compiled the core again"

echo "units_test_blocks: OK — a run has the blocks of its own package, and shares the core with a build"
