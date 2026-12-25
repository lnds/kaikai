#!/bin/sh
# tests/kai_pkg.sh — kai-pkg over local git repositories, offline.
#
# Pins: concurrent runs never read each other's answers; a changed ref is seen
# by the next build, up or down; `update` keeps the lock when it fails and
# `update <name>` moves that package alone; a clone that failed is not a cache
# entry; SSH sources keep their user; `add` keeps the manifest's comments.

set -eu

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
KAI="$ROOT/bin/kai"
tmp="$(mktemp -d)"
trap 'rm -rf "${tmp:?}"' EXIT
trap 'exit 1' INT TERM
fails=0
export KAIKAI_CACHE="$tmp/cache" KAI_BACKEND="${KAI_BACKEND:-c}"
export GIT_AUTHOR_NAME=t GIT_AUTHOR_EMAIL=t@t GIT_COMMITTER_NAME=t GIT_COMMITTER_EMAIL=t@t

check() {
  label="$1"; shift
  if "$@"; then
    echo "  ok    $label"
  else
    echo "  FAIL  $label" >&2
    sed 's/^/        /' "$tmp/out" >&2
    fails=$((fails + 1))
  fi
}
holds() { grep -qF -- "$2" "$1" 2>/dev/null; }
lacks() { ! holds "$1" "$2"; }

# repo <name> [<manifest dependency line>]: a package on branch main.
repo() {
  mkdir -p "$tmp/$1"
  printf 'name = "%s"\n\n[dependencies]\n%s\n' "$1" "${2:-}" > "$tmp/$1/kai.toml"
  echo 'pub fn ver() : Int = 0' > "$tmp/$1/$1.kai"
  git -C "$tmp/$1" init -q -b main
  git -C "$tmp/$1" add .
  git -C "$tmp/$1" commit -qm base
}
# release <repo> <version number> <tag>
release() {
  echo "pub fn ver() : Int = $2" > "$tmp/$1/$1.kai"
  git -C "$tmp/$1" commit -qam "$3"
  git -C "$tmp/$1" tag "$3"
}
head_of() { git -C "$tmp/$1" rev-parse HEAD; }
dep() { printf '%s = { source = "%s", ref = "%s" }' "$1" "$tmp/$1" "$2"; }
# manifest <dir> <dependency line...>
manifest() {
  d="$1"; shift
  mkdir -p "$tmp/$d"
  { printf 'name = "app"\n\n[dependencies]\n'; printf '%s\n' "$@"; } > "$tmp/$d/kai.toml"
}
kai_in() {
  d="$1"; shift
  rc=0
  (cd "$tmp/$d" && "$KAI" "$@") > "$tmp/out" 2>&1 || rc=$?
}
# The sha kai.lock pins for package <2> of app <1>.
pinned() { awk -v n="name = \"$2\"" '$0 == n { f = 1 } f && /^sha/ { gsub(/"/, "", $3); print $3; exit }' "$tmp/$1/kai.lock"; }

# The helper is built once, before anything runs beside it.
manifest warm ""
kai_in warm show
check "kai-pkg builds" test "$rc" -eq 0

# ---- two runs at once --------------------------------------------------------
repo ra
repo rb
release rb 1 v1
manifest pa "$(dep ra main)"
manifest pb "$(dep rb main)"
mkdir -p "$tmp/slow"
cat > "$tmp/slow/git" <<SH
#!/bin/sh
"$(command -v git)" "\$@"; rc=\$?
[ "\$1" != ls-remote ] || { : > "$tmp/asked"; while [ ! -e "$tmp/other-done" ]; do sleep 0.1; done; }
exit \$rc
SH
chmod +x "$tmp/slow/git"
(cd "$tmp/pa" && PATH="$tmp/slow:$PATH" "$KAI" fetch > "$tmp/pa.out" 2>&1) & pa=$!
while [ ! -e "$tmp/asked" ] && kill -0 "$pa" 2>/dev/null; do sleep 0.1; done
kai_in pb fetch
: > "$tmp/other-done"
wait "$pa" || :
check "concurrent fetches: the first pins its own repository" test "$(pinned pa ra)" = "$(head_of ra)"
check "concurrent fetches: so does the second" test "$(pinned pb rb)" = "$(head_of rb)"

