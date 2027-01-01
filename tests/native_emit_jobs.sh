#!/bin/sh
# Native module objects do not depend on how many threads emit them.
#
# With KAI_NATIVE_JOBS > 1, kaic2 optimises and emits each
# compiled unit on a worker thread while it builds the next one. Pinned here:
#   1. the content-addressed objects are byte-identical for 1 and 4 threads,
#      and both binaries print the fixture's expected output;
#   2. a partition that fails to emit on a worker still fails the compiler;
#   3. a store that takes no files does not stop a build.
#
# This needs a kaic2 with libLLVM; a C-only kaic2 reports SKIP.

set -eu

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
KAI="$ROOT/bin/kai"
FX="$ROOT/examples/multi-module/issue-963-cross-module-mono"

work="$(mktemp -d)"
trap 'chmod -R u+w "$work" 2>/dev/null; rm -rf "$work"' EXIT INT TERM

# Every build here has to emit: the memo of binaries would hand back the
# one an earlier build of the same sources left.
build() {
  KAI_BIN_MEMO=0 KAI_NATIVE_JOBS="$1" KAI_UNITS_CACHE_DIR="$work/units-$1" \
    KAI_CORE_CACHE_DIR="$work/core-$1" \
    "$KAI" build --backend=native "$FX/main.kai" -o "$work/bin-$1" 2>"$work/err-$1"
}

if ! build 1; then
  if grep -q "not built into this compiler\|native backend is not built" "$work/err-1"; then
    echo "native-emit-jobs SKIP (native backend not built into this kaic2)"
    exit 0
  fi
  echo "native-emit-jobs FAIL: single-thread build failed"; cat "$work/err-1"; exit 1
fi
build 4 || { echo "native-emit-jobs FAIL: 4-thread build failed"; cat "$work/err-4"; exit 1; }

for n in 1 4; do
  "$work/bin-$n" > "$work/out-$n"
  if ! cmp -s "$work/out-$n" "$FX/main.out.expected"; then
    echo "native-emit-jobs FAIL: $n-thread binary output differs"
    diff "$FX/main.out.expected" "$work/out-$n" | head -6
    exit 1
  fi
done

# An object's .sum holds the time it was written, which no two builds share.
if ! diff -r -x '*.sum' "$work/units-1" "$work/units-4" > "$work/objs.diff"; then
  echo "native-emit-jobs FAIL: objects differ between 1 and 4 threads"
  head -6 "$work/objs.diff"
  exit 1
fi

# A partition that cannot be written fails the compiler, whichever thread
# emits it.
raw() {
  dir="$1"; shift
  env KAI_NATIVE_JOBS=4 KAI_NATIVE_RUNTIME_INLINE_BC="$ROOT/stage0/runtime_inline.bc" "$@" \
    "$ROOT/tools/lib/timeout.sh" 300 "$ROOT/stage2/kaic2" --edition "$(cat "$ROOT/EDITION")" \
    --emit=native --native-obj-dir "$dir" --path "$ROOT/stdlib" --path "$FX" "$FX/main.kai"
}
mkdir "$work/units-shut"
chmod a-w "$work/units-shut"
if raw "$work/units-shut" >/dev/null 2>"$work/err-shut"; then
  echo "native-emit-jobs FAIL: a partition that could not be written built anyway"
  exit 1
fi
if ! grep -q "native object emit failed" "$work/err-shut"; then
  echo "native-emit-jobs FAIL: the emit failure was not reported"; cat "$work/err-shut"; exit 1
fi

# A store that takes no files is only read: the build emits elsewhere.
rm -f "$work"/units-4/*.o
chmod a-w "$work"/units-4
ls "$work/units-4" > "$work/shut-before"
rm -f "$work/bin-4"
build 4 || { echo "native-emit-jobs FAIL: a store that takes no files stopped the build"; cat "$work/err-4"; exit 1; }
"$work/bin-4" | cmp -s - "$FX/main.out.expected" || {
  echo "native-emit-jobs FAIL: the binary built past the store prints something else"; exit 1; }
ls "$work/units-4" | cmp -s - "$work/shut-before" || {
  echo "native-emit-jobs FAIL: the store changed"; exit 1; }

# An exit taken while partitions are still on the workers keeps its own
# status: exit() would otherwise tear down LLVM's statics under them, and
# the process hangs or dies on a signal instead.
rc=0
raw "$work/units-exit" KAI_NATIVE_EMIT_EXIT_AFTER=1 >/dev/null 2>"$work/err-exit" || rc=$?
if [ "$rc" -ne 3 ]; then
  echo "native-emit-jobs FAIL: an exit with partitions in flight returned $rc, expected 3"
  cat "$work/err-exit"
  exit 1
fi

echo "native-emit-jobs: PASS (objects identical for 1 and 4 threads; a failed emit fails the compiler; a store that takes no files is only read; an exit mid-emit keeps its status)"
