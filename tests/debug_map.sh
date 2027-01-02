#!/bin/sh
# On macOS a debug build writes no dSYM: the executable names the cached
# objects, a panic resolves through them, and the cache trim keeps them while
# the executable is there.
set -eu
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
KAI="$ROOT/bin/kai"
[ "$(uname -s)" = Darwin ] || { echo "debug-map SKIP (not Mach-O)"; exit 0; }
"$ROOT/tools/kaic2-native-capable.sh" "$ROOT/stage2/kaic2" > /dev/null 2>&1 || {
  echo "debug-map SKIP (kaic2 has no native backend)"
  exit 0
}
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT INT TERM
export XDG_CACHE_HOME="$WORK/xdg" KAI_BACKEND=native KAI_CACHE_TRIM=0
fail() { echo "debug-map FAIL ($1)"; exit 1; }
traces() { "$WORK/out" 2>&1 | grep -q "main\.kai:1" || fail "$1"; }

printf 'fn main() : Unit / Console = panic("boom")\n' > "$WORK/main.kai"
"$KAI" build --debug "$WORK/main.kai" -o "$WORK/out" > "$WORK/log" 2>&1 || { cat "$WORK/log"; fail "build"; }
[ ! -e "$WORK/out.dSYM" ] || fail "a dSYM was written"
traces "no line in the trace"
"$KAI" run --debug "$WORK/main.kai" 2>&1 | grep -q "main\.kai:1" || fail "no line under kai run"

# The same build again is served from the binary memo.
rm -rf "$XDG_CACHE_HOME/kai/debug-outputs"
"$KAI" build --debug "$WORK/main.kai" -o "$WORK/out" > "$WORK/log" 2>&1 || fail "memo build"
[ -n "$(ls "$XDG_CACHE_HOME/kai/debug-outputs")" ] || fail "no record after a memo hit"

# Objects a trim would take by age stay while their executable is there.
find "$XDG_CACHE_HOME/kai" -name '*.o' -exec touch -t 202001010000 {} +
printf 'fn main() : Unit / Console = println("other")\n' > "$WORK/other.kai"
rm -f "$XDG_CACHE_HOME/kai/trim-stamp"
KAI_CACHE_TRIM=1 KAI_CACHE_TRIM_DAYS=1 "$KAI" build "$WORK/other.kai" -o "$WORK/other" > "$WORK/log" 2>&1 || fail "trimming build"
perl -MFcntl=:flock -e 'open(my $f, ">>", $ARGV[0]) or die "$!\n"; flock($f, LOCK_EX) or die "$!\n"' "$XDG_CACHE_HOME/kai/trim-lock"
traces "the trim took an object the executable names"

# With an object gone, the memo entry is not used and the build makes it again.
find "$XDG_CACHE_HOME/kai/units" -name '*.o' -delete
"$KAI" build --debug "$WORK/main.kai" -o "$WORK/out" > "$WORK/log" 2>&1 || fail "rebuild"
traces "no line after the objects were removed"
echo "debug-map OK"
