#!/usr/bin/env bash
# Structural debt ledger for the name resolution refactor.
#
# `km score` on the compiler and on the files the refactor touches.
# Threading a field through a monolith does not improve it, so a lane
# that only threads leaves this flat — which is the point of recording
# it. A lane is expected to leave the score no worse, and to improve it
# where it can split what it is already touching.
#
# Run before and after a lane; the delta is what the PR reports.

set -eu

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"

# The value `km score` prints after a label, or n/a.
km_field() {
  local v
  v="$(km score "$1" 2>/dev/null | sed -n "s/.*$2: *//p" | head -1)" || true
  echo "${v:-n/a}"
}
score_of() { km_field "$1" "Project Score"; }
loc_of() { km_field "$1" "Total LOC"; }

echo "km_ledger — structural debt, $(git rev-parse --short HEAD)"
echo
printf '%-24s %-14s %s\n' "TARGET" "SCORE" "LOC"
printf '%-24s %-14s %s\n' "compiler (all)" "$(score_of stage2/compiler)" "$(loc_of stage2/compiler)"

# The files the refactor threads through. A new one joins this list when
# a step starts touching it.
for f in ast.kai surface_lower.kai modules.kai perceus.kai protos.kai kir_lower_walk.kai; do
  [ -f "stage2/compiler/$f" ] || continue
  printf '%-24s %-14s %s\n' "$f" "$(score_of "stage2/compiler/$f")" "$(loc_of "stage2/compiler/$f")"
done
