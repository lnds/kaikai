#!/bin/sh
# tests/kai_cli_stale.sh — what the kai CLI keeps or shares is never served for
# something else: C objects, test runners, held objects, saves, tokens.

set -eu

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
name=kai_cli_stale
. "$ROOT/tests/lib/checks.sh"
export XDG_CACHE_HOME="$tmp/cache"
backend="${KAI_BACKEND:-c}"

# ---- the include path is part of a C object ----------------------------------
mkdir -p "$tmp/inc/c" "$tmp/inc1" "$tmp/inc2"
echo '#define VAL 111' > "$tmp/inc1/val.h"
echo '#define VAL 222' > "$tmp/inc2/val.h"
printf 'name = "inc"\n\n[native] # vendored C\nsources = ["c/shim.c"]\n' > "$tmp/inc/kai.toml"
printf '#include <stdint.h>\n#include <val.h>\nint64_t my_val(void) { return VAL; }\n' > "$tmp/inc/c/shim.c"
printf 'extern "C" fn my_val() : Int / Ffi\n\nfn main() : Unit / Stdout + Ffi = Stdout.print("#{my_val()}")\n' \
  > "$tmp/inc/main.kai"
for var in C_INCLUDE_PATH CPATH; do
  for memo in 1 0; do
    for n in 1 2 1; do
      rc=0
      (cd "$tmp/inc" && env "$var=$tmp/inc$n" KAI_BIN_MEMO=$memo "$KAI" run --backend="$backend" .) \
        > "$tmp/out" 2> "$tmp/err" || rc=$?
      check "$var=inc$n, memo $memo: the build reads that header" holds "$tmp/out" "$n$n$n"
    done
  done
done

# ---- two test files whose paths flatten to one name ---------------------------
mkdir -p "$tmp/flat/a" "$tmp/flat/tests" "$tmp/flat/src/tests"
printf 'name = "flat"\nentry = "src/main.kai"\n' > "$tmp/flat/kai.toml"
printf 'fn main() : Int = 0\n' > "$tmp/flat/src/main.kai"
printf 'test "slash" { assert true }\n' > "$tmp/flat/a/b_test.kai"
printf 'test "underscore" { assert false }\n' > "$tmp/flat/a_b_test.kai"
printf 'test "root tests" { assert true }\n' > "$tmp/flat/tests/same.kai"
printf 'test "entry tests" { assert true }\n' > "$tmp/flat/src/tests/same.kai"
for try in 1 2 3; do
  KAI_BACKEND="$backend" kai_in flat test -j 4
  check "run $try: the failing file fails the run" failed
  for t in "ok   slash" "FAIL underscore" "ok   root tests" "ok   entry tests"; do
    check "run $try: '$t'" test "$(cat "$tmp/out" "$tmp/err" | grep -cF "$t")" = 1
  done
done

# ---- an emit that fails holds nothing ------------------------------------------
if [ -n "$("$ROOT/stage2/kaic2" --backend-tag 2>/dev/null)" ]; then
  printf 'fn main() : Unit / Stdout = Stdout.print(nope)\n' > "$tmp/bad.kai"
  mkdir -p "$tmp/holds"
  rc=0
  KAI_NATIVE_MODULAR=1 KAI_HOLD_CACHE_DIR="$tmp/holds" "$KAI" build --backend=native "$tmp/bad.kai" -o "$tmp/bad" \
    > "$tmp/out" 2> "$tmp/err" || rc=$?
  check "native: a compile error is an error" failed
  check "native: and leaves no hold behind" test -z "$(ls "$tmp/holds")"
else
  echo "  skip  native holds (kaic2 built without libLLVM)"
fi

# ---- a save during the first run of kai watch ----------------------------------
mkdir -p "$tmp/watch"
cat > "$tmp/watch/w.kai" <<KAI
import os.process

fn main() : Unit / Stdout + Process = {
  Stdout.print("one")
  let _ = process.start("sh", ["-c", "sed -i.bak s/one/two/ '$tmp/watch/w.kai'"]) || process.wait
}
KAI
# Without fswatch on PATH the watcher polls.
bare="$(echo "$PATH" | tr ':' '\n' | while read -r d; do [ -x "$d/fswatch" ] || printf '%s:' "$d"; done)"
PATH="${bare%:}" "$KAI" watch --backend="$backend" "$tmp/watch/w.kai" > "$tmp/out" 2> "$tmp/err" < /dev/null &
watcher=$!
left=60
while [ "$left" -gt 0 ] && lacks "$tmp/out" two && kill -0 "$watcher" 2>/dev/null; do
  sleep 0.5
  left=$((left - 1))
done
kill "$watcher" 2>/dev/null || :
wait "$watcher" 2>/dev/null || :
check "watch: a save made while the program runs is seen" holds "$tmp/out" two

# ---- a build lock that is gone by the time it is looked at -------------------------
# A lock that cannot be created and is not a directory either, as one its holder
# released in between; here it stays that way until it is taken over.
D="$tmp/dev"
mkdir -p "$D/bin" "$D/stage2" "$D/tools/kai-pkg"
for d in stage0 stdlib VERSION EDITION; do ln -s "$ROOT/$d" "$D/$d"; done
for f in "$ROOT"/stage2/kaic2 "$ROOT"/stage2/runtime "$ROOT"/stage2/runtime.h; do ln -s "$f" "$D/stage2/"; done
cp "$KAI" "$D/bin/kai"
cp "$ROOT"/tools/kai-pkg/*.kai "$D/tools/kai-pkg/"
ln -s "$tmp/nowhere" "$D/tools/kai-pkg/kai-pkg.lock"
rc=0
(cd "$tmp/flat" && KAI_BACKEND="$backend" "$D/bin/kai" show) > "$tmp/out" 2> "$tmp/err" || rc=$?
check "helper: a lock released meanwhile is not an uncreatable one" passed
check "helper: and the helper runs" holds "$tmp/out" 'flat'

# ---- a jobserver token another client takes first -------------------------------
cat > "$tmp/token.c" <<C
#include <poll.h>
static int ready(struct pollfd *p, nfds_t n, int t) { (void) p; (void) n; (void) t; return 1; }
#define poll ready
#include "$ROOT/tools/kai/cli_budget.c"
int main(void) {
    int fd[2];
    char auth[64];
    if (pipe(fd) != 0) return 9;
    snprintf(auth, sizeof auth, " -j --jobserver-auth=%d,%d", fd[0], fd[1]);
    setenv("MAKEFLAGS", auth, 1);
    if (kaicli_slot_try("", 1) != 0) return 1;
    if (kaicli_slot_try("", 1) != -1) return 2;
    if (write(fd[1], "+", 1) != 1) return 9;
    return kaicli_slot_try("", 1) >= 0 ? 0 : 3;
}
C
rc=0
cc -w "$tmp/token.c" -o "$tmp/token" > "$tmp/out" 2> "$tmp/err" || rc=$?
check "jobserver: the harness builds" passed
"$tmp/token" & token=$!
left=50
while [ "$left" -gt 0 ] && kill -0 "$token" 2>/dev/null; do sleep 0.1; left=$((left - 1)); done
kill -9 "$token" 2>/dev/null || :
rc=0
wait "$token" 2>/dev/null || rc=$?
check "jobserver: a token taken between poll and read does not block" passed

finish
