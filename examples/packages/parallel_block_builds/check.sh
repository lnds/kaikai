#!/bin/sh
# examples/packages/parallel_block_builds — `kai check` and `kai bench` build
# as `kai test` does: ahead and in parallel, yet a run reads the same at any
# job count, each file reports what it reports when run alone, and `--only`
# and `--json` select and record blocks by the same ids. A bench file starts
# only once every build is over, and is a binary of its own.

set -eu

DIR="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$DIR/../../.." && pwd)"
KAI="$ROOT/bin/kai"

TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT INT TERM

fail() { echo "parallel_block_builds: FAIL — $1" >&2; exit 1; }

mk_pkg() {
  mkdir -p "$TMP/$1/sub"
  printf 'name = "%s"\nedition = "hanga-roa"\n' "$1" > "$TMP/$1/kai.toml"
  printf 'pub fn doble(n: Int) : Int = n * 2\n' > "$TMP/$1/ops.kai"
}

# Run `kai <args>` in package $1 into $TMP/out and $TMP/err; the status in $rc.
run() {
  pkg="$1"; shift
  rc=0
  (cd "$TMP/$pkg" && "$KAI" "$@" > "$TMP/out" 2> "$TMP/err") || rc=$?
}

# The same at -j 1 and -j 4: both must agree byte for byte, measured times aside.
same() {
  pkg="$1"; verb="$2"; shift 2
  for j in 1 4; do
    run "$pkg" "$verb" -j "$j" "$@"
    sed 's/"duration_ms":[0-9]*/"duration_ms":0/g' "$TMP/out" > "$TMP/out.$j"
    cp "$TMP/err" "$TMP/err.$j"
    echo "$rc" > "$TMP/rc.$j"
  done
  for f in rc out err; do
    cmp -s "$TMP/$f.1" "$TMP/$f.4" || { diff "$TMP/$f.1" "$TMP/$f.4" >&2; fail "kai $verb $*: $f differs between -j 1 and -j 4"; }
  done
}

# 1 — checks: three files of one directory and one of another, the second and
# third with a property that does not hold. Their values come from one sequence
# per file, so a shared binary must start it again for each.
mk_pkg props
printf 'fn main() : Int = 0\n\ncheck "entry" with n: Int {\n  n == n\n}\n' > "$TMP/props/main.kai"
for t in a b c sub/d; do
  name="$(basename "$t")"
  printf 'import ops\n\ncheck "%s sums" with n: Int, s: String {\n  let idle = 1\n  ops.doble(n) == n + n\n}\n' "$name" > "$TMP/props/${t}_test.kai"
done
printf '\ncheck "b small" with xs: [Int], n: Int {\n  n < 20\n}\n' >> "$TMP/props/b_test.kai"
printf '\ncheck "c short" with s: String {\n  string_length(s) < 6\n}\n' >> "$TMP/props/c_test.kai"
same props check .
[ "$rc" -eq 1 ] || fail "a property that does not hold exited $rc; want 1"
grep -q "warning: unused binding" "$TMP/err" || fail "a build's warnings were not replayed"
got="$(sed -n 's/^== kai check //p' "$TMP/err" | tr '\n' ' ')"
[ "$got" = "a_test.kai b_test.kai c_test.kai sub/d_test.kai " ] || fail "the files ran as '$got'"
report() { grep -E '^  [a-z ]+: |checks passed$' "$1" || true; }
report "$TMP/err" > "$TMP/shared"
: > "$TMP/alone"
for f in main a_test b_test c_test sub/d_test; do
  run props check "$f.kai"
  report "$TMP/err" >> "$TMP/alone"
done
grep -q "b small: counterexample at iter" "$TMP/alone" || fail "the failing property had no counterexample"
cmp -s "$TMP/alone" "$TMP/shared" || { diff "$TMP/alone" "$TMP/shared" >&2; fail "a file reported other results in the shared run than alone"; }

