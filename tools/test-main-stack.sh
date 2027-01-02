#!/bin/sh
# `main` runs on one fixed stack budget: a recursion within it completes and
# one past it gets the guard-page diagnostic, at every thread count and
# whatever the host stack rlimit says. Usage: test-main-stack.sh <c|native>

set -eu

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
backend="${1:?usage: test-main-stack.sh <c|native>}"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT INT TERM
fx="$ROOT/examples/runtime"

for name in main_stack_sized main_stack_sized_overflow; do
  "$ROOT/bin/kai" build --backend="$backend" "$fx/$name.kai" -o "$work/$name" 2> "$work/build.err" \
    || { echo "main-stack FAIL ($backend: build of $name failed)"; cat "$work/build.err"; exit 1; }
done

for n in 1 8; do
  for limit in 1024 "$(ulimit -H -s)"; do
    out="$(ulimit -s "$limit"; KAI_THREADS=$n "$work/main_stack_sized" 2>&1)" \
      || { echo "main-stack FAIL ($backend, KAI_THREADS=$n, ulimit -s $limit: deep recursion overflowed)"; echo "$out"; exit 1; }
    [ "$out" = "$(cat "$fx/main_stack_sized.out.expected")" ] \
      || { echo "main-stack DIFF ($backend, KAI_THREADS=$n, ulimit -s $limit)"; echo "$out"; exit 1; }
    rc=0
    (ulimit -s "$limit"; KAI_THREADS=$n "$work/main_stack_sized_overflow" > /dev/null 2> "$work/overflow.err") 2> /dev/null || rc=$?
    [ "$rc" -eq 1 ] && grep -q "fiber stack overflow" "$work/overflow.err" \
      || { echo "main-stack FAIL ($backend, KAI_THREADS=$n, ulimit -s $limit: overflow not diagnosed, exit=$rc)"; cat "$work/overflow.err"; exit 1; }
  done
done
# The budget is the same in every profile.
for profile in --debug --optimized --release; do
  "$ROOT/bin/kai" build $profile --backend="$backend" "$fx/main_stack_depth.kai" -o "$work/depth" 2> "$work/build.err" \
    || { echo "main-stack FAIL ($backend $profile: build of main_stack_depth failed)"; cat "$work/build.err"; exit 1; }
  out="$("$work/depth" 2>&1)" && [ "$out" = "$(cat "$fx/main_stack_depth.out.expected")" ] \
    || { echo "main-stack FAIL ($backend $profile: 700K deep did not complete)"; echo "$out"; exit 1; }
done
# A value that is no usable size is named, and the default stands.
for bad in 8M 65536; do
  out="$(KAI_MAIN_STACK_SIZE=$bad "$work/main_stack_sized" 2> "$work/size.err")" \
    && [ "$out" = "$(cat "$fx/main_stack_sized.out.expected")" ] \
    && grep -q "KAI_MAIN_STACK_SIZE=$bad is not a byte count" "$work/size.err" \
    || { echo "main-stack FAIL ($backend: KAI_MAIN_STACK_SIZE=$bad not reported)"; cat "$work/size.err"; exit 1; }
done
echo "main-stack OK ($backend: 50K deep completes, 50M deep diagnosed, at 1 and 8 threads)"
