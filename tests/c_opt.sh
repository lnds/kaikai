#!/bin/sh
# The optimisation level of the C compile follows KAI_C_OPT when CFLAGS is
# unset: -O0 by default (the debug profile) and under `kai test`, -O2 under
# `--optimized`, `--release` or `KAI_PROFILE`, the value when valid, -O2 again
# for a bad one. An explicit CFLAGS wins over all of them. The fake compiler
# logs every line and forwards to the real `cc`.

set -eu

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
KAI="$ROOT/bin/kai"
# Both outrank the flags under test, and a CI shard exports a level of its own.
unset KAI_C_OPT KAI_NATIVE_OPT KAI_PROFILE CFLAGS
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT INT TERM

real_cc="$(command -v cc)"
cat > "$work/fakecc" <<EOF
#!/bin/sh
echo "\$*" >> "$work/cc.log"
exec "$real_cc" "\$@"
EOF
chmod +x "$work/fakecc"
printf 'fn main() {\n  println("opt")\n}\n' > "$work/hello.kai"
printf 'test "opt" {\n  assert(1 + 1 == 2)\n}\n' > "$work/hello_test.kai"

# The runtime owner object compiles at -O2 whatever the level.
levels() {
  grep -e ' -c ' "$work/cc.log" | grep -v -e RUNTIME_OWNER | grep -o -e ' -O[0-3s]' | sort -u | tr -d ' \n'
}

fail=0
# $1 label, $2 expected level, $3.. the environment of the build.
case_for() {
  label="$1"; want="$2"; shift 2
  : > "$work/cc.log"
  (cd "$work" && env "$@" CC="$work/fakecc" KAI_BIN_MEMO=0 XDG_CACHE_HOME="$work/cache-$label" \
    "$KAI" build --backend=c hello.kai -o "$work/out-$label" >/dev/null) \
    || { echo "c-opt FAIL ($label): build failed"; fail=1; return; }
  got="$(levels)"
  [ "$got" = "$want" ] || { echo "c-opt FAIL ($label): compiled at '$got', wanted '$want'"; fail=1; }
}

case_for default -O0 KAI_C_OPT=
case_for profile -O2 KAI_PROFILE=optimized
case_for profile-level -O1 KAI_PROFILE=optimized KAI_C_OPT=1
case_for level -O1 KAI_C_OPT=1
case_for zero -O0 KAI_C_OPT=0
case_for bad -O2 KAI_C_OPT=fast
case_for cflags -O1 KAI_C_OPT=0 "CFLAGS=-std=c99 -O1"

# `kai build --debug` compiles the program at -O0.
: > "$work/cc.log"
(cd "$work" && env CC="$work/fakecc" KAI_BIN_MEMO=0 XDG_CACHE_HOME="$work/cache-debug" \
  "$KAI" build --backend=c --debug hello.kai -o "$work/out-debug" >/dev/null) \
  || { echo "c-opt FAIL (debug): build failed"; fail=1; }
[ "$(levels)" = -O0 ] || { echo "c-opt FAIL (debug): --debug compiled at '$(levels)'"; fail=1; }

# The profile holds wherever its flag sits, and the last one wins.
# $1 the wanted level, $2.. the command line.
profile_for() {
  want="$1"; shift
  : > "$work/cc.log"
  (cd "$work" && env CC="$work/fakecc" KAI_BIN_MEMO=0 XDG_CACHE_HOME="$work/cache-$(echo "$*" | tr -c 'a-z0-9\n' '_')" \
    "$KAI" "$@" >/dev/null) || { echo "c-opt FAIL ($*): kai failed"; fail=1; }
  [ "$(levels)" = "$want" ] || { echo "c-opt FAIL ($*): compiled at '$(levels)', wanted '$want'"; fail=1; }
}
profile_for -O0 build hello.kai --backend=c --debug -o out1
profile_for -O0 build -o out2 --debug hello.kai --backend=c
profile_for -O0 build --backend c --debug -o out3 hello.kai
profile_for -O2 build --backend=c --debug --release hello.kai -o out4
profile_for -O0 run --backend c --debug hello.kai
profile_for -O2 run --backend c --release hello.kai
profile_for -O2 build --backend=c --optimized hello.kai -o out5
profile_for -O2 run --backend c --optimized hello.kai
profile_for -O0 run --backend c hello.kai --release

# `kai test` defaults the level to -O0 for the program it builds.
: > "$work/cc.log"
(cd "$work" && env CC="$work/fakecc" KAI_BIN_MEMO=0 KAI_BACKEND=c XDG_CACHE_HOME="$work/cache-test" \
  "$KAI" test hello_test.kai >/dev/null) || { echo "c-opt FAIL (test): kai test failed"; fail=1; }
[ "$(levels)" = -O0 ] || { echo "c-opt FAIL (test): kai test compiled at '$(levels)'"; fail=1; }

[ "$fail" = 0 ] && echo "c-opt OK"
exit "$fail"
