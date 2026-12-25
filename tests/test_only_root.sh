#!/bin/sh
# A test file whose only declarations are `test` blocks sees its own
# imports, both built alone and grouped with its sibling.
set -eu
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
KAI="$ROOT/bin/kai"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
cp -R "$ROOT/tests/test_only_root" "$WORK/pkg"
fail=0
run() { (cd "$WORK/pkg" && XDG_CACHE_HOME="$WORK/cache" "$KAI" test "$@" > "$WORK/out" 2>&1); }
run || { echo "test-only-root FAIL (grouped)"; cat "$WORK/out"; fail=1; }
run tests/open_test.kai || { echo "test-only-root FAIL (open_test alone)"; cat "$WORK/out"; fail=1; }
run tests/pick_test.kai || { echo "test-only-root FAIL (pick_test alone)"; cat "$WORK/out"; fail=1; }
# The group build on its own, without the per-file check that precedes it.
cat > "$WORK/pkg/tests/typo_test.kai" <<'EOF'
import tonly.shape.{Shape, absent}

test "a pick the module does not export" {
  assert true
}
EOF
if (cd "$WORK/pkg" && XDG_CACHE_HOME="$WORK/cache" KAI_TEST_BUILD_ONLY="$WORK/group" KAI_TEST_BUILD_KIND=group \
    "$KAI" test -- tests/open_test.kai tests/typo_test.kai > "$WORK/out" 2>&1) \
  || ! grep -qF "does not export 'absent'" "$WORK/out"; then
  echo "test-only-root FAIL (grouped build accepts an unexported pick)"; cat "$WORK/out"; fail=1
fi
[ "$fail" = 0 ] && echo "test-only-root OK"
exit "$fail"
