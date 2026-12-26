#!/bin/sh
# tests/fmt_help_scope.sh — keep `kai fmt --help` honest about scope.
#
# The help must not claim a refusal scope the formatter does not have.
#
# Two assertions:
#
#   1. `examples/fmt/help_scope.input.kai` — effects, handlers, protocols,
#      impls, units, dim types, refinements, axioms, generic parameters, var
#      and parametric effect rows — formats and is idempotent.
#   2. The help text carries no refusal language.

set -eu

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
KAIC2="$ROOT/stage2/kaic2"

# A flagless kaic2 runs the oldest edition; fmt reproduces the surface
# of the edition the repo declares.
EDITION_FLAG="--edition $(cat "$ROOT/EDITION")"
FIXTURE="$ROOT/examples/fmt/help_scope.input.kai"

if [ ! -x "$KAIC2" ]; then
  echo "fmt_help_scope: $KAIC2 not built; run 'make kaic2' first" >&2
  exit 2
fi

tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT INT TERM

fail=0

# 1. Every construct the help claims to format actually formats.
if ! "$KAIC2" $EDITION_FLAG --fmt "$FIXTURE" > "$tmp/p1" 2> "$tmp/err"; then
  echo "  FAIL help_scope fixture — fmt refused a construct the help claims to format:"
  sed 's/^/      /' "$tmp/err"
  fail=$((fail + 1))
else
  if ! "$KAIC2" $EDITION_FLAG --fmt "$tmp/p1" > "$tmp/p2" 2> "$tmp/err"; then
    echo "  FAIL help_scope fixture — fmt refused on second pass:"
    sed 's/^/      /' "$tmp/err"
    fail=$((fail + 1))
  elif ! diff -u "$tmp/p1" "$tmp/p2" > "$tmp/diff"; then
    echo "  FAIL help_scope fixture — fmt is not idempotent:"
    sed 's/^/      /' "$tmp/diff"
    fail=$((fail + 1))
  fi
fi

# 2. The help text does not promise a refusal the formatter never makes.
help="$("$ROOT/bin/kai" fmt --help 2>&1 || true)"
for phrase in 'refused with an explicit error' 'Tongariki MVP scope'; do
  if printf '%s' "$help" | grep -qF "$phrase"; then
    echo "  FAIL kai fmt --help re-acquired stale refusal language: \"$phrase\""
    echo "      The formatter refuses only unparseable files; see examples/fmt/help_scope.input.kai."
    fail=$((fail + 1))
  fi
done

if [ "$fail" -gt 0 ]; then
  echo "fmt_help_scope: $fail failed"
  exit 1
fi
echo "fmt_help_scope: 2 passed, 0 failed"
