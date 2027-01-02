#!/bin/sh
# A compiler that crashes, or fails without a word, is reported by every
# command that runs it, on every backend path.
set -u
root="$(cd "$(dirname "$0")/.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT INT TERM
unset KAI_KAIC2 KAI_BACKEND KAI_PROFILE

# An installation whose kaic2 answers the probes and dies on a compile.
mkdir -p "$work/root/bin" "$work/root/stage2"
cp "$root/bin/kai" "$work/root/bin/kai"
ln -s "$root/stdlib" "$work/root/stdlib"
ln -s "$root/stage0" "$work/root/stage0"
for f in "$root"/stage2/*; do
  [ "${f##*/}" = kaic2 ] || ln -s "$f" "$work/root/stage2/"
done
cat > "$work/root/stage2/kaic2" <<SH
#!/bin/sh
case "\$*" in *--backend-tag*|*--builtins*|*--guard-inputs*|*--list*) exec "$root/stage2/kaic2" "\$@" ;; esac
case "\${FAKE_DEATH:-}" in exit) exit 3 ;; esac
kill -SEGV \$\$
SH
chmod +x "$work/root/stage2/kaic2"
printf 'fn main(): Unit / Stdout = Stdout.print("hi")\n' > "$work/hi.kai"

fail=0
# expect <how the death reads> <env> <kai args...>
expect() {
  want="$1"; death="$2"; shift 2
  (cd "$work" && XDG_CACHE_HOME="$work/xdg" FAKE_DEATH="$death" "$work/root/bin/kai" "$@") > "$work/log" 2>&1
  rc=$?
  if [ "$rc" -ne 0 ] && grep -q "kaic2 $want" "$work/log"; then
    echo "  ok   $* ($want)"
  else
    echo "  FAIL $* (status $rc):"; cat "$work/log"; fail=1
  fi
}

for death in signal exit; do
  case "$death" in
    signal) want="was killed by signal 11" ;;
    *) want="exited with status 3" ;;
  esac
  expect "$want" "$death" build --backend=c hi.kai -o hi
  expect "$want" "$death" build --backend=native hi.kai -o hi
  expect "$want" "$death" check hi.kai
done
[ "$fail" -eq 0 ] && echo "test-kaic2-death OK"
exit "$fail"
