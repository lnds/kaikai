#!/bin/sh
# A caller compiled in a later build passes the dictionaries that a private
# function's body made it take.
#
# An exported generic function calls private helpers whose type parameters are
# only used, never listed, and whose signatures say nothing of the protocols
# their bodies call. The program is edited after the module has its object.

set -eu
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
KAI="$ROOT/bin/kai"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT INT TERM

fail() { echo "units_inferred_needs: FAIL — $1"; exit 1; }

"$ROOT/tools/kaic2-native-capable.sh" "$ROOT/stage2/kaic2" > /dev/null 2>&1 || {
  echo "units_inferred_needs: SKIP — native backend unavailable"; exit 0; }

mkdir -p "$WORK/store"
cat > "$WORK/tally.kai" <<'EOK'
pub type Crate[a] = { items: [a] }

pub fn crate[a](xs: [a]) : Crate[a] = Crate { items: xs }

fn count_loop(xs: [a], x: a, n: Int) : Int = match xs {
  [] -> n
  [y, ...rest] -> count_loop(rest, x, if y == x { n + 1 } else { n })
}

fn put_all(xs: [a], out: Array[Int], x: a) : Unit / Mutable {
  let _set = array_set(out, 0, count_loop(xs, x, 0))
  ()
}

pub fn times[a: Eq](xs: [a], x: a) : Int = count_loop(xs, x, 0)

pub fn tally[a: Eq](c: Crate[a], x: a) : Int {
  let out: Array[Int] = array_make(1, 0)
  put_all(c.items, out, x)
  array_get(out, 0)
}
EOK

export KAI_BIN_MEMO=0 KAI_UNITS_CACHE_DIR="$WORK/store" KAI_BACKEND=native KAI_NATIVE_OPT=1

# $1: what the program prints, $2: its expression
prints() {
  cat > "$WORK/main.kai" <<EOK
import tally

#[derive(Eq)]
type Card = { suit: String, rank: Int }

fn main() : Unit / Console = print("#{$2}")
EOK
  "$KAI" build "$WORK/main.kai" -o "$WORK/main" > "$WORK/log" 2>&1 \
    || { cat "$WORK/log"; fail "the build of '$2' failed"; }
  got="$("$WORK/main")" || fail "'$2' stopped"
  [ "$got" = "$1" ] || fail "'$2' printed $got, not $1"
}

prints 2 'tally.times([1, 2, 1], 1)'
prints 1 'tally.times(["a", "b"], "b")'
prints 2 'tally.tally(tally.crate(["a", "b", "a"]), "a")'
prints 1 'tally.tally(tally.crate([Card { suit: "x", rank: 1 }]), Card { suit: "x", rank: 1 })'
prints 0 'tally.times([Card { suit: "x", rank: 1 }], Card { suit: "x", rank: 2 })'

echo "units_inferred_needs: OK — callers of a kept unit pass the dictionaries its private functions take"
