#!/bin/sh
# The memo of `kai run`'s binaries hands back the binary a build would
# produce, and misses whenever an input of the build changed: a source the
# entry imports, a flag, the build mode, the `KAI` environment. A hit
# prints the compiler's diagnostics as the build did, and a run that asks
# for cache statistics always compiles.
#
# Every compiler `kai run` starts goes through a shim that logs the builds
# it really runs. Each scenario runs with the memo on and then off (the
# oracle): outputs and statuses must be identical, and a change to any
# input must rebuild. A warm run with nothing changed builds nothing, also
# when only the program's own arguments differ. A standalone file keeps
# its entries in the shared core cache, a package in its user cache.

set -eu
# The memo is keyed by the profile a flag names against the default one.
unset KAI_PROFILE

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT INT TERM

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
log="$work/builds.log"
cat > "$lay/stage2/kaic2" <<SHIM
#!/bin/sh
case " \$* " in
  *" --guard-inputs "*|*" --guard-core-inputs "*) ;;
  *) echo build >> "$log" ;;
esac
exec "$ROOT/stage2/kaic2" "\$@"
SHIM
chmod +x "$lay/stage2/kaic2"

solo="$work/solo"
mkdir -p "$solo/lib"
printf 'import lib.util\n\nfn main() : Unit / Stdout = Stdout.print(int_to_string(util.add(1, 2)))\n' > "$solo/main.kai"
printf '#[doc("Adds.")]\npub fn add(a: Int, b: Int) : Int = a + b\n' > "$solo/lib/util.kai"

pkg="$work/pkg"
mkdir -p "$pkg"
printf 'name = "runmemo"\nentry = "main.kai"\n' > "$pkg/kai.toml"
printf 'fn main() : Unit / Stdout = Stdout.print("pkg")\n' > "$pkg/main.kai"

fail=0
builds() { if [ -f "$log" ]; then wc -l < "$log" | tr -d ' '; else echo 0; fi; }

# run <label> <memo-mode> <dir> [env...] -- [kai run args...]
run() {
  rl="$1"; rmode="$2"; rdir="$3"; shift 3
  renv=""
  while [ "$1" != "--" ]; do renv="$renv $1"; shift; done
  shift
  : > "$log"
  rrc=0
  # shellcheck disable=SC2086
  (cd "$rdir" && env KAI_BACKEND=c KAI_CORE_CACHE_DIR="$work/core" KAI_BIN_MEMO="$rmode" $renv \
    "$lay/bin/kai" run "$@") > "$work/$rl.out" 2>&1 || rrc=$?
  echo "$rrc" > "$work/$rl.rc"
  builds > "$work/$rl.n"
}

# scenario <label> <min-builds> <dir> [env...] -- [kai run args...]: the
# memo agrees with the oracle; a minimum of 0 means the state was built
# before, so nothing may rebuild.
scenario() {
  label="$1"; min="$2"; shift 2
  run "$label-memo" on "$@"
  run "$label-off" 0 "$@"
  n=$(cat "$work/$label-memo.n")
  if ! cmp -s "$work/$label-memo.out" "$work/$label-off.out" \
     || ! cmp -s "$work/$label-memo.rc" "$work/$label-off.rc"; then
    echo "  FAIL $label: the memoised run differs from the unmemoised one"
    diff "$work/$label-off.out" "$work/$label-memo.out" | head -10
    fail=$((fail + 1))
  elif [ "$min" -eq 0 ] && [ "$n" -ne 0 ]; then
    echo "  FAIL $label: back to a state already built, yet $n builds ran"
    fail=$((fail + 1))
  elif [ "$n" -lt "$min" ]; then
    echo "  FAIL $label: $n builds ran, expected at least $min (a stale hit)"
    fail=$((fail + 1))
  else
    echo "  ok   $label ($n builds ran)"
  fi
}

scenario cold 1 "$solo" -- main.kai
grep -q '^3$' "$work/cold-off.out" || { echo "  FAIL cold: unexpected output"; cat "$work/cold-off.out"; fail=$((fail + 1)); }
scenario warm 0 "$solo" -- main.kai
scenario program-args 0 "$solo" -- main.kai -- x y

printf '#[doc("Adds.")]\npub fn add(a: Int, b: Int) : Int = a * b\n' > "$solo/lib/util.kai"
scenario edit-import 1 "$solo" -- main.kai
grep -q '^2$' "$work/edit-import-memo.out" || { echo "  FAIL edit-import: stale output"; fail=$((fail + 1)); }
printf '#[doc("Adds.")]\npub fn add(a: Int, b: Int) : Int = a + b\n' > "$solo/lib/util.kai"
scenario import-reverted 0 "$solo" -- main.kai

scenario flag-release 1 "$solo" -- --release main.kai
scenario mode-optimized 1 "$solo" -- --optimized main.kai
scenario env-changed 1 "$solo" KAI_MEMO_PROBE=1 -- main.kai
scenario stats 1 "$solo" KAI_CORE_CACHE_STATS=1 -- main.kai
scenario stats-again 1 "$solo" KAI_CORE_CACHE_STATS=1 -- main.kai

printf 'fn main() : Unit / Stdout = {\n  let unused = 3\n  Stdout.print("w")\n}\n' > "$solo/warn.kai"
scenario warning-cold 1 "$solo" -- warn.kai
scenario warning-warm 0 "$solo" -- warn.kai
grep -q 'unused binding' "$work/warning-warm-memo.out" \
  || { echo "  FAIL warning-warm: a hit dropped the compiler's warning"; fail=$((fail + 1)); }
