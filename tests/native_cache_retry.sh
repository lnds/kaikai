#!/bin/sh
# A native build whose hold fails retries linking only objects it owns:
# trimming the whole cache before the hold, and again before the link, does
# not fail the build.
set -eu
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
KAI="$ROOT/bin/kai"
"$ROOT/tools/kaic2-native-capable.sh" "$ROOT/stage2/kaic2" > /dev/null 2>&1 || {
  echo "native-cache-retry SKIP (kaic2 has no native backend)"
  exit 0
}
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT INT TERM
# The background trim outlives its build and would write in $WORK while it is removed.
export KAI_CACHE_TRIM=0

xdg="$WORK/xdg"
mkdir -p "$WORK/pkg"
printf 'fn main() : Unit / Console = println("retry-ok")\n' > "$WORK/pkg/main.kai"
cd "$WORK/pkg"
trim="find '$xdg/kai' -name '*.o' -delete"
XDG_CACHE_HOME="$xdg" KAI_BACKEND=native \
  "$KAI" build main.kai -o "$WORK/warm" > "$WORK/warm.log" 2>&1 || {
  echo "native-cache-retry FAIL (warm build)"; cat "$WORK/warm.log"; exit 1
}
XDG_CACHE_HOME="$xdg" KAI_BACKEND=native \
  KAI_PREHOLD_HOOK="$trim" KAI_PRELINK_HOOK="$trim" \
  "$KAI" build main.kai -o "$WORK/out" > "$WORK/out.log" 2>&1 || {
  echo "native-cache-retry FAIL (link after retry)"; cat "$WORK/out.log"; exit 1
}
[ "$("$WORK/out")" = "retry-ok" ] || { echo "native-cache-retry FAIL (wrong output)"; exit 1; }
echo "native-cache-retry OK"
