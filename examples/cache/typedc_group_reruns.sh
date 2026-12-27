#!/bin/sh
# What an edit makes the typer run again, group by group.
#
# `--core-cache-stats` lists the groups a build typed. After each edit
# below the list names exactly the groups whose text changed or that read
# something that did, and the emitted C equals a build without the cache. A
# first build of another target types its own groups and none of a module both reach.

set -eu

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
KAIC2="$ROOT/stage2/kaic2"
EDITION_FLAG="--edition $(cat "$ROOT/EDITION")"
PROJ="$(mktemp -d)"
trap 'rm -rf "$PROJ"' EXIT INT TERM
mkdir -p "$PROJ/cache"

fail() { echo "typedc_group_reruns: FAIL — $1"; exit 1; }

cat > "$PROJ/shape.kai" <<'SRC'
pub type Size = Int
pub type Out = Stdout
pub type Box = { w: Int, h: Int }
pub type Tag = { name: String }
pub protocol Area { area(self: Self) : Int }
impl Area for Box { fn area(self: Box) : Int = self.w * self.h }
pub fn box(w: Int, h: Int) : Box = Box { w: w, h: h }
pub fn tag(s: String) : Tag = Tag { name: s }
fn helper(n: Int) : Int = n + 1
pub fn grow(b: Box) : Box = box(helper(b.w), helper(b.h))
pub fn loud(n: Int) : Unit / Out = Stdout.print(int_to_string(n))
SRC
cat > "$PROJ/client.kai" <<'SRC'
import shape
pub fn wide(n: Int) : Int = area(shape.grow(shape.box(n, 2)))
pub fn named(s: String) : String = shape.tag(s).name
pub fn sized(n: shape.Size) : Int = n * 2
pub fn say(n: Int) : Unit / shape.Out = shape.loud(n)
pub fn alone(n: Int) : Int = {
  var t := n
  t := t + 1
  t
}
SRC
cat > "$PROJ/main.kai" <<'SRC'
import client
fn main() : Unit / Stdout = {
  client.say(client.wide(3) + client.sized(2) + client.alone(1))
  Stdout.print(client.named("x"))
}
SRC

build() { # out, flags...
  out="$1"; shift
  "$KAIC2" $EDITION_FLAG --path "$PROJ" --path "$ROOT/stdlib" "$@" "$PROJ/${TARGET:-main}.kai" \
    > "$PROJ/$out" 2> "$PROJ/err" || { cat "$PROJ/err"; fail "the program does not build"; }
}

# $1: the edit's name; $2: the groups it reaches, one `module: names` per line.
expect() {
  build inc.c --core-cache-stats --user-cache --user-cache-dir "$PROJ/cache"
  sed -n 's/^kaic2: typed-cut: ran //p' "$PROJ/err" | grep -v '^on demand' > "$PROJ/ran" || true
  build clean.c
  cmp -s "$PROJ/inc.c" "$PROJ/clean.c" || fail "$1: the C differs from a clean build"
  printf '%s' "$2" > "$PROJ/want"
  cmp -s "$PROJ/want" "$PROJ/ran" || { diff "$PROJ/want" "$PROJ/ran" || true; fail "$1: another set of groups ran"; }
}

insert() { # file, line, text
  awk -v n="$2" -v t="$3" 'NR == n { print t } { print }' "$PROJ/$1" > "$PROJ/tmp"
  mv "$PROJ/tmp" "$PROJ/$1"
}
edit() { sed "$2" "$PROJ/$1" > "$PROJ/tmp"; mv "$PROJ/tmp" "$PROJ/$1"; }

build first.c --user-cache --user-cache-dir "$PROJ/cache"
expect "no edit" ""

edit shape.kai 's/= n + 1$/= n + 2/'
expect "a body" "shape: helper
"

insert shape.kai 1 "pub fn extra(n: Int) : Int = n"
expect "a declaration added above the rest" "shape: extra
"

insert client.kai 2 ""
expect "a blank line" ""

edit shape.kai 's/^pub fn tag(s: String) : Tag/pub fn tag(s: String) : Tag \/ Mutable/'
edit client.kai 's/^pub fn named(s: String) : String/pub fn named(s: String) : String \/ Mutable/'
edit main.kai 's/: Unit \/ Stdout/: Unit \/ Stdout + Mutable/'
expect "a signature" "shape: tag
client: named
main: main
"

edit shape.kai 's/^pub type Tag = .*/pub type Tag = { name: String, n: Int }/; s/Tag { name: s }/Tag { name: s, n: 0 }/'
expect "a type" "shape: tag
client: named
"

edit shape.kai 's/^pub type Size = Int/pub type Size = Real/'
edit client.kai 's/= n \* 2$/= real_to_int(n)/'
edit main.kai 's/client.sized(2)/client.sized(2.0)/'
expect "a type alias" "client: sized
main: main
"

edit shape.kai 's/^pub type Out = Stdout/pub type Out = Stdout + Stderr/'
edit main.kai 's/Stdout + Mutable/Stdout + Mutable + Stderr/'
expect "an effect alias" "shape: loud
client: say
main: main
"

cat > "$PROJ/other.kai" <<'SRC'
import client
pub type Extra = { n: Int }
fn main() : Unit / Stdout = Stdout.print(int_to_string(client.alone(Extra { n: 2 }.n)))
SRC
TARGET=other
expect "another target over the same modules" "other: main
"

echo "typedc_group_reruns: OK — each edit typed the groups it reaches and no other, whichever the target"
