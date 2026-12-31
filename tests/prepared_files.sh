#!/usr/bin/env bash
# The prepared files of an installation (share/kaikai/prepared): a build that
# uses them makes the program a build without them makes, and a set that is
# damaged, swapped or another installation's is never linked.
#
# Usage: tests/prepared_files.sh [<prefix>]
#   <prefix>  an installation with its prepared files, copied before use;
#             without one, this checkout's build is laid out and prepared.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
W="$(cd "$(mktemp -d)" && pwd -P)"
trap 'chmod -R u+w "$W"; rm -rf "$W"' EXIT
fail() { echo "prepared-files FAIL: $*"; exit 1; }

for v in $(env | sed -n 's/^\(KAI[A-Z_]*\)=.*/\1/p') CC CFLAGS CPATH C_INCLUDE_PATH SDKROOT \
  MACOSX_DEPLOYMENT_TARGET DEVELOPER_DIR COMPILER_PATH GCC_EXEC_PREFIX; do unset "$v"; done
export KAI_CACHE_TRIM=0

# lay <prefix>: this checkout's build in the installed layout.
lay() {
  mkdir -p "$1/bin" "$1/libexec/kaikai" "$1/share/kaikai/include"
  cp "$ROOT/bin/kai" "$1/bin/kai"
  cp "$ROOT/stage2/kaic2" "$1/libexec/kaikai/kaic2"
  cp -R "$ROOT/stdlib" "$1/share/kaikai/stdlib"
  cp -R "$ROOT/stage2/runtime.h" "$ROOT/stage2/runtime" "$ROOT/stage0/runtime_llvm.c" "$1/share/kaikai/include/"
  for f in "$ROOT"/stage0/runtime_llvm.bc "$ROOT"/stage0/runtime_llvm.bc.macros "$ROOT"/stage0/runtime_inline.bc; do
    [ ! -f "$f" ] || cp "$f" "$1/share/kaikai/include/"
  done
  cp "$ROOT/VERSION" "$ROOT/EDITION" "$1/share/kaikai/"
  KAI_BACKEND=c "$ROOT/bin/kai" build "$ROOT/tools/kai-pkg/main.kai" -o "$1/libexec/kaikai/kai-pkg" > "$W/kai-pkg.log" 2>&1 || {
    cat "$W/kai-pkg.log"; fail "cannot build kai-pkg"; }
}

