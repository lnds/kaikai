#!/bin/sh
# Pointer-mediated FFI values (examples/ffi_memory): every fixture linked
# with the directory's C shim, under ASAN+UBSan on the C backend or built on
# the native one.
#
#   test-ffi-memory.sh <asan|native> [fixture.kai ...]   (default: all)
#
# Run from stage2/. A fixture listed in TRAPS must fail, print its golden
# up to the trap and report the named message; every other one runs clean.
# Environment: KAIC2 CC LDLIBS_M.

set -eu

mode=${1:?usage: test-ffi-memory.sh <asan|native>}
shift
dir=../examples/ffi_memory
[ $# -gt 0 ] || set -- "$dir"/*.kai
label="ffi-memory ($mode)"

TRAPS="null_string_return=FFI~\`fm_name\`:~C~returned~NULL
null_string_field=FFI~\`fm_nameless_sig\`:~C~returned~NULL
null_out=FFI~\`fm_no_out\`:~C~returned~NULL
null_export_param=FFI~\`kai_fm_greet\`:~C~returned~NULL
fixed_array_length=FFI~\`fm_oid_sum\`:~a~[U8;~4]~field~holds~2~bytes
copy_bytes_null=FFI~\`copy_bytes\`:~NULL~buffer
short_out_struct=FFI~\`fm_wide_fill\`:~C~wrote~past~the~end~of~\`Narrow\`~(declared~16~bytes)~in~an~\`out\`~slot
short_cptr_arg=FFI~\`fm_wide_fill_arg\`:~C~wrote~past~the~end~of~\`Narrow\`~(declared~16~bytes)~in~a~\`CPtr\`~argument
short_cptr_field=FFI~\`fm_wide_fill_nested\`:~C~wrote~past~the~end~of~\`Narrow\`~(declared~16~bytes)~in~a~\`CPtr\`~argument
short_out_scalar=FFI~\`fm_int64\`:~C~wrote~past~the~end~of~an~\`out\`~slot~(declared~4~bytes)"

trap_message() {
  printf '%s\n' "$TRAPS" | sed -n "s/^$1=//p" | tr '~' ' '
}

# `build <fixture> <out>`: the shims are those of the fixture's `.env`.
build() {
  shims=$(../tools/fixture-meta.sh CFLAGS "examples/ffi_memory/$(basename "$1")")
  if [ "$mode" = native ]; then
    CFLAGS="$shims" KAI_BACKEND=native ../bin/kai build "$1" -o "$2"
  else
    # shellcheck disable=SC2086
    $KAIC2 --path ../stdlib "$1" > "$2.c" &&
      $CC -std=c99 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer \
        -Wno-unused-function -Wno-unused-variable \
        -I ../stage2 -I ../stage0 "$2.c" $shims -o "$2" $LDLIBS_M
  fi
}

n=0
for src in "$@"; do
  name=$(basename "$src" .kai)
  b="build/ffi-memory-$mode-$name"
  build "$src" "$b" 2> "$b.err" || { echo "$label BUILD FAIL $name"; cat "$b.err"; exit 1; }
  rc=0
  ASAN_OPTIONS=abort_on_error=0:halt_on_error=1:detect_leaks=0 \
    UBSAN_OPTIONS=halt_on_error=1 "./$b" > "$b.out" 2> "$b.rc" || rc=$?
  if grep -qE 'AddressSanitizer|UndefinedBehaviorSanitizer|runtime error:' "$b.rc"; then
    echo "$label SANITIZER $name"; cat "$b.rc"; exit 1
  fi
  want=$(trap_message "$name")
  if [ -n "$want" ]; then
    [ "$rc" -ne 0 ] || { echo "$label FAIL $name (did not trap)"; exit 1; }
    grep -qF -- "$want" "$b.rc" || { echo "$label FAIL $name (want '$want')"; cat "$b.rc"; exit 1; }
  else
    [ "$rc" -eq 0 ] || { echo "$label RUN FAIL $name (exit $rc)"; cat "$b.rc"; exit 1; }
  fi
  diff -q "$dir/$name.out.expected" "$b.out" > /dev/null ||
    { echo "$label DIFF $name"; diff "$dir/$name.out.expected" "$b.out"; exit 1; }
  n=$((n + 1))
done
echo "$label OK ($n fixtures)"
