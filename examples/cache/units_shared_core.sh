#!/bin/sh
# The units of a program do not depend on what else was built.
#
# 1. Two unrelated programs, each built in an empty store of its own, leave
#    byte-equal objects for the units they share.
# 2. After the first program, building the second one in the same store
#    compiles only units the first does not have, and the number of threads
#    changes no object.
# 3. A store that cannot be written serves what it holds and gains nothing:
#    a program with units it lacks still builds and matches its golden.

set -eu
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
KAI="$ROOT/bin/kai"
A="$ROOT/examples/effects/handler_wide_frames"
B="$ROOT/examples/stdlib/core_hit_mono"
WORK="$(mktemp -d)"
trap 'chmod -R u+w "$WORK"; rm -rf "$WORK"' EXIT INT TERM

fail() { echo "units_shared_core: FAIL — $1"; exit 1; }

"$ROOT/tools/kaic2-native-capable.sh" "$ROOT/stage2/kaic2" > /dev/null 2>&1 || {
  echo "units_shared_core: SKIP — native backend unavailable"; exit 0; }

# $1: store, $2: program, $3: output prefix
build() {
  KAI_BIN_MEMO=0 KAI_UNITS_CACHE_DIR="$1" KAI_BACKEND=native "$KAI" build "$2.kai" -o "$3" > "$3.log" 2>&1 \
    || { cat "$3.log"; fail "the build of $(basename "$2") failed"; }
  "$3" > "$3.out" 2>&1 || true
  cmp -s "$2.out.expected" "$3.out" || {
    diff "$2.out.expected" "$3.out" | head -20; fail "$(basename "$2") diverges from its golden"; }
}
objects() { (cd "$1" && ls ./*.o); }

mkdir "$WORK/a" "$WORK/b" "$WORK/ro"
build "$WORK/a" "$A" "$WORK/a-cold"
build "$WORK/b" "$B" "$WORK/b-cold"
objects "$WORK/a" > "$WORK/a.list"
objects "$WORK/b" > "$WORK/b.list"
comm -12 "$WORK/a.list" "$WORK/b.list" > "$WORK/shared.list"
[ -s "$WORK/shared.list" ] || fail "the two programs share no object"
while read -r o; do
  cmp "$WORK/a/$o" "$WORK/b/$o" || fail "$o depends on the program"
done < "$WORK/shared.list"

cp -R "$WORK/a/." "$WORK/ro/"
build "$WORK/a" "$B" "$WORK/b-after-a"
objects "$WORK/a" > "$WORK/both.list"
sort -u "$WORK/a.list" "$WORK/b.list" | cmp -s - "$WORK/both.list" || fail "building B after A made other objects than building it alone"
for n in 1 2 16; do
  mkdir "$WORK/jobs$n"
  KAI_NATIVE_JOBS=$n KAI_JOBS=$n build "$WORK/jobs$n" "$A" "$WORK/a-jobs$n"
  objects "$WORK/jobs$n" | cmp -s - "$WORK/a.list" || fail "$n threads make other objects"
  while read -r o; do cmp "$WORK/a/$o" "$WORK/jobs$n/$o" || fail "$o differs with $n threads"; done < "$WORK/a.list"
done

(cd "$WORK/ro" && find . -type f | sort) > "$WORK/ro.before"
chmod -R a-w "$WORK/ro"
build "$WORK/ro" "$A" "$WORK/a-read-only"
build "$WORK/ro" "$B" "$WORK/b-read-only"
(cd "$WORK/ro" && find . -type f | sort) | cmp -s - "$WORK/ro.before" || fail "a read-only store gained a file"
echo "units_shared_core: OK — $(wc -l < "$WORK/shared.list" | tr -d ' ') shared objects do not depend on the program or the threads"
