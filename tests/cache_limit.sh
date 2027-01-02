#!/bin/sh
# The shared cache stays under KAI_CACHE_MAX, all compilers and projects
# together, with the least recently used entries going first, and a trim takes
# nothing a running build is using.
#
# Every run points XDG_CACHE_HOME at a scratch dir; the real cache is
# never read or written.

set -eu

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
work="$(mktemp -d)"

# settle [cache-home...]: wait for the detached trims to end. A command that
# starts one returns with `trim-lock` held, so taking the lock is the signal.
settle() {
  for home in "$@"; do
    [ -f "$home/kai/trim-lock" ] || continue
    perl -MFcntl=:flock -e 'open(my $f, ">>", $ARGV[0]) or die "$!\n"; flock($f, LOCK_EX) or die "$!\n"' "$home/kai/trim-lock"
  done
}
trap 'settle "$work/free" "$work/capped" "$work/hot"; rm -rf "$work"' EXIT INT TERM

fail=0
ok() { echo "  ok   $1"; }
bad() { echo "  FAIL $1"; fail=$((fail + 1)); }
check() {
  label="$1"; shift
  if "$@"; then ok "$label"; else bad "$label"; fi
}

export KAI_BACKEND=c KAI_CACHE_TRIM_DAYS=5
unset KAI_CACHE_MAX KAI_CACHE_TRIM || true

# compiler <n>: a checkout of its own whose kaic2 is another compiler to every cache.
compiler() {
  d="$work/cc$1"
  mkdir -p "$d/bin" "$d/stage2" "$d/tools"
  cp "$ROOT/bin/kai" "$d/bin/kai"
  cp "$ROOT/stage2/kaic2" "$d/stage2/kaic2"
  perl -e 'utime($ARGV[0], $ARGV[0], $ARGV[1])' "$((1700000000 + $1))" "$d/stage2/kaic2"
  for f in stage0 stdlib EDITION VERSION tools/kai-pkg stage2/runtime stage2/runtime.h stage2/llvm; do
    ln -s "$ROOT/$f" "$d/$f"
  done
}

project() {
  mkdir -p "$work/p$1"
  printf 'pub fn word() : String = "start"\n' > "$work/p$1/util.kai"
  printf 'import util\nfn main() : Unit / Stdout = Stdout.print("p%s " ++ util.word())\n' "$1" > "$work/p$1/main.kai"
}

edit() { printf 'pub fn word() : String = "%s"\n' "$2" > "$work/p$1/util.kai"; }

# build <compiler> <project> <env...>: build it and check what it prints.
build() {
  cc="$1"; p="$2"; shift 2
  (cd "$work/p$p" && env XDG_CACHE_HOME="$xdg" "$@" "$work/cc$cc/bin/kai" build main.kai -o "$work/out$p") \
    > "$work/build.out" 2>&1 || { echo "build failed:"; cat "$work/build.out"; exit 1; }
}

# The stores the limit counts, in KiB on disk.
taken() {
  n=0
  for s in lto units nativedep core pkg holds cc-id; do
    [ -d "$xdg/kai/$s" ] || continue
    n=$((n + $(find "$xdg/kai/$s" -type f -exec du -k {} + | awk '{s += $1} END {print s + 0}')))
  done
  echo "$n"
}

# under <KiB>: the trim the last build started has brought the cache there.
under() {
  settle "$xdg"
  [ "$(taken)" -le "$1" ]
}

due() { rm -f "$xdg/kai/trim-stamp"; }

# rounds <n> <env...>: after each of n edits to every project, every compiler builds it.
over=0
peak=0
rounds() {
  n_rounds="$1"; shift
  r=0
  while [ "$r" -lt "$n_rounds" ]; do
    r=$((r + 1))
    for p in 1 2 3; do
      edit "$p" "round$r"
      for c in 1 2 3; do
        due
        build "$c" "$p" "$@"
        [ "$("$work/out$p")" = "p$p round$r" ] || bad "p$p built by compiler $c prints $("$work/out$p")"
        [ -z "$limit" ] || under "$limit" || over=$((over + 1))
        settle "$xdg"
        n="$(taken)"
        [ "$n" -le "$peak" ] || peak="$n"
      done
    done
  done
}

for n in 1 2 3; do compiler "$n"; project "$n"; done

