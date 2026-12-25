#!/bin/sh
# examples/packages/default_inherit_cycle — a handle in a module that imports the
# module declaring the effect, and is imported by it, inherits the effect's kaikai
# default, with the core pruned or whole, on both backends.

set -eu

DIR="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$DIR/../../.." && pwd)"
KAI="$ROOT/bin/kai"
backends=c
! "$ROOT/tools/kaic2-native-capable.sh" "$ROOT/stage2/kaic2" || backends="c native"

for prune in on off; do
  for backend in $backends; do
    out="$(cd "$DIR" && KAI_CORE_PRUNE=$prune "$KAI" test --backend=$backend tests/inherit_test.kai 2>&1)" || {
      echo "default_inherit_cycle: FAIL (prune=$prune $backend) — $out" >&2
      exit 1
    }
    echo "$out" | grep -q "1/1 tests passed" || {
      echo "default_inherit_cycle: FAIL (prune=$prune $backend) — $out" >&2
      exit 1
    }
  done
done
exit 0
