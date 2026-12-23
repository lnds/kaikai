#!/bin/sh
# Whether kaic2 has the native backend is a property of kaic2: from an empty
# cache, whatever the first build asks for, that build and every later one use
# the native backend, and a stored answer is one every build may read. On a
# kaic2 without libLLVM each of them falls back to C, with its note. The
# checkout's kaic2 runs behind a wrapper that logs every invocation.

set -eu

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT INT TERM

unset KAI_BACKEND KAI_BUILD_MODE KAI_NATIVE_OPT KAI_NATIVE_CORE_OBJ KAI_NATIVE_TARGET \
  KAI_NATIVE_MODULAR KAI_NATIVE_MODULAR_CACHE_DIR KAI_CORE_CACHE_DIR KAI_BIN_MEMO

D="$WORK/dev"
mkdir -p "$D/bin" "$D/stage0" "$D/stage2"
cp "$ROOT/bin/kai" "$D/bin/kai"
for f in stdlib EDITION VERSION; do ln -s "$ROOT/$f" "$D/$f"; done
for f in "$ROOT"/stage0/*; do ln -s "$f" "$D/stage0/"; done
for f in "$ROOT"/stage2/*; do [ "$(basename "$f")" = kaic2 ] || ln -s "$f" "$D/stage2/"; done
cat > "$D/stage2/kaic2" <<SH
#!/bin/sh
echo "\$*" >> "\$PROBE_LOG"
exec "$ROOT/stage2/kaic2" "\$@"
SH
chmod +x "$D/stage2/kaic2"
printf 'fn main() : Unit / Console = println("ran")\n' > "$WORK/h.kai"

if "$ROOT/tools/kaic2-native-capable.sh" "$ROOT/stage2/kaic2"; then want=native; else want=c; fi

# Each run keeps its cache, its output and its log in a directory of its own.
start() {
  run="$WORK/$1"
  mkdir "$run"
  cp "$WORK/h.kai" "$run/h.kai"
}
fail() { echo "wrapper_backend_per_mode FAIL — $1"; cat "$run/err"; exit 1; }

# $1: build kind, $2: label.
build() {
  knob=PROBE_NONE=1 flag=
  case "$1" in
    debug | release) flag="--$1" ;;
    no-core-object) knob=KAI_NATIVE_CORE_OBJ=0 ;;
  esac
  : > "$run/log"
  rm -f "$run/h"
  # shellcheck disable=SC2086
  (cd "$run" && env XDG_CACHE_HOME="$run/cache" PROBE_LOG="$run/log" "$knob" \
    "$D/bin/kai" build $flag h.kai -o h) > /dev/null 2> "$run/err" || fail "$2: the build failed"
  [ "$("$run/h")" = ran ] || fail "$2: the binary did not run"
  notes="$(grep -c 'native backend unavailable' "$run/err" || true)"
  natives="$(grep -c -e '--emit=native' "$run/log" || true)"
  if [ "$want" = native ]; then
    [ "$notes" = 0 ] || fail "$2: the build says kaic2 has no native backend"
    [ "$natives" -ge 1 ] || fail "$2: the build did not use the native backend"
  else
    [ "$notes" = 1 ] || fail "$2: want one fallback note, got $notes"
    [ "$natives" = 0 ] || fail "$2: a kaic2 without libLLVM was asked for a native object"
  fi
}

KINDS="default debug release no-core-object"

# $1: the kind of the first build from an empty cache.
first_then_each() {
  start "$1"
  build "$1" "$1 first"
  answers="$(find "$run/cache" -name 'native-backend-*' | wc -l | tr -d ' ')"
  [ "$answers" = 1 ] || fail "$1 first: want one stored answer, got $answers"
  for next in $KINDS; do
    [ "$next" = "$1" ] || build "$next" "$next after $1"
  done
}

# An answer an older kai stored under its own name is not read.
stale_answer() {
  start stale
  build default "before the stale answer"
  new="$(find "$run/cache" -name 'native-backend-*')"
  stale="$(dirname "$new")/backend-tag-${new##*/native-backend-}"
  if [ "$want" = native ]; then printf none > "$stale"; else printf llvm > "$stale"; fi
  rm "$new"
  printf 'fn main() : Unit / Console { println("ran") }\n' > "$run/h.kai"
  build default "with a stale answer"
}

# kai keeps the answer only of a kaic2 written more than two seconds ago.
sleep 4
pids=
for first in $KINDS; do
  first_then_each "$first" &
  pids="$pids $!"
done
stale_answer &
pids="$pids $!"
rc=0
for pid in $pids; do wait "$pid" || rc=1; done
[ "$rc" = 0 ] || exit 1

echo "wrapper_backend_per_mode OK — every build kind, first or later, uses the $want backend"