xdg="$work/free"
limit=""
rounds 1 KAI_CACHE_MAX=0
free="$peak"
limit=$((free / 2))
mib=$((limit / 1024))
limit=$((mib * 1024))
check "three compilers and three projects leave something to limit ($free KiB)" [ "$mib" -ge 2 ]

xdg="$work/capped"
peak=0
rounds 2 KAI_CACHE_MAX="${mib}M"
check "the cache is under ${mib} MiB after every edit (at most $peak KiB)" [ "$over" -eq 0 ]

# The least recently used go first: of a cache unused for two hours, what a
# build then uses stays, and what is older than the rest goes.
find "$xdg/kai" -type f -exec perl -e '$t = time - 7200; utime($t, $t, @ARGV)' {} +
build 1 1 KAI_CACHE_TRIM=0 KAI_BIN_MEMO=0 KAI_CACHE_MAX=0
mkdir -p "$xdg/kai/core/other/pkg/p"
head -c 3000000 /dev/zero > "$xdg/kai/units/old.o"
head -c 3000000 /dev/zero > "$xdg/kai/core/other/pkg/p/old.kab"
perl -e '$t = time - 10800; utime($t, $t, @ARGV)' "$xdg/kai/units/old.o" "$xdg/kai/core/other/pkg/p/old.kab"
due
build 1 1 KAI_BIN_MEMO=0 KAI_CACHE_MAX="${mib}M"
check "the cache is back under its limit" under "$limit"
check "the least recently used entries went" [ ! -e "$xdg/kai/units/old.o" -a ! -e "$xdg/kai/core/other/pkg/p/old.kab" ]
build 1 1 KAI_BIN_MEMO=0 KAI_UNITS_STATS=1 KAI_CACHE_TRIM=0
check "the last build's objects stayed" grep -q 'compiled=0' "$work/build.out"

# A trim to nothing in the middle of a build: its C compiler, about to link,
# has another build run one and waits for it.
cat > "$work/cc-trims" <<EOF
#!/bin/sh
case " \$* " in
  *" -c "* | *" --version "* | *" -E "* | *" -dM "* | *" -v "*) ;;
  *" -o "*)
    if mkdir "$work/trimming" 2>/dev/null; then
      for a in "\$@"; do
        case "\$a" in "$work/hot/kai/"*.o) echo "\$a" ;; esac
      done > "$work/seen"
      rm -f "$work/hot/kai/trim-stamp"
      (cd "$work/p2" && env -u KAI_BIN_MEMO -u KAI_CACHE_TRIM CC=cc XDG_CACHE_HOME="$work/hot" KAI_CACHE_MAX=1M "$work/cc2/bin/kai" build main.kai -o "$work/nested") > "$work/nested.out" 2>&1
      i=0
      while [ -e "$work/hot/kai/units/old.o" ] && [ "\$i" -lt 100 ]; do sleep 0.1; i=\$((i + 1)); done
      sleep 0.5
    fi ;;
esac
exec cc "\$@"
EOF
chmod +x "$work/cc-trims"
xdg="$work/hot"
build 1 1 KAI_CACHE_TRIM=0 KAI_BIN_MEMO=0 CC="$work/cc-trims"
rm -rf "$work/trimming"
: > "$xdg/kai/units/old.o"
find "$xdg/kai" -type f -exec perl -e '$t = time - 7200; utime($t, $t, @ARGV)' {} +
build 1 1 KAI_CACHE_TRIM=0 KAI_BIN_MEMO=0 CC="$work/cc-trims"
check "the trim ran while the build was linking" [ -d "$work/trimming" -a ! -e "$xdg/kai/units/old.o" ]
check "the link reads an object of the cache" [ -s "$work/seen" ]
check "the trim left it" [ -e "$(head -1 "$work/seen")" ]
check "no claim outlives its build" [ -z "$(ls "$xdg/kai/running")" ]

# A size that is none is said, and the default holds.
due
build 1 1 KAI_CACHE_MAX=lots
check "a bad KAI_CACHE_MAX is reported" grep -q 'KAI_CACHE_MAX=lots is not a size' "$work/build.out"

if [ "$fail" -ne 0 ]; then
  echo "cache-limit FAIL ($fail)"
  exit 1
fi
echo "cache-limit OK"
