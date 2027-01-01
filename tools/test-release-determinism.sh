#!/bin/sh
# tools/test-release-determinism.sh <bin/kai> — two cold `--release` builds of one program
# leave identical ThinLTO entries and cached objects.
# KAI_KAIC2 names the compiler that <bin/kai> runs (default: this tree's).
set -eu

KAI="${1:?usage: test-release-determinism.sh <bin/kai>}"
work="$(mktemp -d "${TMPDIR:-/tmp}/release-determinism.XXXXXX")"
trap 'rm -rf "$work"' EXIT INT TERM

fail() { echo "test-release-determinism: FAIL: $1" >&2; exit 1; }

printf 'fn main() : Unit / Stdout = Stdout.print("hi")\n' > "$work/main.kai"

backends="c"
root="$(cd "$(dirname "$0")/.." && pwd)"
if "$root/tools/kaic2-native-capable.sh" "${KAI_KAIC2:-$root/stage2/kaic2}"; then
  backends="c native"
fi

for b in $backends; do
  for run in 1 2; do
    cache="$work/cache-$b-$run"
    mkdir -p "$cache"
    XDG_CACHE_HOME="$cache" KAI_LTO=1 "$KAI" build --backend="$b" --release "$work/main.kai" -o "$work/out-$b" \
      || fail "$b run $run: build failed"
    [ "$("$work/out-$b")" = "hi" ] || fail "$b run $run: binary does not run"
  done
  compared=0
  for part in lto units; do
    [ -d "$work/cache-$b-1/kai/$part" ] || [ -d "$work/cache-$b-2/kai/$part" ] || continue
    compared=$((compared + 1))
    # An object's .sum holds the time it was written.
    if ! diff -rq -x '*.sum' "$work/cache-$b-1/kai/$part" "$work/cache-$b-2/kai/$part" > "$work/diff"; then
      f="$(sed -n 's|^Files \(.*\) and .* differ$|\1|p;s|^Binary files \(.*\) and .* differ$|\1|p' "$work/diff" | head -1)"
      if [ -n "$f" ]; then
        g="$work/cache-$b-2/${f#"$work/cache-$b-1/"}"
        echo "--- $f: $(cmp -l "$f" "$g" | wc -l) differing bytes" >&2
        strings -a "$f" > "$work/s1"; strings -a "$g" > "$work/s2"
        diff "$work/s1" "$work/s2" | head -10 >&2 || true
      fi
      fail "$b: cold builds differ in $part: $(head -5 "$work/diff")"
    fi
  done
  [ "$compared" -gt 0 ] || fail "$b: the builds left no cache directory to compare"
done
echo "test-release-determinism: ok — $backends"
