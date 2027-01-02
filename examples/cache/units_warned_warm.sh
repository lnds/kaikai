#!/bin/sh
# A unit with warnings is kept like a clean one: its record gives them again.
#
# A build with nothing changed and one after an edit elsewhere print what the
# first build printed, in the same order, as text and under --diags-json, and
# neither reads the warned unit again.

set -eu
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
KAI="$ROOT/bin/kai"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT INT TERM

fail() { echo "units_warned_warm: FAIL — $1"; exit 1; }

PKG="$WORK/pkg"
mkdir "$PKG"
cat > "$PKG/dep.kai" <<'EOK'
#[unstable]
pub fn fresh() : Int = 1

#[must_use("check it")]
pub type Checked = Checked(Int)

pub fn checked(n: Int) : Checked = Checked(n)

#[deprecated("use `newer`")]
pub fn old(n: Int) : Int = n
EOK
printf 'pub fn three() : Int = 3\n' > "$PKG/unused.kai"
cat > "$PKG/warned.kai" <<'EOK'
import dep
import unused
import spawn

effect Res {
  acquire() : Int
}

pub fn retired(s: String) : Int = string_length(s) + string_length(s ++ "x")

pub fn marked() : Int = {
  dep.checked(1)
  dep.old(2) + dep.fresh()
}

pub fn skipped() : Int = {
  let max = (a: Int, b: Int) => a + b
  match max([3, 9, 4]) {
    Some(m) -> m
    None -> max(1, 2)
  }
}

fn task() : Int = 7

fn stash[t](x: t) : [t] = [x]

pub fn branded() : Int / Spawn = nursery { n ->
  let f = n.spawn(task)
  let boxed = stash(f)
  n.await(f) + list.length(boxed)
}

pub fn shadowed() : Int = {
  let state = 4
  handle {
    Res.acquire()
  } with Res(5) {
    acquire(resume) -> resume(state)
    return(x) -> x
  }
}
EOK
cat > "$PKG/main.kai" <<'EOK'
import leaf
import warned

fn main() : Unit / Stdout + Spawn = {
  Stdout.print("#{warned.retired("ab") + warned.marked() + warned.skipped()}")
  Stdout.print("#{warned.branded() + warned.shadowed()} #{leaf.name()}")
}
EOK

export KAI_BIN_MEMO=0
leaf() { printf 'pub fn name() : String = "%s"\n' "$1" > "$PKG/leaf.kai"; }
# $1: backend, $2: store, $3: output, then the flags of the build
build() {
  be="$1"; store="$2"; out="$3"; shift 3
  mkdir -p "$store"
  KAI_UNITS_CACHE_DIR="$store" KAI_BACKEND="$be" "$KAI" build "$@" "$PKG/main.kai" > "$out" 2>&1 \
    || { cat "$out"; fail "the $be build failed"; }
}
warned_record() { ls -i "$1"/*.front | while read -r inode file; do
  if grep -qa retired "$file"; then echo "$inode $file"; fi
done; }
same() { cmp -s "$1" "$2" || { diff "$1" "$2" || true; fail "$3"; }; }

# $1: backend
run() {
  s="$WORK/store-$1"; w="$WORK/$1"
  leaf one
  build "$1" "$s" "$w.cold" -o "$WORK/out"
  for warning in 'is #\[unstable\]' 'unused import `unused`' 'skips the local `max`' \
      '`string_length` is deprecated' '1 more like this' '`dep.old` is deprecated' \
      'escapes brand tracking' 'unused value of type `Checked`' 'is the enclosing binding'; do
    grep -q "$warning" "$w.cold" || { cat "$w.cold"; fail "the $1 build does not warn: $warning"; }
  done
  warned_record "$s" > "$w.record"
  [ "$(wc -l < "$w.record")" -eq 1 ] || fail "no single $1 record for the warned unit"

  build "$1" "$s" "$w.warm" -o "$WORK/out"
  same "$w.cold" "$w.warm" "the warm $1 build prints other diagnostics"
  leaf two
  build "$1" "$s" "$w.edit" -o "$WORK/out"
  same "$w.cold" "$w.edit" "the $1 build after an edit elsewhere prints other diagnostics"
  warned_record "$s" > "$w.record.after"
  same "$w.record" "$w.record.after" "the $1 build after an edit read the warned unit again"

  # Without their objects the kept units are read whole in a second start.
  rm "$s"/*.o
  build "$1" "$s" "$w.lost" -o "$WORK/out"
  same "$w.cold" "$w.lost" "the $1 build that lost its objects prints other diagnostics"
  build "$1" "$s" "$w.again" -o "$WORK/out"
  same "$w.cold" "$w.again" "the $1 build after that start prints other diagnostics"

  build "$1" "$s" "$w.json" --diags-json
  build "$1" "$WORK/empty-$1" "$w.json.cold" --diags-json
  same "$w.json.cold" "$w.json" "--diags-json differs with the $1 unit kept"
}

run c
if "$ROOT/tools/kaic2-native-capable.sh" "$ROOT/stage2/kaic2" > /dev/null 2>&1; then run native; fi

echo "units_warned_warm: OK — a warned unit is kept and its warnings are given again"