P="$W/prefix"
if [ $# -gt 0 ]; then
  cp -R "$1" "$P"
else
  "$ROOT/tools/kaic2-native-capable.sh" "$ROOT/stage2/kaic2" || {
    echo "prepared-files SKIP: kaic2 has no native backend"; exit 0; }
  # Prepared in one place and used in another, as a release is.
  lay "$W/made"
  "$W/made/bin/kai" __prepare > "$W/prepare.log" 2>&1 || { cat "$W/prepare.log"; fail "__prepare failed"; }
  mv "$W/made" "$P"
fi
PREP="$P/share/kaikai/prepared"
[ -f "$PREP/MANIFEST" ] || fail "the installation has no prepared files"

# `cc` logs its arguments, which name the objects a build links.
mkdir "$W/shim"
printf '#!/bin/sh\necho "$*" >> "$CC_LOG"\nexec %s "$@"\n' "$(command -v cc)" > "$W/shim/cc"
chmod +x "$W/shim/cc"
export PATH="$W/shim:$PATH"

mkdir -p "$W/src/pkg"
cat > "$W/src/one.kai" <<'K'
fn main() : Unit / Console = print("sum #{list.foldl([1, 2, 3], 0, (a, b) => a + b)} #{Some(1.5)}")

test "sum" { assert list.length([1, 2]) == 2 }
K
printf 'name = "sample"\nversion = "0.1.0"\n' > "$W/src/pkg/kai.toml"
printf 'pub fn twice(n: Int) : Int = n * 2\n' > "$W/src/pkg/dep.kai"
cat > "$W/src/pkg/main.kai" <<'K'
import dep

fn main() : Unit / Console = print("twice #{dep.twice(21)}")
K

# build <run> <source> <flags...>: builds with the prefix $P and the cache of
# <run> into $W/<run>/out; its cc calls go to $W/<run>/cc, its messages to $W/<run>/err.
build() {
  local run="$W/$1" src="$W/src/$2"
  shift 2
  mkdir -p "$run"
  : > "$run/cc"
  CC_LOG="$run/cc" XDG_CACHE_HOME="${CACHE:-$run/xdg}" KAI_BIN_MEMO=0 KAI_CORE_CACHE_STATS=1 KAI_PASS_CLOCK=1 \
    "$P/bin/kai" build "$src" -o "$run/out" "$@" > "$run/err" 2>&1 || {
    cat "$run/err"; fail "the build of $src failed ($run)"; }
}
# all <command...> \; ...: the commands at once; fails when one does.
all() {
  local pids=() cmd=() p
  for p in "$@"; do
    if [ "$p" = ";" ]; then "${cmd[@]}" & pids+=($!); cmd=(); else cmd+=("$p"); fi
  done
  for p in "${pids[@]}"; do wait "$p" || exit 1; done
}
prints() { [ "$("$W/$1/out")" = "$2" ] || fail "$1 printed '$("$W/$1/out")', not '$2'"; }
linked() { grep -q "$P/share/kaikai/prepared/$2" "$W/$1/cc"; }
# The runtime objects a build made in its own cache.
made() { find "$1" -name '*.o' -path '*/runtime/*' 2> /dev/null | grep .; }
# The unit objects in that cache are as many as the program has units of its own.
units_made() {
  local n
  n="$(find "$W/$1" -name '*.o' -path '*/units/*' ! -path '*/runtime/*' 2> /dev/null | wc -l | tr -d ' ')"
  [ "$n" -eq "$2" ] || fail "$1 compiled $n units, not $2"
}

used() {
  build "$@"
  linked "$1" runtime- || fail "$1 did not link the prepared runtime object"
  if made "$W/$1/xdg"; then fail "$1 made an object the set holds"; fi
  if grep "core-parse-cache: miss" "$W/$1/err"; then fail "$1 parsed the core"; fi
}
same() { cmp "$W/$1/out" "$W/$2/out" || fail "$1 and $2 are different programs"; }

# The best of three builds with an empty cache, and of three that follow one.
seconds() { local TIMEFORMAT=%R; { time "$@" > /dev/null 2>&1; } 2>&1; }
empty_cache() {
  rm -rf "$W/timed"
  timed "$1"
}
timed() {
  printf 'fn main() : Unit / Console = print("%s")\n' "$1" > "$W/src/timed.kai"
  CC_LOG=/dev/null XDG_CACHE_HOME="$W/timed" "$P/bin/kai" build "$W/src/timed.kai" -o "$W/timed.out"
}
first="$(for i in 1 2 3; do seconds empty_cache "first $i"; done | sort -n | head -n 1)"
later="$(for i in 1 2 3; do seconds timed "later $i"; done | sort -n | head -n 1)"
echo "prepared-files: a one-line program builds in $first s with an empty cache, $later s after that"

# Another version: its core and its runtime differ, so its files do too.
Q="$W/other"
mkdir "$Q"
cp -R "$P/bin" "$P/libexec" "$P/share" "$Q/"
rm -rf "$Q/share/kaikai/prepared"
printf '\npub fn other_version(n: Int) : Int = n * 7 + 1\n' >> "$Q/share/kaikai/stdlib/core/list.kai"
printf '\nint kai_other_version(void) { return 7; }\n' >> "$Q/share/kaikai/include/runtime_llvm.c"
CC_LOG=/dev/null "$Q/bin/kai" __prepare > "$W/other.log" 2>&1 &
other=$!

all used with-default one.kai \; used with-debug one.kai --debug \; used with-release one.kai --release \; \
  used with-c one.kai --backend=c \; used with-package pkg/main.kai \;
# The core object is the largest: a unit of the set stands for it below.
OURS="$(cd "$PREP" && ls -S ./*.o | grep -v runtime- | while read -r o; do
  if linked with-default "$(basename "$o")"; then basename "$o"; break; fi; done)"