# 2 — --json: a record per block, by the ids --only takes, and a summary per binary.
same props check --json .
got="$(sed -n 's/^{"type":"check","id":"\([^"]*\)","file":"[^"]*","line":[1-9][0-9]*,"status":"\([a-z]*\)".*/\1=\2/p' "$TMP/out" | tr '\n' '|')"
want="main.kai:entry=pass|a_test.kai:a sums=pass|b_test.kai:b sums=pass|b_test.kai:b small=fail|c_test.kai:c sums=pass|c_test.kai:c short=fail|sub/d_test.kai:d sums=pass|"
[ "$got" = "$want" ] || fail "--json recorded '$got'"
[ "$(grep -c '^{"type":"summary"' "$TMP/out")" -eq 5 ] || fail "--json did not summarise each file"
[ "$(grep -vc '^{"type":"' "$TMP/out")" -eq 0 ] || fail "--json wrote something besides records to stdout"
grep '"b_test.kai:b small"' "$TMP/out" | grep -q '"message":"counterexample at iter ' || fail "a failed record did not carry the counterexample"

# 3 — --only: the selected blocks alone decide the status; none selected is an error.
same props check --only "a_test.kai:a sums" --only "sub/d_test.kai:d sums" .
[ "$rc" -eq 0 ] || fail "two holding properties selected out of a failing run exited $rc"
[ "$(grep -c ' iter, OK$' "$TMP/err")" -eq 2 ] || fail "--only did not run the two selected blocks alone"
same props check --json --only "c_test.kai:c short" .
[ "$rc" -eq 1 ] && [ "$(grep -c '^{"type":"check"' "$TMP/out")" -eq 1 ] || fail "--json --only did not run the one selected block"
for json in "" --json; do
  # shellcheck disable=SC2086
  run props check $json --only "a_test.kai:nothing" .
  [ "$rc" -eq 1 ] && grep -q "no check matched --only" "$TMP/err" || fail "--only $json matching nothing exited $rc"
done

# 4 — a file that does not build stops the run in its turn, after those before it ran.
cp -R "$TMP/props" "$TMP/stops"
printf '\ncheck "broken" {\n  nope()\n}\n' >> "$TMP/stops/b_test.kai"
same stops check .
[ "$rc" -ne 0 ] || fail "a file that does not build passed"
grep -q "a sums: 100 iter, OK" "$TMP/err" || fail "the file before the error did not run"
if grep -q "c sums" "$TMP/err"; then fail "a file after the error ran"; fi

# 5 — an impl whose law check has no witness says so in its file's turn, shared or not.
mk_pkg laws
cat > "$TMP/laws/a_test.kai" <<'KAI'
protocol Sequence[s: Shape] : Functorial {
  map(xs: s[Int], f: (Int) -> Int) : s[Int]
  foldl(xs: s[Int], init: Int, f: (Int, Int) -> Int) : Int
}

type Box[a] = Full(a)

impl Sequence for Box {
  fn map(xs: Box[Int], f: (Int) -> Int) : Box[Int] = match xs {
    Full(h) -> Full(f(h))
  }
  fn foldl(xs: Box[Int], init: Int, f: (Int, Int) -> Int) : Int = match xs {
    Full(h) -> f(init, h)
  }
}

check "a" {
  true
}
KAI
sed 's/check "a"/check "b"/' "$TMP/laws/a_test.kai" > "$TMP/laws/b_test.kai"
sed 's/check "a"/check "c"/' "$TMP/laws/a_test.kai" > "$TMP/laws/c_test.kai"
same laws check .
[ "$rc" -eq 0 ] || { cat "$TMP/err" >&2; fail "files with an unwitnessed law did not pass"; }
[ "$(grep -c "no witness for \`impl Sequence for Box\`" "$TMP/err")" -eq 3 ] || { cat "$TMP/err" >&2; fail "a skipped law check was not reported once per file"; }

# 6 — bench: with each C compile logged, no file but the first, which builds in
# place, runs before the last build is over; and one binary per file.
mk_pkg timed
for t in a b c; do
  printf 'import fs.file\nimport ops\n\nbench "%s" {\n  let _ = file.append("%s", "run %s\\n")\n  ops.doble(7)\n}\n' "$t" "$TMP/log" "$t" > "$TMP/timed/${t}_test.kai"
done
cat > "$TMP/cc" <<CC
#!/bin/sh
echo cc >> "$TMP/log"
exec cc "\$@"
CC
chmod +x "$TMP/cc"
: > "$TMP/log"
rc=0
(cd "$TMP/timed" && KAI_BENCH_WARMUP=0 KAI_BIN_MEMO=0 CC="$TMP/cc" "$KAI" bench --backend=c -j 4 --iters 1 . > "$TMP/out" 2> "$TMP/err") || rc=$?
[ "$rc" -eq 0 ] || { cat "$TMP/err" >&2; fail "the bench run exited $rc"; }
[ "$(uniq "$TMP/log" | tr '\n' '|')" = "cc|run a|cc|run b|run c|" ] || { uniq "$TMP/log" >&2; fail "a bench ran while a build was in flight"; }
[ "$(sed -n 's/^== kai bench //p' "$TMP/err" | tr '\n' ' ')" = "a_test.kai b_test.kai c_test.kai " ] || fail "the bench files ran out of order"
[ "$(grep -c '^1 benches$' "$TMP/err")" -eq 3 ] || fail "a bench file reported blocks besides its own"

echo "parallel_block_builds: OK"
