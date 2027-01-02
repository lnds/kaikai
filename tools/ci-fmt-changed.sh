#!/bin/sh
# tools/ci-fmt-changed.sh <base> — format check of the .kai files changed since
# <base>, with the published release's formatter, before a compiler is built.
#
# It fails only where the release can be trusted to print what this tree's
# formatter prints; tests/fmt_tree.sh, on the built compiler, is the full gate:
#   - a diff that changes the formatter, lexer or parser is not checked;
#   - a changed file counts when the release leaves its <base> version as is;
#   - a new file counts when those sources are the release's own;
#   - a file the release cannot read is left to the full gate.
set -eu

base="${1:?usage: ci-fmt-changed.sh <base commit>}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"

formatter='^stage2/compiler/(fmt|lex|parse)'
changed="$(git diff --no-renames --name-only --diff-filter=AM "$base" HEAD)"
if printf '%s\n' "$changed" | grep -qE "$formatter"; then
  echo "ci-fmt-changed: the diff changes the formatter; left to fmt_tree"; exit 0
fi
files="$(printf '%s\n' "$changed" \
  | grep -E '^(stdlib|stage2/compiler|tools/kai|examples|demos)/.*\.kai$' \
  | grep -v '^examples/fmt/' | grep -vxF -f tests/fmt_tree_exempt.txt || true)"
if [ -z "$files" ]; then echo "ci-fmt-changed: no .kai file to check"; exit 0; fi

# KAI_FMT_KAIC2 replaces the release's compiler.
kaic2="${KAI_FMT_KAIC2:-}"
version="$(cat VERSION)"
if [ -z "$kaic2" ]; then
  name="$(tools/kaic-boot.sh release-id)"
  version="${name#kaikai-v}"; version="${version%%-*}"
  kaic2="$(tools/kaic-boot.sh fetch "$version")/libexec/kaikai/kaic2"
fi
export KAIKAI_STDLIB_PATH="$ROOT/stdlib"

new_files_count=0
if git rev-parse -q --verify "v$version^{commit}" >/dev/null \
   && ! git diff --name-only "v$version" "$base" | grep -qE "$formatter"; then
  new_files_count=1
fi

tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT INT TERM
edition="$(cat EDITION)"
formatted() { "$kaic2" --edition "$edition" --fmt "$1" > "$tmp/out" 2>/dev/null; }

bad=0
for f in $files; do
  if ! formatted "$f"; then echo "  not checked (the release cannot read it): $f"; continue; fi
  if cmp -s "$f" "$tmp/out"; then continue; fi
  if git show "$base:$f" > "$tmp/base.kai" 2>/dev/null; then
    if ! formatted "$tmp/base.kai" || ! cmp -s "$tmp/base.kai" "$tmp/out"; then
      echo "  not checked (the release differs on the base version): $f"; continue
    fi
  elif [ "$new_files_count" = 0 ]; then
    echo "  not checked (new file, formatter changed since v$version): $f"; continue
  fi
  echo "  UNFORMATTED $f"; bad=1
done
[ "$bad" = 0 ] || { echo "ci-fmt-changed: FAIL (run 'kai fmt <file>')"; exit 1; }
echo "ci-fmt-changed: OK"
