#!/bin/sh
# A native partition declares only what it defines or names.
#
# Declaring the whole program in every partition costs the number of modules
# times the size of the program. LLVM drops an unused declaration before it
# writes the object, so nothing but the IR shows one: this reads the IR of each
# partition as it is lowered and fails on a declaration nothing refers to.
#
# This needs a kaic2 with libLLVM; a C-only kaic2 reports SKIP.
#
#   KAIC2=<path>   the compiler under test (default: stage2/kaic2)

set -eu

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
KAIC2="${KAIC2:-$ROOT/stage2/kaic2}"
FX="$ROOT/examples/effects/partition_reach"

if ! "$ROOT/tools/kaic2-native-capable.sh" "$KAIC2" >/dev/null 2>&1; then
  echo "native-partition-decls SKIP (native backend not built into this kaic2)"
  exit 0
fi

work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT INT TERM

# Through a pipe, each partition's dump follows the one before it.
KAI_NATIVE_JOBS=1 KAI_NATIVE_DUMP_IR=/dev/stderr \
  "$KAIC2" --edition "$(cat "$ROOT/EDITION")" --emit=native-modular --native-obj-dir "$work" \
  --path "$ROOT/stdlib" --path "$FX" "$FX/main.kai" 2>&1 >"$work/objs" | cat >"$work/ir"

awk '
  function check(  s, i, used) {
    for (s in decl) {
      used = 0
      for (i = 1; i <= n && !used; i++) used = index(body[i], s "(") || index(body[i], s ",") || index(body[i], s ")") || index(body[i], s " ")
      if (!used) { print "  " unit " declares " s " and never names it"; bad++ }
    }
    split("", decl); split("", body); n = 0
  }
  /^; ModuleID = / { check(); unit = $4; units++; next }
  /^declare / {
    if (match($0, /@("[^"]*"|[^( ]+)/)) { decl[substr($0, RSTART, RLENGTH)] = 1; total++ }
    next
  }
  { body[++n] = $0 }
  END {
    check()
    if (units < 4 || total == 0) { print "  the dump holds " units + 0 " partitions and " total + 0 " declarations"; bad++ }
    if (bad) exit 1
    print units " partitions, " total " declarations"
  }
' "$work/ir" >"$work/report" || {
  echo "native-partition-decls FAIL"
  head -20 "$work/report"
  exit 1
}
echo "native-partition-decls: PASS ($(cat "$work/report"), each of them used)"
