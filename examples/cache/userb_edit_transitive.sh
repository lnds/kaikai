#!/bin/sh
# User-cache invalidation fixture — edit a transitive import.
#
# A change two hops away (main -> mid -> leaf) must show in the output, though
# neither mid.kai nor main.kai changed: a parse blob is keyed on its own file,
# so nothing built over the old leaf may be served stale.

set -eu

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
KAI="$ROOT/bin/kai"
PROJ="$(mktemp -d)"
trap 'rm -rf "$PROJ"' EXIT INT TERM
export XDG_CACHE_HOME="$PROJ/xdg" KAI_CACHE_TRIM=0

cat > "$PROJ/leaf.kai" <<'EOF'
pub fn base() : Int = 10
EOF
cat > "$PROJ/mid.kai" <<'EOF'
import leaf
pub fn mid() : Int = leaf.base() + 5
EOF
cat > "$PROJ/main.kai" <<'EOF'
import mid
fn main() : Unit / Console { print(int_to_string(mid.mid())) }
EOF

out1="$(KAI_CACHE=1 "$KAI" run "$PROJ/main.kai" 2>/dev/null || true)"
if [ "$out1" != "15" ]; then
  echo "userb_edit_transitive FAIL — warm run did not print 15 (got '$out1')"
  exit 1
fi

# Edit the leaf, two hops below main; neither mid.kai nor main.kai changes.
# Expect 100 + 5 = 105.
cat > "$PROJ/leaf.kai" <<'EOF'
pub fn base() : Int = 100
EOF
out2="$(KAI_CACHE=1 "$KAI" run "$PROJ/main.kai" 2>/dev/null || true)"
if [ "$out2" != "105" ]; then
  echo "userb_edit_transitive FAIL — stale cache served '$out2', expected 105"
  exit 1
fi

echo "userb_edit_transitive OK — transitive-import edit cascaded the invalidation"
exit 0
