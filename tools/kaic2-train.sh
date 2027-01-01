#!/bin/sh
# tools/kaic2-train.sh — the builds a profile of the compiler is recorded from:
# bin/kai and stage2/kaic2 of this tree building its tools. Linux only.
set -eu

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
work="$(mktemp -d)"
# A release links a debug build with the lld inside kaic2, found beside it.
ld="$ROOT/stage2/ld"
mkdir -p "$ld"
ln -sf ../kaic2 "$ld/ld.lld"
export KAI_LLD_FULL_EXIT=1
cleanup() {
  rm -f "$ld/ld.lld"
  rmdir "$ld"
  rm -rf "${work:?}"
}
trap cleanup EXIT

# One CPU, since threads sharing the profile counters spend their time on those
# lines, but several scheduler threads: code the training never runs is optimised
# for size. Each program is built, then built again after an edit, so the paths
# that read what a build stored are in the profile too.
for tool in kai-lsp kai-pkg; do
  cp -R "$ROOT/tools/$tool" "$work/src-$tool"
  for profile in --debug --optimized; do
    for round in scratch edit; do
      [ "$round" = scratch ] || printf '\nfn trained_%s() : Int = 0\n' "${profile#--}" >> "$work/src-$tool/main.kai"
      KAI_THREADS=4 XDG_CACHE_HOME="$work/cache-$tool$profile" \
        taskset -c 0 "$ROOT/bin/kai" build "$profile" "$work/src-$tool/main.kai" -o "$work/out"
    done
  done
done
