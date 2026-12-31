#!/bin/sh
# A release link uses the cached objects the build already holds: trimming every
# one of them between the emit and the link does not fail the build, and the
# build leaves no hold dir behind. The linker is given files, never /dev/fd
# names.
set -eu
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
KAI="$ROOT/bin/kai"
"$ROOT/tools/kaic2-native-capable.sh" "$ROOT/stage2/kaic2" > /dev/null 2>&1 || {
  echo "native-cache-hold SKIP (kaic2 has no native backend)"
  exit 0
}
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT INT TERM
# The background trim outlives its build and would write in $WORK while it is removed.
export KAI_CACHE_TRIM=0

# A cc that records the arguments of each link it runs.
cat > "$WORK/cc" <<EOF
#!/bin/sh
case " \$* " in *" -o $WORK/out "*) printf '%s\n' "\$@" >> "$WORK/link.args" ;; esac
exec ${CC:-cc} "\$@"
EOF
chmod +x "$WORK/cc"
export CC="$WORK/cc"

xdg="$WORK/xdg"
mkdir -p "$WORK/pkg"
printf 'fn main() : Unit / Console = println("hold-ok")\n' > "$WORK/pkg/main.kai"
cd "$WORK/pkg"
XDG_CACHE_HOME="$xdg" KAI_BACKEND=native \
  "$KAI" build --release main.kai -o "$WORK/warm" > "$WORK/warm.log" 2>&1 || {
  echo "native-cache-hold FAIL (warm build)"; cat "$WORK/warm.log"; exit 1
}
[ -n "$(find "$xdg/kai/units" -name '*.o')" ] || { echo "native-cache-hold FAIL (no cached object)"; exit 1; }
XDG_CACHE_HOME="$xdg" KAI_BACKEND=native \
  KAI_PRELINK_HOOK="find '$xdg/kai/units' -name '*.o' -delete" \
  "$KAI" build --release main.kai -o "$WORK/out" > "$WORK/out.log" 2>&1 || {
  echo "native-cache-hold FAIL (link after trim)"; cat "$WORK/out.log"; exit 1
}
grep -q "^$xdg/kai/holds/hold\..*\.o$" "$WORK/link.args" || { echo "native-cache-hold FAIL (no held object in the link)"; exit 1; }
if grep '^/dev/fd/' "$WORK/link.args"; then echo "native-cache-hold FAIL (a link input named by descriptor)"; exit 1; fi
rm "$WORK/link.args"
[ "$("$WORK/out")" = "hold-ok" ] || { echo "native-cache-hold FAIL (wrong output)"; exit 1; }
[ -z "$(find "$xdg/kai/holds" -mindepth 1 2> /dev/null)" ] || { echo "native-cache-hold FAIL (hold dir left behind)"; exit 1; }
echo "native-cache-hold OK"
