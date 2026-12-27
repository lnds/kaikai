#!/bin/sh
# What a run of `kai test` or `kai check` compiles, seen through a shim
# kaic2 that logs every compile and when it ended.
#
# - `--only` checks and builds the files that hold a selected block and no
#   other, for the entry, the package's files and a `./...` walk alike.
# - A build in flight never keeps the other jobs idle: with a slow build
#   ahead of them, every check ends before it does.
# - The coverable lines come from one compile, and from none once kept.

set -eu

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT INT TERM

# `kai` resolves its root from its own path, so it is copied, not linked.
lay="$work/root"
mkdir -p "$lay/stage2" "$lay/bin"
for e in "$ROOT"/*; do
  case "$(basename "$e")" in
    stage2|bin) ;;
    *) ln -s "$e" "$lay/$(basename "$e")" ;;
  esac
done
for e in "$ROOT"/stage2/*; do
  [ "$(basename "$e")" = kaic2 ] || ln -s "$e" "$lay/stage2/$(basename "$e")"
done
cp "$ROOT/bin/kai" "$lay/bin/kai"
log="$work/calls.log"
cat > "$lay/stage2/kaic2" <<EOF
#!/bin/sh
kind=
case " \$* " in
  *" --guard-"*|*" --help "*|*" --backend-tag "*) ;;
  *" --list-coverable "*) kind=coverable ;;
  *" --check "*) kind=check ;;
  *) kind=build ;;
esac
case "\$kind \$*" in build*--test-root*) sleep "\${SLOW_GROUP:-0}" ;; esac
rc=0
"$ROOT/stage2/kaic2" "\$@" || rc=\$?
[ -z "\$kind" ] || echo "\$kind \$*" >> "$log"
exit \$rc
EOF
chmod +x "$lay/stage2/kaic2"

pkg="$work/pkg"
mkdir -p "$pkg/one" "$pkg/two" "$pkg/sub"
printf 'name = "only"\nentry = "main.kai"\n' > "$pkg/kai.toml"
printf 'import one.lib\n\nfn main() : Unit / Stdout = Stdout.print("")\n\ntest "entry" {\n  assert lib.up(1) == 2\n}\n' > "$pkg/main.kai"
printf 'pub fn up(n: Int) : Int = n + 1\n' > "$pkg/one/lib.kai"
for d in one two; do
  for i in 1 2 3; do
    printf 'import one.lib\n\ntest "t" {\n  assert lib.up(%s) > %s\n}\n\ncheck "c" with n: Int {\n  lib.up(n) == n + 1\n}\n' "$i" "$i" > "$pkg/$d/${d}${i}_test.kai"
  done
done
printf 'name = "sub"\n' > "$pkg/sub/kai.toml"
printf 'test "s" {\n  assert true\n}\n' > "$pkg/sub/s_test.kai"

fail=0
bad() { echo "  FAIL $1"; fail=$((fail + 1)); }
kai() { (cd "$pkg" && KAI_BACKEND=c XDG_CACHE_HOME="$work/cache" "$lay/bin/kai" "$@") > "$work/out" 2> "$work/err"; }

# The files a compile names as its root or as a grouped file.
compiled() { grep -oE 'main\.kai|(one|two)[0-9](_test)?|s_test' "$log" | sed 's/_test$//' | sort -u | tr '\n' ' '; }
fresh() { rm -rf "$work/cache"; : > "$log"; }

expect_only() { # label, files compiled, verb args...
  label="$1"; want="$2"; shift 2
  fresh
  kai "$@" || { bad "$label: exit $?"; tail -5 "$work/err"; return; }
  got="$(compiled)"
  if [ "$got" = "$want" ]; then echo "  ok   $label"; else bad "$label: compiled '$got', want '$want'"; fi
}

expect_only "one block of one file" "two2 " test --json --only 'two/two2_test.kai:t' .
expect_only "two files of one directory" "one1 one3 " test --only 'one/one1_test.kai:t' --only 'one/one3_test.kai:t' .
expect_only "the entry" "main.kai " test --json --only 'main.kai:entry' .
expect_only "a property check" "one2 " check --json --only 'one/one2_test.kai:c' .
expect_only "one package of a walk" "s " test --json --only 'sub/s_test.kai:s' ./...

fresh
if kai test --only 'two/nothing_test.kai:t' .; then bad "an --only that names no file passed"; fi
grep -q 'no test matched --only' "$work/err" || bad "an --only that names no file is not reported"
[ -s "$log" ] && bad "an --only that names no file compiled something"

fresh
SLOW_GROUP=3 kai test -j 2 . || { bad "whole run: exit $?"; tail -5 "$work/err"; }
last="$(grep -n '^check ' "$log" | tail -1 | cut -d: -f1)"
group="$(grep -n -- '--test-root' "$log" | head -1 | cut -d: -f1)"
if [ "$(grep -c '^check ' "$log")" -eq 6 ] && [ -n "$group" ] && [ "$(sed -n "1,${group}p" "$log" | grep -c '^check ')" -ge 3 ]; then
  echo "  ok   checks go on beside a slow build"
else
  bad "a slow build held the checks (group build ended at line ${group:-none}, last check at line $last)"
fi

fresh
sleep 3
kai test --json --coverage --only 'two/two1_test.kai:t' . || bad "coverage run: exit $?"
grep -q '"type":"coverable","lines":{"main.kai":' "$work/out" || bad "no coverable record"
grep '"type":"coverable"' "$work/out" > "$work/first"
[ "$(grep -c '^coverable' "$log")" -eq 1 ] || bad "the coverable lines took $(grep -c '^coverable' "$log") compiles"
kai test --json --coverage --only 'two/two2_test.kai:t' . || bad "second coverage run: exit $?"
grep '"type":"coverable"' "$work/out" | cmp -s - "$work/first" || bad "the kept coverable lines differ"
[ "$(grep -c '^coverable' "$log")" -eq 1 ] || bad "kept coverable lines were parsed again"
printf 'pub fn up(n: Int) : Int {\n  let m = n\n  m + 1\n}\n' > "$pkg/one/lib.kai"
kai test --json --coverage --only 'two/two2_test.kai:t' . || bad "third coverage run: exit $?"
grep -q '"one/lib.kai":\[2,3\]' "$work/out" || bad "an edit left stale coverable lines"

if [ "$fail" -ne 0 ]; then
  echo "kai-test-only FAIL ($fail)"
  exit 1
fi
echo "kai-test-only OK"
