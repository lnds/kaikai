#!/usr/bin/env bash
# tests/gen_runtime_bc_homebrew.sh — on macOS the bitcode generator finds a
# keg-only Homebrew LLVM by itself: a run without it on PATH must not leave the
# native runtime out of line.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
[ "$(uname -s)" = Darwin ] || { echo "gen_runtime_bc_homebrew SKIP (not macOS)"; exit 0; }
[ -x /opt/homebrew/opt/llvm/bin/llvm-config ] || [ -x /usr/local/opt/llvm/bin/llvm-config ] ||
  { echo "gen_runtime_bc_homebrew SKIP (no Homebrew LLVM)"; exit 0; }

bare() { env -i HOME="$HOME" TMPDIR="${TMPDIR:-/tmp}" PATH=/usr/bin:/bin:/usr/sbin:/sbin "$ROOT/tools/gen-runtime-bc.sh" "$@"; }

if ! bare >/dev/null 2>&1; then
  echo "FAIL: gen-runtime-bc fails with Homebrew LLVM off PATH:" >&2
  bare >&2 || true
  exit 1
fi
state="$(bare --status)"
[ "$state" = active ] || { echo "FAIL: bitcode is '$state' with Homebrew LLVM off PATH" >&2; exit 1; }
echo "gen_runtime_bc_homebrew OK"
