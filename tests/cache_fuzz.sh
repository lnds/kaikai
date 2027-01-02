#!/bin/sh
# Damaged cache records never crash the compiler, and one that fails its
# checks is compiled over.
set -eu
root="$(cd "$(dirname "$0")/.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT INT TERM
python3 "$root/tools/cache-fuzz.py" "$root/stage2/kaic2" "$root/stdlib" "$work"
