#!/bin/sh
# A debug build's panic prints the stack on both backends, and says how many
# frames it left out; a release build prints the panic alone.
set -u
root="$(cd "$(dirname "$0")/.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT INT TERM
unset KAI_BACKEND KAI_PROFILE

cat > "$work/p.kai" <<'KAI'
fn deep(n: Int): Int =
  if n == 0 { panic("boom") } else { 1 + deep(n - 1) }

fn main(): Unit / Stdout = Stdout.print("#{deep(100)}")
KAI

backends=c
"$root/tools/kaic2-native-capable.sh" "$root/stage2/kaic2" >/dev/null 2>&1 && backends="c native"
symbolizer=""
{ command -v atos || command -v addr2line; } >/dev/null 2>&1 && symbolizer=1

fail=0
for backend in $backends; do
  for profile in debug release; do
    if ! KAI_PROFILE=$profile "$root/bin/kai" build --backend=$backend "$work/p.kai" -o "$work/p" > "$work/log" 2>&1; then
      echo "  FAIL $backend $profile build"; cat "$work/log"; fail=1; continue
    fi
    "$work/p" > "$work/out" 2>&1
    grep -q 'panic: boom' "$work/out" || { echo "  FAIL $backend $profile: no panic"; cat "$work/out"; fail=1; }
    case "$profile" in
      debug)
        [ -n "$symbolizer" ] || continue
        if grep -q 'deep' "$work/out" && grep -q 'more frames not shown' "$work/out"; then
          echo "  ok   $backend debug trace"
        else
          echo "  FAIL $backend debug trace"; cat "$work/out"; fail=1
        fi ;;
      *)
        if grep -q 'stack trace' "$work/out"; then
          echo "  FAIL $backend release prints a trace"; fail=1
        else
          echo "  ok   $backend release"
        fi ;;
    esac
  done
done
[ "$fail" -eq 0 ] && echo "test-panic-trace OK"
exit "$fail"