[ -n "$OURS" ] || fail "a default build did not link the prepared core object"
# A debug build has a runtime object of its own: the default build's stands for both below.
RT="$(cd "$PREP" && for o in runtime-*.o; do if linked with-default "$o"; then echo "$o"; break; fi; done)"
[ -n "$RT" ] || fail "a default build did not link a prepared runtime object"
# Its own module and what joins the program; the package has one module more.
units_made with-default 2
units_made with-c 2
units_made with-release 2
units_made with-package 3
# A clean unit of the set that lacks what its record names sends kaic2 round again.
for n in with-default with-debug with-release with-c with-package; do
  [ "$(grep -c '^pass-clock mono ' "$W/$n/err")" -eq 1 ] || fail "$n ran the front end more than once"
done
for verb in run test; do
  XDG_CACHE_HOME="$W/$verb" CC_LOG=/dev/null "$P/bin/kai" "$verb" "$W/src/one.kai" > "$W/$verb.out" 2>&1 || {
    cat "$W/$verb.out"; fail "kai $verb failed"; }
  if made "$W/$verb"; then fail "kai $verb made an object the set holds"; fi
  units_made "$verb" 2
done
mv "$PREP" "$W/set"
all build without-default one.kai \; build without-debug one.kai --debug \; build without-package pkg/main.kai \;
# Debug info names the scratch directory of its build, and the Mach-O linker
# folds it into the UUID and the signature: compare a debug program without them.
for n in with-debug without-debug; do
  [ "$("$W/$n/out")" = "sum 6 Some(1.5)" ] || fail "$n printed the wrong line"
  strip -S "$W/$n/out"
  if [ "$(uname -s)" = Darwin ]; then
    { nm -n "$W/$n/out"; otool -X -t "$W/$n/out"; otool -X -s __TEXT __const "$W/$n/out"; } > "$W/$n/code"
    mv "$W/$n/code" "$W/$n/out"
  fi
done
all build without-release one.kai --release \; build without-c one.kai --backend=c \;
made "$W/without-default/xdg" > /dev/null || fail "a build without the set made no object of its own"
for n in default debug release c package; do same "with-$n" "without-$n"; done
for n in default release c; do prints "with-$n" "sum 6 Some(1.5)"; done
prints with-package "twice 42"
echo "prepared-files: the same programs with the set and without it"

# Damage and swaps. The builds share a cache that holds what a build makes for
# itself, so refusing the set costs no compile.
wait "$other" || { cat "$W/other.log"; fail "__prepare failed on the other version"; }
OTHER="$Q/share/kaikai/prepared"
THEIRS="$(cd "$OTHER" && ls -S ./*.o | grep -v runtime- | while read -r o; do
  if [ -f "$o.sum" ] && [ ! -f "$W/set/$o" ]; then basename "$o"; break; fi; done)"
[ -n "$THEIRS" ] || fail "the other version has the same core objects"

