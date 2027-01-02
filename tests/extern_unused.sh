#!/bin/sh
# An `extern "C"` declaration nothing calls: the C and native backends agree on
# it in every profile, whether or not the symbol exists.
set -u
root="$(cd "$(dirname "$0")/.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT INT TERM
unset KAI_BACKEND KAI_PROFILE
printf 'extern "C" fn no_such_symbol(x: Int): Int / Ffi\n\nfn main(): Unit / Stdout = Stdout.print("ok")\n' > "$work/m.kai"

if ! "$root/tools/kaic2-native-capable.sh" "$root/stage2/kaic2" > /dev/null 2>&1; then
  echo "test-extern-unused SKIP (C-only build; native backend not compiled)"
  exit 0
fi

fail=0
for profile in debug release; do
  for backend in c native; do
    if KAI_PROFILE=$profile "$root/bin/kai" build --backend=$backend "$work/m.kai" -o "$work/m" > "$work/$backend.log" 2>&1; then
      eval "got_$backend=links"
    else
      eval "got_$backend=fails"
    fi
  done
  if [ "$got_c" = "$got_native" ]; then
    echo "  ok   $profile: both backends agree ($got_c)"
  else
    echo "  FAIL $profile: c $got_c, native $got_native"; cat "$work/c.log" "$work/native.log"; fail=1
  fi
done
[ "$fail" -eq 0 ] && echo "test-extern-unused OK"
exit "$fail"
