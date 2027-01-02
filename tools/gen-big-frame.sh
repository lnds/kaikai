#!/bin/sh
# Writes a kaikai program whose recursive function has a frame of about 40 KiB,
# larger than any guard page, and whose recursing path touches only the top of
# it. It recurses on a fiber with three parked fibers' stacks below, until the
# stack ends. Usage: gen-big-frame.sh > big_frame.kai

set -eu

awk 'BEGIN {
  n = 5000
  print "import spawn\nimport time\n"
  print "fn id(x: Int): Int = if x % 7 == 3 { id(x / 2) + 1 } else { x }\n"
  print "fn big(n: Int): Int = if n == 0 {\n  0\n} else if n > 0 {\n  (big(n - 1) * 31 + n) % 1000003\n} else {"
  for (i = 0; i < n; i++) printf "  let a%d = id(n + %d)\n", i, i
  for (k = 0; k * 50 < n; k++) {
    printf "  let s%d = a%d", k, k * 50
    for (i = k * 50 + 1; i < k * 50 + 50; i++) printf " + a%d", i
    printf "\n"
  }
  printf "  s0"
  for (j = 1; j < k; j++) printf " + s%d", j
  print "\n}\n"
  print "fn nap(): Int / Clock = {\n  time.sleep(time.seconds(30))\n  0\n}\n"
  print "fn main(): Unit / Spawn + Stdout + Clock = nursery { n ->"
  print "  let a = n.spawn { nap() }\n  let b = n.spawn { nap() }\n  let c = n.spawn { nap() }"
  print "  Spawn.yield()\n  let f = n.spawn { big(100000) }"
  print "  Stdout.print(\"#{n.await(f) + n.await(a) + n.await(b) + n.await(c)}\")\n}"
}'
