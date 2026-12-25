#!/bin/sh
# tests/mutate_known_equivalent.sh — every entry of
# tools/mutate-known-equivalent.txt still sits on the line it was written for.
#
# `kai mutate` matches an entry by file, line and operator. An edit above that
# line leaves the entry suppressing whatever mutant took its place, so each
# entry quotes its line and this gate compares the quote.
set -eu

ROOT="${1:-$(cd "$(dirname "$0")/.." && pwd)}"
cd "$ROOT"
LIST=tools/mutate-known-equivalent.txt

n=0
bad=0
grep -vE '^[[:space:]]*(#|$)' "$LIST" > /dev/null || { echo "mutate_known_equivalent: FAIL — $LIST holds no entry"; exit 1; }
while IFS= read -r entry; do
  case "$entry" in ''|'#'*) continue ;; esac
  n=$((n + 1))
  site="${entry%% *}"
  file="${site%%:*}"
  rest="${site#*:}"
  line="${rest%%:*}"
  text="$(printf '%s\n' "$entry" | sed -n 's/^[^#]*# `\([^`]*\)` .*/\1/p')"
  if [ -z "$text" ]; then
    echo "  $site quotes no source text"
    bad=$((bad + 1))
  elif ! sed -n "${line}p" "$file" | grep -qF -- "$text"; then
    echo "  $site: line $line is no longer \`$text\`"
    bad=$((bad + 1))
  fi
done < "$LIST"

[ "$bad" -eq 0 ] || { echo "mutate_known_equivalent: FAIL ($bad of $n entries; move each to its line, or drop it)"; exit 1; }
echo "mutate_known_equivalent: OK ($n entries)"
