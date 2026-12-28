#!/bin/sh
# tests/migrate_fixtures.sh — exercise `kai migrate` against
# examples/migrate/.
#
# Per fixture:
#   1. migrate(input.kai)    == expected.kai   (the rewrite)
#   2. migrate(expected.kai) == expected.kai   (idempotency)
#   3. the output re-parses                    (never emits non-parsing)
# A fixture with a <name>.report.expected file also asserts the
# stderr `manual:` report matches, proving un-migratable changes are
# reported, not silently dropped.
#
# The rewrite runs as `--edition tongariki` (the Err-first origin of the
# Result flip) unless the fixture carries a <name>.edition file naming
# another source edition; the idempotency step re-runs it the way a user's second
# `kai migrate` reaches the compiler — over a package that the first
# run moved to orongo. That gate is what keeps the positional Result
# flip from undoing itself.

set -eu

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
KAIC2="$ROOT/stage2/kaic2"

if [ ! -x "$KAIC2" ]; then
  echo "migrate_fixtures: $KAIC2 not built; run 'make kaic2' first" >&2
  exit 2
fi

fail=0
pass=0
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT INT TERM

for input in "$ROOT"/examples/migrate/*.input.kai; do
  name=$(basename "$input" .input.kai)
  expected="${input%.input.kai}.expected.kai"
  report="${input%.input.kai}.report.expected"
  if [ ! -f "$expected" ]; then
    echo "  SKIP $name — missing $expected"
    continue
  fi

  from=tongariki
  [ ! -f "${input%.input.kai}.edition" ] || from=$(cat "${input%.input.kai}.edition")

  # 1. rewrite matches the golden
  if ! "$KAIC2" --path "$ROOT/stdlib" --migrate --edition "$from" "$input" > "$tmp/out.kai" 2> "$tmp/err"; then
    echo "  FAIL $name — migrate rejected input:"
    sed 's/^/      /' "$tmp/err"
    fail=$((fail + 1)); continue
  fi
  if ! diff -u "$expected" "$tmp/out.kai" > "$tmp/diff"; then
    echo "  FAIL $name — output != expected:"
    sed 's/^/      /' "$tmp/diff"
    fail=$((fail + 1)); continue
  fi

  # 2. idempotency: the second run sees a package the first run moved
  #    to orongo, and must be a byte-for-byte no-op. A `<name>.once`
  #    marker skips it: the fixture's dependency stays unmigrated, so the
  #    migrated use no longer resolves against it.
  if [ -f "${input%.input.kai}.once" ]; then
    echo "  OK   $name"
    pass=$((pass + 1)); continue
  fi
  if ! "$KAIC2" --path "$ROOT/stdlib" --migrate --edition orongo "$expected" > "$tmp/out2.kai" 2> "$tmp/err"; then
    echo "  FAIL $name — migrate rejected expected (idempotency):"
    sed 's/^/      /' "$tmp/err"
    fail=$((fail + 1)); continue
  fi
  if ! diff -u "$expected" "$tmp/out2.kai" > "$tmp/diff"; then
    echo "  FAIL $name — migrate(expected) != expected (idempotency):"
    sed 's/^/      /' "$tmp/diff"
    fail=$((fail + 1)); continue
  fi

  # 3. the migrated output re-parses (never emits non-parsing source)
  if ! "$KAIC2" --tokens "$tmp/out.kai" > /dev/null 2> "$tmp/err"; then
    echo "  FAIL $name — migrated output failed to re-parse:"
    sed 's/^/      /' "$tmp/err"
    fail=$((fail + 1)); continue
  fi

  # 4. optional: the `manual:` report matches the golden
  if [ -f "$report" ]; then
    "$KAIC2" --path "$ROOT/stdlib" --migrate "$input" > /dev/null 2> "$tmp/rep"
    if ! diff -u "$report" "$tmp/rep" > "$tmp/diff"; then
      echo "  FAIL $name — manual report != expected:"
      sed 's/^/      /' "$tmp/diff"
      fail=$((fail + 1)); continue
    fi
  fi

  echo "  OK   $name"
  pass=$((pass + 1))
done

# The bounds rule: migrate-bounds(input) == expected, a second run changes
# nothing, and the result type-checks with no bound left to write.
bounds_case() {
  if "$KAIC2" --path "$ROOT/stdlib" --migrate-bounds "$2" > "$tmp/out.kai" 2> "$tmp/err" \
     && diff -u "$3" "$tmp/out.kai" > "$tmp/diff" \
     && "$KAIC2" --path "$ROOT/stdlib" --migrate-bounds "$3" 2> "$tmp/err" | diff -u "$3" - > "$tmp/diff" \
     && "$KAIC2" --path "$ROOT/stdlib" --check "$3" > /dev/null 2> "$tmp/err"; then
    echo "  OK   bounds/$1"
    pass=$((pass + 1))
  else
    echo "  FAIL bounds/$1:"
    sed 's/^/      /' "$tmp/err" "$tmp/diff"
    fail=$((fail + 1))
  fi
}

for input in "$ROOT"/examples/migrate/bounds/*.input.kai; do
  bounds_case "$(basename "$input" .input.kai)" "$input" "${input%.input.kai}.expected.kai"
done

# Source `kai fmt` would rewrite: an explicit `Type` gives way to the bound,
# and a comment inside the list stays where it is.
cat > "$tmp/unformatted.input.kai" <<'EOF'
pub fn has[t: Type, u: Show](x: t, y: u) : Bool = x == x and y == y

pub fn spread[
  t, # the element, kept
  u
](x: t, y: u) : Int = hash(x)
EOF
cat > "$tmp/unformatted.expected.kai" <<'EOF'
pub fn has[t: Eq, u: Show + Eq](x: t, y: u) : Bool = x == x and y == y

pub fn spread[
  t: Hash, # the element, kept
  u
](x: t, y: u) : Int = hash(x)
EOF
bounds_case unformatted "$tmp/unformatted.input.kai" "$tmp/unformatted.expected.kai"

# The edition gate itself: the Result flip is a tongariki -> orongo
# rewrite, so un-migrated Err-first source must pass through untouched
# when the declared edition is already orongo. Without this the flip
# would run on any input and could never converge.
# Compared against `--fmt` of the same source, not the raw file: both
# paths run the fmt-writer, so this isolates the rewrite from layout.
err_first="$ROOT/examples/migrate/result_ok_first.input.kai"
"$KAIC2" --fmt "$err_first" > "$tmp/orongo.want" 2> /dev/null
if "$KAIC2" --path "$ROOT/stdlib" --migrate --edition orongo "$err_first" > "$tmp/orongo.kai" 2> "$tmp/err"; then
  if diff -u "$tmp/orongo.want" "$tmp/orongo.kai" > "$tmp/diff"; then
    echo "  OK   edition-gate (no Result flip under orongo)"
    pass=$((pass + 1))
  else
    echo "  FAIL edition-gate — Result flip ran under orongo:"
    sed 's/^/      /' "$tmp/diff"
    fail=$((fail + 1))
  fi
else
  echo "  FAIL edition-gate — migrate rejected --edition orongo:"
  sed 's/^/      /' "$tmp/err"
  fail=$((fail + 1))
fi

# Only the real driver resolves --from from kai.toml, which the raw-kaic2
# fixtures above never exercise: run it twice over a package declaring the
# origin edition. Run 1 flips to Ok-first and stamps orongo; run 2 resolves
# --from off the stamped manifest, applies no rule, and must be byte-stable.
KAI="$ROOT/bin/kai"
pkg="$tmp/driver-pkg"
mkdir -p "$pkg"
printf 'name = "repro"\nversion = "0.1.0"\nedition = "tongariki"\n' > "$pkg/kai.toml"
cat > "$pkg/main.kai" <<'EOF'
fn parse(s: String) : Result[String, Int] = Ok(1)

fn main() : Unit / Stdout = match parse("x") {
  Ok(n) -> println("ok")
  Err(e) -> println(e)
}
EOF
if "$KAI" migrate --write "$pkg/main.kai" > /dev/null 2>&1; then
  cp "$pkg/main.kai" "$tmp/driver-after1.kai"
  if "$KAI" migrate --write "$pkg/main.kai" > /dev/null 2>&1; then
    if diff -u "$tmp/driver-after1.kai" "$pkg/main.kai" > "$tmp/diff"; then
      echo "  OK   driver-idempotency (second --write is a no-op)"
      pass=$((pass + 1))
    else
      echo "  FAIL driver-idempotency — second --write flipped the file back:"
      sed 's/^/      /' "$tmp/diff"
      fail=$((fail + 1))
    fi
  else
    echo "  FAIL driver-idempotency — second migrate --write errored"
    fail=$((fail + 1))
  fi
else
  echo "  FAIL driver-idempotency — first migrate --write errored"
  fail=$((fail + 1))
fi

# `kai migrate ./main.kai` must treat the `./`-prefixed path as a FILE, not a
# package spec: the dry-run emits the same rewrite as the bare filename.
dsp="$tmp/dotslash-pkg"
mkdir -p "$dsp"
printf 'name = "repro"\nversion = "0.1.0"\nedition = "tongariki"\n' > "$dsp/kai.toml"
cat > "$dsp/main.kai" <<'EOF'
fn parse(s: String) : Result[String, Int] = Ok(1)

fn main() : Unit / Stdout = match parse("x") {
  Ok(n) -> println("ok")
  Err(e) -> println(e)
}
EOF
( cd "$dsp"
  "$KAI" migrate main.kai   > "$tmp/bare.out"    2>/dev/null
  "$KAI" migrate ./main.kai > "$tmp/dotslash.out" 2>"$tmp/dotslash.err" )
if [ ! -s "$tmp/dotslash.out" ]; then
  echo "  FAIL dotslash-file — migrate ./main.kai produced no output:"
  sed 's/^/      /' "$tmp/dotslash.err"
  fail=$((fail + 1))
elif diff -u "$tmp/bare.out" "$tmp/dotslash.out" > "$tmp/diff"; then
  echo "  OK   dotslash-file (./main.kai == main.kai)"
  pass=$((pass + 1))
else
  echo "  FAIL dotslash-file — ./main.kai != main.kai:"
  sed 's/^/      /' "$tmp/diff"
  fail=$((fail + 1))
fi

# The package-directory case must still resolve: `kai migrate .` and
# `kai migrate ./<pkg>` route through resolve_package_spec to the
# manifest entry point. Both must produce the same rewrite as the file.
( cd "$dsp"; "$KAI" migrate . > "$tmp/dot.out" 2>"$tmp/dot.err" )
if [ ! -s "$tmp/dot.out" ]; then
  echo "  FAIL dot-package — migrate . produced no output:"
  sed 's/^/      /' "$tmp/dot.err"
  fail=$((fail + 1))
elif diff -u "$tmp/bare.out" "$tmp/dot.out" > "$tmp/diff"; then
  echo "  OK   dot-package (migrate . resolves the manifest entry)"
  pass=$((pass + 1))
else
  echo "  FAIL dot-package — migrate . != file rewrite:"
  sed 's/^/      /' "$tmp/diff"
  fail=$((fail + 1))
fi

( cd "$tmp"; "$KAI" migrate ./dotslash-pkg > "$tmp/subpkg.out" 2>"$tmp/subpkg.err" )
if [ ! -s "$tmp/subpkg.out" ]; then
  echo "  FAIL subdir-package — migrate ./dotslash-pkg produced no output:"
  sed 's/^/      /' "$tmp/subpkg.err"
  fail=$((fail + 1))
elif diff -u "$tmp/bare.out" "$tmp/subpkg.out" > "$tmp/diff"; then
  echo "  OK   subdir-package (migrate ./<pkg> resolves the manifest entry)"
  pass=$((pass + 1))
else
  echo "  FAIL subdir-package — migrate ./<pkg> != file rewrite:"
  sed 's/^/      /' "$tmp/diff"
  fail=$((fail + 1))
fi

# With no manifest above the cwd the driver's manifest walk must terminate:
# dirname has a fixed point on relative paths ("." -> "."), so the run is
# bounded to fail rather than wedge CI.
nmp="$tmp/no-manifest"
mkdir -p "$nmp/sub"
printf 'fn main() : Unit = {}\n' > "$nmp/w.kai"
printf 'fn main() : Unit = {}\n' > "$nmp/sub/inner.kai"
BOUND="$ROOT/tools/lib/timeout.sh"
if ( cd "$nmp" &&
     "$BOUND" 30 "$KAI" migrate w.kai --write        > /dev/null 2>&1 &&
     "$BOUND" 30 "$KAI" migrate sub/inner.kai --write > /dev/null 2>&1 &&
     cd sub &&
     "$BOUND" 30 "$KAI" migrate ../w.kai --write     > /dev/null 2>&1 ); then
  echo "  OK   relative-no-manifest (manifest walk terminates)"
  pass=$((pass + 1))
else
  echo "  FAIL relative-no-manifest — driver hung or errored on a relative path with no kai.toml"
  fail=$((fail + 1))
fi

# A hanga-roa package is already Ok-first: the driver must leave its
# Result annotations alone.
hrp="$tmp/hanga-roa-pkg"
mkdir -p "$hrp"
printf 'name = "repro"\nversion = "0.1.0"\nedition = "hanga-roa"\n' > "$hrp/kai.toml"
cp "$ROOT/examples/migrate/result_hanga_roa.input.kai" "$hrp/main.kai"
if ( cd "$hrp" && "$KAI" migrate main.kai > "$tmp/hr.out" 2>/dev/null ) \
   && diff -u "$ROOT/examples/migrate/result_hanga_roa.expected.kai" "$tmp/hr.out" > "$tmp/diff"; then
  echo "  OK   hanga-roa-package (Ok-first source keeps its Result order)"
  pass=$((pass + 1))
else
  echo "  FAIL hanga-roa-package — Result order changed:"
  sed 's/^/      /' "$tmp/diff"
  fail=$((fail + 1))
fi

# A file is typed against its package's migrated files: `main` reads a constant
# another file renames in the same run, and still gains its bound.
bpkg="$tmp/bounds-pkg"
mkdir -p "$bpkg"
printf 'name = "repro"\nversion = "0.1.0"\nedition = "hanga-roa"\n' > "$bpkg/kai.toml"
printf 'pub const limit : Int = 3\n\npub fn shown(x: a) : String = "#{x}"\n' > "$bpkg/lib.kai"
cat > "$bpkg/main.kai" <<'EOF'
import lib

pub fn twice[t](x: t) : String = lib.shown(x) ++ lib.shown(x)

fn main() : Unit / Stdout = Stdout.print(twice(lib.limit))
EOF
if ( cd "$bpkg" && "$KAI" migrate --write . > /dev/null 2> "$tmp/err" ) \
   && grep -qF 'pub fn shown[a: Show](x: a)' "$bpkg/lib.kai" \
   && grep -qF 'pub fn twice[t: Show](x: t)' "$bpkg/main.kai" \
   && grep -qF 'twice(lib.LIMIT)' "$bpkg/main.kai"; then
  echo "  OK   bounds-package (bounds follow the package's own rewrites)"
  pass=$((pass + 1))
else
  echo "  FAIL bounds-package:"
  sed 's/^/      /' "$tmp/err" "$bpkg/lib.kai" "$bpkg/main.kai"
  fail=$((fail + 1))
fi

# A package already at the target edition still gains the bounds it lacks.
printf 'pub fn shown(x: a) : String = "#{x}"\n' > "$bpkg/lib.kai"
if ( cd "$bpkg" && "$KAI" migrate --write lib.kai > /dev/null 2> "$tmp/err" ) \
   && grep -qF 'pub fn shown[a: Show](x: a)' "$bpkg/lib.kai"; then
  echo "  OK   bounds-at-target-edition"
  pass=$((pass + 1))
else
  echo "  FAIL bounds-at-target-edition:"
  sed 's/^/      /' "$tmp/err" "$bpkg/lib.kai"
  fail=$((fail + 1))
fi

if [ "$fail" -gt 0 ]; then
  echo "migrate_fixtures: $pass passed, $fail failed"
  exit 1
fi
echo "migrate_fixtures: $pass passed, 0 failed"
