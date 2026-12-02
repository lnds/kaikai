#!/bin/sh
# A `[native]` object and the memoised binary are rebuilt when any file the C
# compile read changes: a unity-build `.c` or a header outside the `include`
# dirs, on every backend, through `kai build` and `kai run`. An unchanged
# source compiles once, and identical sources in two places never share an
# object built from the other's includes.

set -eu

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
KAI="$ROOT/bin/kai"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT INT TERM

export XDG_CACHE_HOME="$work/cache"
fail=0

check() {
  if [ "$2" = "$3" ]; then echo "native-includes OK ($1)"; else echo "native-includes FAIL ($1): want '$3', got '$2'"; fail=1; fi
}

log="$work/compiles.log"
cat > "$work/cc" <<EOF
#!/bin/sh
case " \$* " in *" -MF "*) echo compile >> "$log" ;; esac
exec ${CC:-cc} "\$@"
EOF
chmod +x "$work/cc"
export CC="$work/cc"
compiles() { if [ -f "$log" ]; then wc -l < "$log" | tr -d ' '; else echo 0; fi; }

# package <dir>: a unity build whose result is `inner.c` + `outside/step.h`.
package() {
  mkdir -p "$1/c" "$1/outside" "$1/src"
  printf 'name = "unity"\nentry = "src/main.kai"\n[native]\nsources = ["c/outer.c"]\ninclude = ["c"]\n' > "$1/kai.toml"
  printf '#include <stdint.h>\n#include "inner.c"\n#include "../outside/step.h"\nint64_t unity_value(void) { return inner_value() + STEP; }\n' > "$1/c/outer.c"
  inner "$1" 1
  step "$1" 0
  printf 'extern "C"("unity_value") fn value() : Int / Ffi\n\nfn main() : Unit / Stdout + Ffi = Stdout.print(int_to_string(value()))\n' > "$1/src/main.kai"
}
inner() { printf 'static int64_t inner_value(void) { return %s; }\n' "$2" > "$1/c/inner.c"; }
step() { printf '#define STEP %s\n' "$2" > "$1/outside/step.h"; }

built() { # dir backend [env...]
  d="$1"; b="$2"; shift 2
  (cd "$d" && env "$@" "$KAI" build --backend="$b" -o "$d/out" > "$work/build.log" 2>&1) \
    || { cat "$work/build.log" >&2; echo "build failed"; return 0; }
  "$d/out"
}
ran() { (cd "$1" && "$KAI" run --backend="$2" src/main.kai 2> "$work/run.log") || cat "$work/run.log" >&2; }

printf 'fn main() {\n  println("native")\n}\n' > "$work/probe.kai"
backends="c"
if "$KAI" build --backend=native "$work/probe.kai" -o "$work/probe" > /dev/null 2>&1; then
  backends="c native"
else
  echo "native-includes SKIP (native): this kaic2 has no libLLVM"
fi

for b in $backends; do
  # The characters a dependency list escapes.
  p="$work/$b pkg #1 \$x"
  package "$p"
  check "$b build" "$(built "$p" "$b")" 1
  inner "$p" 2
  check "$b included .c, memo on" "$(built "$p" "$b")" 2
  inner "$p" 3
  check "$b included .c, memo off" "$(built "$p" "$b" KAI_BIN_MEMO=0)" 3
  step "$p" 10
  check "$b header outside include dirs" "$(built "$p" "$b")" 13
  check "$b run" "$(ran "$p" "$b")" 13
  inner "$p" 4
  check "$b run after edit" "$(ran "$p" "$b")" 14
  check "$b build after run" "$(built "$p" "$b" KAI_BIN_MEMO=0)" 14
  before="$(compiles)"
  check "$b unchanged" "$(built "$p" "$b" KAI_BIN_MEMO=0)" 14
  check "$b unchanged compiles nothing" "$(compiles)" "$before"
done

one="$work/one"
two="$work/two"
package "$one"
package "$two"
inner "$two" 7
check "first copy" "$(built "$one" c)" 1
check "same source, other includes" "$(built "$two" c)" 7

exit "$fail"
