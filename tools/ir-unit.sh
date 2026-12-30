#!/bin/sh
# Print the module of an IR dump (KAI_NATIVE_DUMP_IR) that defines a function;
# fails when none does.
#
# Usage: ir-unit.sh <dump.ll> <function>
set -eu
awk -v fn="@$2(" '
  function flush() { if (hit) { printf "%s", text; found = 1 } text = ""; hit = 0 }
  /^; ModuleID = / { flush() }
  { text = text $0 "\n" }
  /^define / && index($0, fn) { hit = 1 }
  END { flush(); exit !found }
' "$1"