# ---- a changed ref reaches the build -----------------------------------------
repo vl
release vl 9 v0.9.0
release vl 10 v0.10.0
mkdir -p "$tmp/bump"
printf 'import vl\nfn main() : Unit / Stdout = Stdout.print("vl #{vl.ver()}")\n' > "$tmp/bump/main.kai"
for want in "v0.9.0 9" "v0.10.0 10" "v0.9.0 9"; do
  manifest bump "$(dep vl "${want% *}")"
  kai_in bump run .
  check "the build uses ${want% *} once the manifest names it" holds "$tmp/out" "vl ${want#* }"
done

# ---- one source asked for at two refs ----------------------------------------
repo mid "$(dep vl v0.9.0)"
manifest diamond "$(dep vl v0.10.0)" "$(dep mid main)"
kai_in diamond fetch
check "v0.10.0 is above v0.9.0" holds "$tmp/diamond/kai.lock" 'ref = "v0.10.0"'
repo top "$(dep vl v0.10.0)"
manifest raised "$(dep vl v0.9.0)" "$(dep top main)"
kai_in raised fetch
check "a dependency raises the ref the root names" holds "$tmp/raised/kai.lock" 'ref = "v0.10.0"'
printf 'import vl\nfn main() : Unit / Stdout = Stdout.print("vl #{vl.ver()}")\n' > "$tmp/raised/main.kai"
kai_in raised run .
check "a raised ref is not a stale lock" lacks "$tmp/out" 'resolving'
check "a raised ref reaches the build" holds "$tmp/out" 'vl 10'
manifest raised "$(dep vl v0.8.0)" "$(dep top main)"
stale="$(cd "$tmp/raised" && KAIKAI_CACHE_ROOT="$KAIKAI_CACHE" "$ROOT/tools/kai-pkg/kai-pkg" stale)" || :
check "a lower ref under a raised one is a stale lock" test "$stale" = vl

# ---- update -------------------------------------------------------------------
repo u1
repo u2
manifest up "$(dep u1 main)" "$(dep u2 main)"
kai_in up fetch
old1="$(pinned up u1)"; old2="$(pinned up u2)"
release u1 1 v1
release u2 1 v1
kai_in up update u1
check "update <name>: moves that package" test "$(pinned up u1)" = "$(head_of u1)"
check "update <name>: leaves the others" test "$(pinned up u2)" = "$old2"
check "update <name>: the package did move" test "$old1" != "$(pinned up u1)"
cp "$tmp/up/kai.lock" "$tmp/up.lock"
kai_in up update nosuch
check "update <name>: an unknown name is an error" test "$rc" -ne 0
check "update <name>: an unknown name keeps the lock" cmp -s "$tmp/up/kai.lock" "$tmp/up.lock"
mv "$tmp/u2" "$tmp/u2.away"
for name in "" u2; do
  kai_in up update $name
  check "update $name: a failure is an error" test "$rc" -ne 0
  check "update $name: a failure keeps the lock" cmp -s "$tmp/up/kai.lock" "$tmp/up.lock"
done
mv "$tmp/u2.away" "$tmp/u2"
kai_in up update
check "update: moves every package" test "$(pinned up u2)" = "$(head_of u2)"

# ---- a clone that failed ------------------------------------------------------
manifest bad ""
cp "$tmp/bad/kai.toml" "$tmp/bad.toml"
for try in first second; do
  kai_in bad add "$tmp/vl@0123456789012345678901234567890123456789"
  check "add of a missing commit fails, $try time" test "$rc" -ne 0
  check "add of a missing commit keeps the manifest, $try time" cmp -s "$tmp/bad/kai.toml" "$tmp/bad.toml"