# refused <case> <command...>: a prefix whose set the command breaks, run in
# that set's directory, links no file of it and builds the same program.
refused() {
  local run="case-$1" base="$P" what="$1" e
  shift
  P="$W/$run.prefix"
  mkdir -p "$P/bin" "$P/share/kaikai"
  cp "$base/bin/kai" "$P/bin/kai"
  ln -s "$base/libexec" "$P/libexec"
  for e in "$base"/share/kaikai/*; do ln -s "$e" "$P/share/kaikai/"; done
  cp -R "$W/set" "$P/share/kaikai/prepared"
  (cd "$P/share/kaikai/prepared" && "$@") || fail "$what: cannot break the set"
  if diff -r "$W/set" "$P/share/kaikai/prepared" > /dev/null; then fail "$what: the set is whole"; fi
  CACHE="$W/without-default/xdg" build "$run" one.kai
  if linked "$run" ""; then fail "$what: the build linked a file of the set"; fi
  same "$run" without-default
}
flip() {
  local at=$(($(wc -c < "$1") / 2)) b
  b="$(dd if="$1" bs=1 skip="$at" count=1 2> /dev/null | od -An -tu1 | tr -d ' ')"
  printf "\\$(printf %o $((b ^ 1)))" | dd of="$1" bs=1 seek="$at" conv=notrunc 2> /dev/null
}
cut_manifest() { sed '$d' "$W/set/MANIFEST" > MANIFEST; }
swap_core() { cp "$OTHER/$THEIRS" "$OURS"; cp "$OTHER/$THEIRS.sum" "$OURS.sum"; }
<<<<<<< HEAD
swap_runtime() {
  local theirs=("$OTHER"/runtime-*.o) f
  for f in runtime-*.o; do cp "${theirs[0]}" "$f"; done
}
=======
swap_runtime() { cp "$(ls "$OTHER"/runtime-*.o | head -n 1)" "$RT"; }
>>>>>>> origin/main
swap_all() { rm -f ./*; cp "$OTHER"/* .; }

refused_each() { local f; for f in "$@"; do refused "damaged-$f" flip "$f"; done; }
# The manifest seals every file in one way, so one of each kind stands for it.
(cd "$W/set" && ls | grep -v '^MANIFEST$') > "$W/files"
sed '1d;$d' "$W/set/MANIFEST" | cut -d' ' -f2 | sort | cmp - <(sort "$W/files") || fail "the manifest does not name every file"
<<<<<<< HEAD
names=(MANIFEST "$OURS" "$OURS.sum" "$(grep -m 1 '^runtime-' "$W/files")")
=======
names=(MANIFEST "$OURS" "$OURS.sum" "$RT")
>>>>>>> origin/main
for e in '^core-.*[.]kab$' '[.]unit$' '[.]front$' '[.]o$'; do
  names+=("$(grep "$e" "$W/files" | grep -vxF -e "$OURS" | grep -v '^runtime-' | tail -n 1)")
done
n=${#names[@]}; q=$(((n + 3) / 4))
all refused_each "${names[@]:0:q}" \; refused_each "${names[@]:q:q}" \; \
  refused_each "${names[@]:2*q:q}" \; refused_each "${names[@]:3*q}" \;
all refused empty-manifest cp /dev/null MANIFEST \; refused cut-manifest cut_manifest \; \
<<<<<<< HEAD
  refused no-runtime sh -c 'rm runtime-*.o' \; refused unnamed-file touch core-0000000000000000.kab \;
=======
  refused no-runtime rm "$RT" \; refused unnamed-file touch core-0000000000000000.kab \;
>>>>>>> origin/main
all refused swapped-core swap_core \; refused swapped-runtime swap_runtime \; \
  refused swapped-manifest cp "$OTHER/MANIFEST" MANIFEST \; refused swapped-set swap_all \;
[ "$(ls -d "$W"/case-*.prefix | wc -l)" -eq $((n + 8)) ] || fail "not every case ran"
echo "prepared-files: a damaged or swapped set is never linked"

# A set belongs to one compiler.
cp -R "$W/set" "$PREP"
mv "$P/libexec/kaikai/kaic2" "$W/kaic2"
printf '#!/bin/sh\nexec %s "$@"\n' "$W/kaic2" > "$P/libexec/kaikai/kaic2"
chmod +x "$P/libexec/kaikai/kaic2"
build another-kaic2 one.kai
if linked another-kaic2 ""; then fail "another compiler linked the set"; fi
mv "$W/kaic2" "$P/libexec/kaikai/kaic2"

# Another C compiler, other flags or other headers get a runtime object of
# their own; a cache that cannot be written still gets the set.
own_runtime() {
  build "$@"
  if linked "$1" runtime-; then fail "$1 linked the prepared runtime object"; fi
}
other_cc() { export CC="$W/shim/cc"; own_runtime other-cc one.kai; }
other_flags() { export CFLAGS="-std=c99 -O1 -DKAI_UNUSED_HERE"; own_runtime other-flags one.kai --backend=c; }
other_headers() { export CPATH="$W"; own_runtime other-headers one.kai; }
no_cache() { export CACHE=/dev/null/none; used no-cache one.kai; }
all other_cc \; other_flags \; other_headers \; no_cache \;

# Copied elsewhere, with other times, by a user who cannot write there.
cp -R "$P" "$W/moved"
P="$W/moved"
find "$P" -exec touch -t 202001010000 {} +
chmod -R a-w "$P"
used read-only one.kai
same read-only without-default
echo "prepared-files OK"
