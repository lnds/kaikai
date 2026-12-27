#!/bin/sh
# `kai test`, `kai check` and `kai bench` run at most as many compilers at
# once as their job count.
#
# Every compiler a run starts (the per-file checks and the builds) goes
# through a shim kaic2 that logs when it starts and ends and holds each
# check, and each bench build, for a second, so concurrent ones overlap.
# The run must stay within the job count it was given, spelled `-j <n>` or
# `-j<n>`, and reach it; without one, within the default of one job per CPU
# and at most one per 3 GiB of memory.

set -eu

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT INT TERM

# A dev layout whose kaic2 is the shim; `kai` resolves its root from its
# own path, so it is copied, not linked.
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
echo "start \$\$" >> "$log"
case " \$* " in *" --check "*|*" --bench "*) sleep 1 ;; esac
"$ROOT/stage2/kaic2" "\$@"
rc=\$?
echo "end \$\$" >> "$log"
exit \$rc
EOF
chmod +x "$lay/stage2/kaic2"

pkg="$work/pkg"
mkdir -p "$pkg/tests"
printf 'name = "jobs"\nentry = "main.kai"\n' > "$pkg/kai.toml"
printf 'fn main() : Unit / Stdout = Stdout.print("")\n' > "$pkg/main.kai"
for i in 1 2 3 4 5 6; do
  printf 'test "t%s" {\n  assert %s == %s\n}\n' "$i" "$i" "$i" > "$pkg/tests/t${i}_test.kai"
  printf 'check "c%s" with n: Int {\n  n == n\n}\n\nbench "b%s" {\n  %s + 1\n}\n' "$i" "$i" "$i" > "$pkg/p${i}_test.kai"
done

# The most compilers alive at once, from the start/end log.
peak() {
  awk '$1 == "start" { n++; if (n > m) m = n } $1 == "end" { n-- } END { print m + 0 }' "$log"
}

fail=0
peak_seen=0
run() {
  verb="$1"; label="$1 $2"; want="$3"; shift 3
  : > "$log"
  rc=0
  (cd "$pkg" && "$lay/bin/kai" clean > /dev/null 2>&1; KAI_BACKEND=c "$lay/bin/kai" "$verb" "$@") >"$work/out" 2>&1 || rc=$?
  got=$(peak)
  if [ "$rc" -ne 0 ]; then
    echo "  FAIL $label: exited $rc"; tail -5 "$work/out"; fail=$((fail + 1)); return
  fi
  if [ "$got" -gt "$want" ]; then
    echo "  FAIL $label: $got compilers at once, limit $want"; fail=$((fail + 1)); return
  fi
  echo "  ok   $label: at most $got at once (limit $want)"
  peak_seen=$got
}

for verb in test check bench; do
  run "$verb" "-j 2" 2 -j 2
  [ "$peak_seen" -eq 2 ] || { echo "  FAIL $verb -j 2 never ran two at once"; fail=$((fail + 1)); }
done
run test "-j2" 2 -j2
run test "-j 1" 1 -j 1

cpus=$(sysctl -n hw.ncpu 2>/dev/null || nproc)
mem=$(sysctl -n hw.memsize 2>/dev/null || awk '/MemTotal/ { print $2 * 1024 }' /proc/meminfo)
fit=$((mem / (3 * 1024 * 1024 * 1024)))
[ "$fit" -ge 1 ] || fit=1
[ "$fit" -lt "$cpus" ] || fit=$cpus
run test default "$fit"
run check default "$fit"

if [ "$fail" -ne 0 ]; then
  echo "kai-test-jobs FAIL ($fail)"
  exit 1
fi
echo "kai-test-jobs OK"
