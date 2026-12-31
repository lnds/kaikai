#!/bin/sh
# The warnings of a unit are kept with it: a build that compiles nothing
# prints the same diagnostics, each once, as the build that compiled it.

set -eu
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT INT TERM

fail() { echo "units_diag_replay: FAIL — $1"; exit 1; }

"$ROOT/tools/kaic2-native-capable.sh" "$ROOT/stage2/kaic2" > /dev/null 2>&1 || {
  echo "units_diag_replay: SKIP — native backend unavailable"; exit 0; }

# The root has two tail calls the backend cannot guarantee, and the module it imports an import it does not use.
SRC="$ROOT/examples/tco/tail_slot_mismatch.kai"
mkdir "$WORK/pkg"
printf 'import other\n' | cat - "$SRC" > "$WORK/pkg/main.kai"
printf '\nfn uses_other() : Int = other.two()\n' >> "$WORK/pkg/main.kai"
printf 'import third\n\npub fn two() : Int = 2\n' > "$WORK/pkg/other.kai"
printf 'pub fn three() : Int = 3\n' > "$WORK/pkg/third.kai"

for run in cold warm; do
  KAI_BIN_MEMO=0 KAI_UNITS_CACHE_DIR="$WORK/units" KAI_BACKEND=native \
    "$ROOT/bin/kai" build "$WORK/pkg/main.kai" -o "$WORK/out" > "$WORK/$run" 2>&1 \
    || { cat "$WORK/$run"; fail "the $run build failed"; }
  ls "$WORK/units"/*.o > "$WORK/$run.objs"
done
cmp -s "$WORK/cold.objs" "$WORK/warm.objs" || fail "the second build compiled a unit"
cmp -s "$WORK/cold" "$WORK/warm" || { diff "$WORK/cold" "$WORK/warm"; fail "the second build prints other diagnostics"; }
n="$(grep -c 'not as a guaranteed tail call' "$WORK/cold" || true)"
[ "$n" -eq 2 ] || { cat "$WORK/cold"; fail "$n reports, not one for each of the 2 tail calls"; }
n="$(grep -c 'warning.*third' "$WORK/cold" || true)"
[ "$n" -eq 1 ] || { cat "$WORK/cold"; fail "$n warnings of the unused import, not 1"; }
echo "units_diag_replay: OK — each warning once, compiled or not"
