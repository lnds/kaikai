#!/usr/bin/env bash
# No-starvation gate: a fiber sleeping on the reactor must wake on time while
# CPU-bound fibers keep the scheduler threads busy, which requires the reactor
# to drain its timer wheel on its own thread.
#
# Calibration, why (nthreads - 1) hogs: the scheduler is COOPERATIVE and
# non-preemptive, so a readied sleeper needs a free scheduler thread. With
# every thread pinned (hogs >= nthreads) it waits a full burst however the
# reactor runs. Leaving exactly one thread free isolates the reactor draining
# regardless of what the other threads run.
#
# The gate is the sleeper's measured elapsed, under a generous 4x the requested
# sleep: a slow box still separates ~20ms from a full CPU burst (hundreds of ms).

set -euo pipefail
cd "$(dirname "$0")/.."
ROOT="$(pwd)"
KAI="$ROOT/bin/kai"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

. "$ROOT/tools/lib/timeout.sh"

# A lost wakeup strands the sleeper forever rather than measuring late, so
# every sample is bounded: a wedge fails the bench instead of burning the CI
# job ceiling and reporting `cancelled`. A sample runs ~1s.
RUN_TIMEOUT="${MN_BENCH_RUN_TIMEOUT:-60}"

# Default to min(4, nproc): one hog per scheduler thread except one, plus
# the reactor thread, must fit without oversubscribing the box — otherwise
# the "free" scheduler thread that dispatches the woken sleeper competes for
# a core with the hogs and the sleeper's wake latency inflates under pure
# CPU contention (a scheduling artifact, not reactor starvation). An
# explicit KAI_THREADS still wins for local experiments.
NCPU="$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)"
DEF_NTH=4; [ "$NCPU" -lt 4 ] && DEF_NTH="$NCPU"
NTH="${KAI_THREADS:-$DEF_NTH}"
SLEEP_MS=20
if [ "$NTH" -lt 2 ]; then
  echo "run-mn-reactor-bench: SKIP (needs >=2 threads; box has $NCPU cpu)"
  exit 0
fi

# One CPU hog per scheduler thread except one, so a free thread is always
# available to dispatch the reactor-woken sleeper (see calibration above).
HOGS=$((NTH - 1))
hoglist="$(seq -s, 1 "$HOGS")"

cat > "$TMP/starve.kai" <<EOF
import spawn
import time
fn burn(n: Int, acc: Int) : Int = if n <= 0 { acc } else { burn(n - 1, acc + (n % 7)) }
fn io() : Int / Spawn + Clock = {
  let s = monotonic()
  sleep(millis(${SLEEP_MS}))
  let e = monotonic()
  (instant_to_nanos(e) - instant_to_nanos(s)) / 1000000
}
fn suml(xs: [Int], a: Int) : Int = match xs {
  []        -> a
  [x, ...r] -> suml(r, a + x)
}
fn main() : Int / Spawn + Clock + Stdout = nursery { nur ->
  let io_f = nur.spawn(() => io())
  let fs = [${hoglist}] | (i => nur.spawn(() => burn(400000000, i)))
  let ms = nur.await(io_f)
  let _  = suml(fs | (f => nur.await(f)), 0)
  Stdout.print("#{int_to_string(ms)}")
  0
}
EOF

"$KAI" build "$TMP/starve.kai" -o "$TMP/starve" >/dev/null 2>&1 || { echo "BUILD FAILED"; exit 1; }

# median sleeper-elapsed over 5 runs (odd count: unambiguous median, and a
# startup-transient outlier cannot swing it)
samples=()
for i in 1 2 3 4 5; do
  ec=0
  kai_timeout "$RUN_TIMEOUT" env KAI_THREADS="$NTH" "$TMP/starve" \
    >"$TMP/run.out" 2>/dev/null || ec=$?
  if [ "$ec" = 124 ] || [ "$ec" = 137 ]; then
    echo "run-mn-reactor-bench: FAIL (run $i wedged — no exit within ${RUN_TIMEOUT}s; the sleeper never woke)"
    exit 1
  fi
  if [ "$ec" != 0 ]; then
    echo "run-mn-reactor-bench: FAIL (run $i exited $ec)"
    exit 1
  fi
  samples+=("$(tail -1 "$TMP/run.out")")
done
med=$(printf '%s\n' "${samples[@]}" | sort -n | awk 'NR==3')

echo "reactor bench (KAI_THREADS=$NTH, ${HOGS} hogs): sleeper asked ${SLEEP_MS}ms, measured ${med}ms under CPU load"

# Gate: the sleeper must wake within a small multiple of its request. 4x
# the sleep (80ms for a 20ms sleep) is well above the on-time case (~22ms)
# and far below starvation (a full CPU burst, hundreds of ms).
ceiling=$((SLEEP_MS * 4))
if [ "$med" -le "$ceiling" ]; then
  echo "run-mn-reactor-bench: OK (${med}ms <= ${ceiling}ms — reactor drains under CPU load)"
else
  echo "run-mn-reactor-bench: FAIL (${med}ms > ${ceiling}ms — reactor starves behind CPU work)"
  exit 1
fi