done
check "a failed clone says why" holds "$tmp/out" 'fatal:'
# An entry an interrupted clone left behind: a repository with nothing checked out.
release vl 11 v0.11.0
sha="$(head_of vl)"
slug="$(printf '%s' "${tmp#/}/vl" | sed 's/[^A-Za-z0-9_./-]/_/g')"
git init -q "$KAIKAI_CACHE/$slug/$sha"
kai_in bad add "$tmp/vl@$sha"
check "a checkout left broken is fetched again" test -f "$KAIKAI_CACHE/$slug/$sha/vl.kai"
check "no staging clone is left" test -z "$(find "$KAIKAI_CACHE" -name '.clone.*')"

# ---- the user of an SSH or HTTP source ----------------------------------------
mkdir -p "$tmp/fake"
printf '#!/bin/sh\necho "git $*" >> "%s"\nexit 1\n' "$tmp/argv" > "$tmp/fake/git"
chmod +x "$tmp/fake/git"
asked() {
  : > "$tmp/argv"
  (cd "$tmp/ssh" && PATH="$tmp/fake:$PATH" "$KAI" "$@") > "$tmp/out" 2>&1 || :
  head -n 1 "$tmp/argv"
}
while read -r spec url ref; do
  manifest ssh ""
  check "add $spec" test "$(asked add "$spec")" = "git ls-remote $url $ref"
  case "$spec" in *@"$ref") ;; *) continue ;; esac
  manifest ssh "r = \"$spec\""
  check "inline $spec" test "$(asked fetch)" = "git ls-remote $url $ref"
done <<'SPECS'
git@github.com:o/r@v1 git@github.com:o/r v1
git@github.com:o/r git@github.com:o/r main
ssh://git@github.com/o/r@v1 ssh://git@github.com/o/r v1
ssh://git@github.com/o/r ssh://git@github.com/o/r main
https://me:key@host/o/r@v1 https://me:key@host/o/r v1
github.com/o/r@v1 https://github.com/o/r v1
SPECS

# ---- the manifest -------------------------------------------------------------
mkdir -p "$tmp/text"
{
  printf '# the app\nname = "app"   # its name\n\n[dependencies]\n# pinned for a bug\n'
  printf '%s  # one\n' "$(dep u1 main)"
  printf '\n# about unstable\n[unstable]\napp = true\n'
} > "$tmp/text/kai.toml"
awk -v new="$(dep vl v0.9.0)" '{ print } /^u1 = / { print new }' "$tmp/text/kai.toml" > "$tmp/text.want"
kai_in text add "$tmp/vl@v0.9.0"
check "add keeps comments and order" cmp -s "$tmp/text/kai.toml" "$tmp/text.want"
kai_in text add "$tmp/vl@v0.10.0"
check "add of a known name changes its ref" holds "$tmp/text/kai.toml" "$(dep vl v0.10.0)"
check "add of a known name does not repeat it" test "$(grep -c '^vl = ' "$tmp/text/kai.toml")" = 1

printf '# top\nname = "app"\n' > "$tmp/text/kai.toml"
kai_in text add "$tmp/vl@v0.9.0"
check "add opens the table when there is none" holds "$tmp/text/kai.lock" 'ref = "v0.9.0"'
check "add without a table keeps comments" holds "$tmp/text/kai.toml" '# top'
printf 'name = "app"\n\n[dependencies.vl]\n# why\nsource = "%s"\nref = "v0.9.0"\n' "$tmp/vl" > "$tmp/text/kai.toml"
kai_in text add "$tmp/vl@v0.10.0"
check "add updates a [dependencies.<name>] table" holds "$tmp/text/kai.lock" 'ref = "v0.10.0"'
check "add keeps the comments of that table" holds "$tmp/text/kai.toml" '# why'
printf 'name = "app"\ndependencies = { u1 = "%s@main" }\n# end\n' "$tmp/u1" > "$tmp/text/kai.toml"
kai_in text add "$tmp/vl@v0.10.0"
check "add beside an inline table keeps its entries" test -n "$(pinned text u1)" -a -n "$(pinned text vl)"

for bad in 'dependencies = "foo"' 'dependencies = 3'; do
  printf 'name = "app"\n%s\n' "$bad" > "$tmp/text/kai.toml"
  cp "$tmp/text/kai.lock" "$tmp/text.lock"
  kai_in text fetch
  check "$bad is an error" test "$rc" -ne 0
  check "$bad keeps the lock" cmp -s "$tmp/text/kai.lock" "$tmp/text.lock"
done

if [ "$fails" -gt 0 ]; then
  echo "kai_pkg: $fails check(s) failed" >&2
  exit 1
fi
echo "kai_pkg: all checks passed"
