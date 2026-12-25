#!/usr/bin/env bash
# kaic2-native-capable.sh — exit 0 iff the given kaic2 has the in-process
# native backend compiled in (a KAI_LLVM=1 build).
#
# Usage: tools/kaic2-native-capable.sh [path/to/kaic2]   (default stage2/kaic2)
#
# The question is what the binary was built with, never whether it works: a
# kaic2 whose native backend is broken is capable, so the gate that asked runs
# and fails instead of skipping. One that cannot answer counts as capable too.
set -uo pipefail

root="$(cd "$(dirname "$0")/.." && pwd)"
kaic2="${1:-$root/stage2/kaic2}"
case "$kaic2" in /*) ;; *) kaic2="$(pwd)/$kaic2" ;; esac
[ -x "$kaic2" ] || exit 1

tag="$("$kaic2" --backend-tag 2>/dev/null)" || exit 0
[ -n "$tag" ]