scenario back-to-plain 0 "$solo" -- main.kai

# A loose file's entries may sit in its own bucket under the core cache.
find "$work/core" -path "*/bins/*/bin" -type f | while read -r f; do
  head -c 100 "$f" > "$f.cut" && mv "$f.cut" "$f"
done
scenario truncated-entries 1 "$solo" -- main.kai
scenario truncated-replaced 0 "$solo" -- main.kai

# A module's imports resolve from the entry's directory, not from its
# own: the file the compile read is the input, whatever sits beside the
# importer under the same name.
mkdir -p "$solo/deep"
printf 'import deep.mid\n\nfn main() : Unit / Stdout = Stdout.print(mid.who())\n' > "$solo/nested.kai"
printf 'import leaf\n\n#[doc("Who.")]\npub fn who() : String = leaf.name()\n' > "$solo/deep/mid.kai"
printf '#[doc("Name.")]\npub fn name() : String = "one"\n' > "$solo/leaf.kai"
printf '#[doc("Name.")]\npub fn name() : String = "beside"\n' > "$solo/deep/leaf.kai"
scenario nested-cold 1 "$solo" -- nested.kai
printf '#[doc("Name.")]\npub fn name() : String = "two"\n' > "$solo/leaf.kai"
scenario nested-edited 1 "$solo" -- nested.kai
grep -q '^two$' "$work/nested-edited-memo.out" || { echo "  FAIL nested-edited: a hit ran the binary of the old module"; fail=$((fail + 1)); }

# Past the entries the memo keeps, the oldest entry goes and the digests
# kept beside the entries stay: a warm run still asks the compiler nothing.
many="$work/many"
mkdir -p "$many"
printf 'name = "many"\nentry = "main.kai"\n' > "$many/kai.toml"
i=0
while [ "$i" -lt 25 ]; do
  i=$((i + 1))
  printf 'fn main() : Unit / Stdout = Stdout.print("v%s")\n' "$i" > "$many/main.kai"
  run "many-$i" on "$many" -- main.kai
done
bins=""
kept=0
for b in "$work"/core/*/pkg/*/bins; do
  n="$(find "$b" -mindepth 2 -maxdepth 2 -name meta | wc -l | tr -d ' ')"
  if [ "$n" -gt "$kept" ]; then kept="$n"; bins="$b"; fi
done
[ "$kept" -eq 24 ] || { echo "  FAIL many: $kept entries kept, expected 24"; fail=$((fail + 1)); }
[ -f "$bins/files" ] && [ -n "$(find "$work/core" -name core-sources | head -1)" ] \
  || { echo "  FAIL many: the kept digests were evicted with the entries"; fail=$((fail + 1)); }

# The first run in a package builds the package tools it reports on.
run pkg-warmup 0 "$pkg" -- main.kai
(cd "$pkg" && env KAI_CORE_CACHE_DIR="$work/core" "$lay/bin/kai" clean > /dev/null)
scenario pkg-cold 1 "$pkg" -- main.kai
scenario pkg-warm 0 "$pkg" -- main.kai
ls -d "$work"/core/*/pkg/*/bins/* > /dev/null 2>&1 \
  || { echo "  FAIL pkg: no entry in the package's user cache"; fail=$((fail + 1)); }

# The manifest and the runtime header are link inputs whose digests are
# kept under their state on disk. An edit to either rebuilds, and so does
# a second edit of the same size straight after the first, which a coarse
# clock would not show.
printf 'name = "runmemo"\nentry = "main.kai"\n# a\n' > "$pkg/kai.toml"
scenario manifest-edited 1 "$pkg" -- main.kai
printf 'name = "runmemo"\nentry = "main.kai"\n# b\n' > "$pkg/kai.toml"
scenario manifest-same-size 1 "$pkg" -- main.kai
scenario manifest-warm 0 "$pkg" -- main.kai
printf 'name = "runmemo"\nentry = "main.kai"\n# a\n' > "$pkg/kai.toml"
scenario manifest-reverted 0 "$pkg" -- main.kai

rm "$lay/stage2/runtime.h"
cp "$ROOT/stage2/runtime.h" "$lay/stage2/runtime.h"
printf '/* a */\n' >> "$lay/stage2/runtime.h"
scenario runtime-edited 1 "$solo" -- main.kai
scenario runtime-warm 0 "$solo" -- main.kai
rm "$lay/stage2/runtime.h"
ln -s "$ROOT/stage2/runtime.h" "$lay/stage2/runtime.h"
scenario runtime-restored 0 "$solo" -- main.kai

rm "$lay/stage2/runtime"
cp -R "$ROOT/stage2/runtime" "$lay/stage2/runtime"
printf '/* a */\n' >> "$lay/stage2/runtime/types.h"
scenario runtime-part-edited 1 "$solo" -- main.kai
scenario runtime-part-warm 0 "$solo" -- main.kai
rm -rf "$lay/stage2/runtime"
ln -s "$ROOT/stage2/runtime" "$lay/stage2/runtime"
scenario runtime-part-restored 0 "$solo" -- main.kai

run off 0 "$solo" -- main.kai
if [ "$(cat "$work/off.n")" -lt 1 ]; then
  echo "  FAIL off: KAI_BIN_MEMO=0 reused a binary"; fail=$((fail + 1))
else
  echo "  ok   off (the binary built)"
fi

if [ "$fail" -ne 0 ]; then
  echo "run-memo FAIL ($fail)"
  exit 1
fi
echo "run-memo OK"
