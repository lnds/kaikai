#!/bin/sh
# Extern structs checked against the C type they name (examples/ffi_layout),
# built through `kai`, which runs the layout check, on one backend.
#
#   test-ffi-layout.sh <c|native>
#
# Run from stage2/. A fixture with `.err.expected` must fail to build and
# print every line of it; any other one builds with `layout_shim.c`, runs,
# and its stdout is diffed against `.out.expected`. Then a program with no C
# source of its own builds again after its header, in an include dir of its
# own, stops matching: the build memo must not restore the binary the old
# header checked.

set -eu

backend=${1:?usage: test-ffi-layout.sh <c|native>}
dir=../examples/ffi_layout
label="ffi-layout ($backend)"

n=0
for src in "$dir"/*.kai; do
  name=$(basename "$src" .kai)
  b="build/ffi-layout-$backend-$name"
  rc=0
  CFLAGS="-I $dir $dir/layout_shim.c" KAI_BACKEND=$backend \
    ../bin/kai build "$src" -o "$b" > /dev/null 2> "$b.err" || rc=$?
  if [ -f "$dir/$name.err.expected" ]; then
    [ "$rc" -ne 0 ] || { echo "$label FAIL $name (expected a build error)"; exit 1; }
    while IFS= read -r line || [ -n "$line" ]; do
      grep -qF -- "$line" "$b.err" \
        || { echo "$label FAIL $name (missing diagnostic: $line)"; cat "$b.err"; exit 1; }
    done < "$dir/$name.err.expected"
  else
    [ "$rc" -eq 0 ] || { echo "$label BUILD FAIL $name"; cat "$b.err"; exit 1; }
    "./$b" > "$b.out" || { echo "$label RUN FAIL $name"; exit 1; }
    diff -q "$dir/$name.out.expected" "$b.out" > /dev/null \
      || { echo "$label DIFF $name"; diff "$dir/$name.out.expected" "$b.out"; exit 1; }
  fi
  n=$((n + 1))
done
w="build/ffi-layout-$backend-edited"
rm -rf "$w" && mkdir -p "$w/inc"
cp "$dir/layout.h" "$w/inc/"
printf '%s\n' 'extern "C"("struct pair", "layout.h") type Pair = { a: I32, b: I32 }' '' \
  'fn main() : Unit / Console = println("#{Pair { a: 1, b: 2 }.b}")' > "$w/plain.kai"
CFLAGS="-I $w/inc" KAI_BACKEND=$backend ../bin/kai build "$w/plain.kai" -o "$w/plain" > /dev/null 2> "$w/plain.err" \
  || { echo "$label BUILD FAIL plain (before the header edit)"; cat "$w/plain.err"; exit 1; }
sed 's/struct pair { int32_t a; int32_t b; }/struct pair { int32_t a; int64_t b; }/' "$dir/layout.h" > "$w/inc/layout.h"
rc=0
CFLAGS="-I $w/inc" KAI_BACKEND=$backend ../bin/kai build "$w/plain.kai" -o "$w/plain" > /dev/null 2> "$w/edited.err" || rc=$?
[ "$rc" -ne 0 ] && grep -qF '`Pair` and `struct pair` differ in size' "$w/edited.err" \
  || { echo "$label FAIL plain (the build after a header edit did not check again)"; cat "$w/edited.err"; exit 1; }
echo "$label OK ($n fixtures and a header edit)"
