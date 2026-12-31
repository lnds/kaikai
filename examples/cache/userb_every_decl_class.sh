#!/bin/sh
# A module holding each class of declaration must build the same from its
# stored form as from its source: the C of a warm build equals the C of a
# build without the cache. A body that differs from its signature (requires,
# constant initialiser, impl method, default clause) is what a stored module
# holds twice, so each of those is here.

set -eu

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
KAIC2="$ROOT/stage2/kaic2"
EDITION_FLAG="--edition $(cat "$ROOT/EDITION")"
PROJ="$(mktemp -d)"
trap 'rm -rf "$PROJ"' EXIT INT TERM

cat > "$PROJ/shapes.kai" <<'KAI'
#[doc("A shape.")]
pub type Shape = Circle(Int) | Square(Int)

pub type Box = { wide: Int, high: Int }

pub type Sizes = [Int]

#[derive(Show)]
pub type Tag = { name: String }

pub const SCALE: Int = 3

pub const TABLE: [Int] = [1, 2, 3]

pub unit metre

pub protocol Sized {
  size(self: Self) : Int
}

impl Sized for Box {
  fn size(self: Box) : Int = self.wide * self.high
}

pub effect Log {
  note(msg: String) : Unit
  default {
    note(msg, resume) -> resume(print(msg))
  }
}

pub fn area(s: Shape) : Int = match s {
  Circle(r) -> r * r * SCALE
  Square(w) -> w * w
}

pub fn twice[t](x: t, f: (t) -> t) : t = f(f(x))

pub fn half(n: Int) : Int
  requires n >= 0
= n / 2

pub fn noted(n: Int) : Int / Log {
  Log.note("noted #{int_to_string(n)}")
  n
}

fn hidden(x: Int) : Int = x + foldl(TABLE, 0, (a, b) => a + b)

pub fn use_hidden(x: Int) : Int = hidden(x)

pub fn box() : Box = Box { wide: 2, high: 5 }

pub fn tag() : Tag = Tag { name: "a" }

test "area of a square" {
  assert area(Square(2)) == 4
}
KAI

cat > "$PROJ/main.kai" <<'KAI'
import shapes

fn main() : Unit / Console {
  let b = shapes.box()
  let t = shapes.tag()
  print(int_to_string(shapes.area(shapes.Circle(2))))
  print(int_to_string(size(b)))
  print(show(t))
  print(int_to_string(shapes.twice(3, (n) => n * 2)))
  print(int_to_string(shapes.half(shapes.noted(8))))
  print(int_to_string(shapes.use_hidden(shapes.SCALE)))
}
KAI

mkdir -p "$PROJ/.kai-cache"
build() {
  out="$1"
  shift
  if ! "$KAIC2" $EDITION_FLAG "$@" --path "$PROJ" "$PROJ/main.kai" > "$out" 2> "$PROJ/err"; then
    echo "userb_every_decl_class FAIL — build error"
    cat "$PROJ/err"
    exit 1
  fi
}

build "$PROJ/oracle.c"
build "$PROJ/cold.c" --user-cache --user-cache-dir "$PROJ/.kai-cache"
build "$PROJ/warm.c" --user-cache --user-cache-dir "$PROJ/.kai-cache"

for run in cold warm; do
  if ! cmp -s "$PROJ/$run.c" "$PROJ/oracle.c"; then
    echo "userb_every_decl_class FAIL — $run C differs from the build without a cache"
    diff "$PROJ/oracle.c" "$PROJ/$run.c" | head -20
    exit 1
  fi
done

n="$(ls "$PROJ/.kai-cache/"*.kab 2>/dev/null | wc -l | tr -d ' ')"
if [ "$n" = "0" ]; then
  echo "userb_every_decl_class FAIL — nothing stored"
  exit 1
fi

echo "userb_every_decl_class OK — cold == warm == uncached, $n module(s) stored"
