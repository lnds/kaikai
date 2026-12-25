#!/usr/bin/env bash
# The native gates must consume the kaic2 the build job published, not rebuild
# it: the rebuild is a second `cc -O2` over the whole compiler for a binary
# that was already correct. In the self-host gate it also stacks its memory
# peak on a multi-GB self-compile.
#
# What replaces it is a capability probe, so a C-only kaic2 fails fast and says
# so. This guard pins both halves. Hermetic, no kaic2 dependency, milliseconds.
set -eu

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
fail=0

for gate in test-native-selfhost-gate.sh test-native-parity.sh; do
  GATE="$ROOT/tools/$gate"
  [ -f "$GATE" ] || { echo "selfhost-gate-no-rebuild FAIL — missing $GATE"; exit 1; }

  # A gate must not rebuild the compiler it was handed.
  if grep -qE '^[[:space:]]*rm -f "\$KAIC2"' "$GATE"; then
    echo "selfhost-gate-no-rebuild FAIL — $gate deletes \$KAIC2 to force a rebuild."
    fail=1
  fi
  if grep -qE 'make .*KAI_LLVM=1 kaic2' "$GATE"; then
    echo "selfhost-gate-no-rebuild FAIL — $gate rebuilds kaic2; build-native already published it."
    fail=1
  fi

  # …and it must still prove the binary can emit native objects.
  if ! grep -q 'native-probe.sh' "$GATE"; then
    echo "selfhost-gate-no-rebuild FAIL — $gate no longer probes the native backend."
    fail=1
  fi
done

[ "$fail" -eq 0 ] || exit 1
echo "selfhost-gate-no-rebuild OK — the native gates consume the published kaic2 and probe it"
