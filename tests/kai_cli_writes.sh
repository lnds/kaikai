#!/bin/sh
# tests/kai_cli_writes.sh — a write the kai CLI cannot make is an error, never
# a success: fmt, migrate, mutate, install, its ledger and its completions.

set -eu

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
name=kai_cli_writes
. "$ROOT/tests/lib/checks.sh"
export KAI_BACKEND="${KAI_BACKEND:-c}"

if [ "$(id -u)" = 0 ]; then
  echo "kai_cli_writes: SKIP (root writes where permissions forbid it)"
  exit 0
fi

# ---- fmt ---------------------------------------------------------------------
mkdir -p "$tmp/fmt"
printf 'fn  main( ) : Int   =  0\n' > "$tmp/fmt/main.kai"
chmod 444 "$tmp/fmt/main.kai"
kai_in fmt fmt main.kai
check "fmt: a file it cannot rewrite is an error" failed
check "fmt: the error names the file" holds "$tmp/err" 'cannot write main.kai'

# ---- migrate -----------------------------------------------------------------
mkdir -p "$tmp/mig"
printf 'name = "mig"\nedition = "hanga-roa"\n' > "$tmp/mig/kai.toml"
printf 'const answer : Int = 42\n\nfn main() : Int = answer\n' > "$tmp/mig/main.kai"
chmod 444 "$tmp/mig/main.kai"
kai_in mig migrate --write
check "migrate: a source it cannot rewrite is an error" failed
check "migrate: the package keeps its edition" holds "$tmp/mig/kai.toml" 'edition = "hanga-roa"'
check "migrate: no promotion is announced" lacks "$tmp/err" 'now declares'
chmod 644 "$tmp/mig/main.kai"
chmod 444 "$tmp/mig/kai.toml"
kai_in mig migrate --write
check "migrate: a manifest it cannot stamp is an error" failed
check "migrate: no promotion is announced for it" lacks "$tmp/err" 'now declares'

for shape in 'name = "mig"' '# a package\nname = "mig"   # its name\n\n# deps\n[dependencies]' '[dependencies]'; do
  rm -f "$tmp/mig/kai.toml"
  printf "$shape\n" > "$tmp/mig/kai.toml"
  printf 'const answer : Int = 42\n\nfn main() : Int = answer\n' > "$tmp/mig/main.kai"
  kai_in mig migrate --from hanga-roa --write
  check "migrate: a manifest without an edition gets one" holds "$tmp/mig/kai.toml" 'edition = "orongo"'
  kai_in mig migrate --write
  check "migrate: and the next run knows it" holds "$tmp/err" 'already at edition orongo'
done
kai_in mig migrate --to bogus main.kai
check "migrate: an unknown target edition is an error" failed
check "migrate: the error names both editions" holds "$tmp/err" 'no migration rules for orongo -> bogus'

# ---- mutate ------------------------------------------------------------------
mkdir -p "$tmp/mut"
printf 'name = "mut"\n' > "$tmp/mut/kai.toml"
printf 'pub fn add(a: Int, b: Int) : Int = a + b\n\nfn main() : Unit / Stdout = Stdout.print("#{add(1, 2)}")\n' \
  > "$tmp/mut/main.kai"
cp "$tmp/mut/main.kai" "$tmp/mut.orig"
chmod 444 "$tmp/mut/main.kai"
kai_in mut mutate --module main.kai --oracle true
check "mutate: a mutant it cannot write is an error" test "$rc" -eq 2
check "mutate: and is never a survivor" lacks "$tmp/err" 'SURVIVED'
check "mutate: the original is untouched" cmp -s "$tmp/mut/main.kai" "$tmp/mut.orig"
chmod 644 "$tmp/mut/main.kai"
kai_in mut mutate --module main.kai --limit 1 --oracle 'chmod 444 main.kai; false'
check "mutate: an original it cannot restore is an error" test "$rc" -eq 2
kept="$(sed -n 's/.*the original is in //p' "$tmp/err")"
check "mutate: and the original is where it says" cmp -s "$kept" "$tmp/mut.orig"
case "$kept" in */tmp.*/main.kai) rm -r "${kept%/main.kai}" ;; esac
rm -f "$tmp/mut/main.kai"
cp "$tmp/mut.orig" "$tmp/mut/main.kai"

kai_in mut mutate --module main.kai --oracle true --json
check "mutate --json: a survivor is status 1" test "$rc" -eq 1
check "mutate --json: the tally is on stdout" lacks "$tmp/out" '"survived": 0'
kai_in mut mutate --module main.kai --oracle false --json
check "mutate --json: no survivor is status 0" passed
for limit in 0 "" x; do
  kai_in mut mutate --module main.kai --oracle true --limit="$limit"
  check "mutate: --limit='$limit' is refused" test "$rc" -eq 2
done

# A compiler that lists the sites as text and not as JSON.
D="$tmp/dev"
mkdir -p "$D/bin" "$D/stage2"
for d in stage0 stdlib tools VERSION EDITION; do ln -s "$ROOT/$d" "$D/$d"; done
cp "$KAI" "$D/bin/kai"
cat > "$D/stage2/kaic2" <<SH
#!/bin/sh
case " \$* " in
  *" --mutate-list-json "*) exit 3 ;;
  *" --builtins-doc-json "*) exit 3 ;;
esac
exec "$ROOT/stage2/kaic2" "\$@"
SH
chmod +x "$D/stage2/kaic2"
rc=0
(cd "$tmp/mut" && "$D/bin/kai" mutate --list --json --module main.kai) > "$tmp/out" 2> "$tmp/err" || rc=$?
check "mutate --list --json: a listing the compiler fails is an error" failed
rc=0
"$D/bin/kai" info builtins > "$tmp/out" 2> "$tmp/err" || rc=$?
check "info builtins: a dump the compiler fails is an error" failed
check "info builtins: and prints no empty table" test ! -s "$tmp/out"

# ---- install -----------------------------------------------------------------
P="$tmp/prefix"
export KAIKAI_HOME="$P"
mkdir -p "$tmp/tool" "$P"
printf 'name = "tool"\n\n[completions]\nfish = "tool.fish"\n' > "$tmp/tool/kai.toml"
printf 'fn main() : Unit / Stdout = Stdout.print("tool")\n' > "$tmp/tool/main.kai"
echo 'complete -c tool' > "$tmp/tool/tool.fish"
kai_in tool install .
check "install: works" passed
check "install: places the completion" test -f "$P/share/fish/vendor_completions.d/tool.fish"
cp "$P/.kai-installed" "$tmp/ledger"
rm -f "$P/share/fish/vendor_completions.d/tool.fish"
chmod 555 "$P/share/fish/vendor_completions.d"
kai_in tool install . --force
check "install: a completion it cannot write is not announced" lacks "$tmp/err" 'installed fish completion'
check "install: it is warned about" holds "$tmp/err" 'cannot write fish completion'
chmod 755 "$P/share/fish/vendor_completions.d"

rm -f "$P/bin/tool"
mkdir -p "$P/bin/tool/full"
kai_in tool install . --force
check "install: a binary it cannot place is an error" failed
check "install: the ledger is as it was" cmp -s "$P/.kai-installed" "$tmp/ledger"
check "install: no half-installed binary is left" test -z "$(ls "$P/bin" | grep tmp || :)"
rm -r "$P/bin/tool"
sed 's/"tool"/"other"/' "$tmp/tool/kai.toml" > "$tmp/kai.toml.other"
cp "$tmp/kai.toml.other" "$tmp/tool/kai.toml"
chmod 555 "$P"
kai_in tool install .
chmod 755 "$P"
check "install: a ledger it cannot write is an error" failed
check "install: and the binary is not installed" test ! -e "$P/bin/other"

# A disk that fills while a file is written, as a file size limit.
full_disk() {
  rc=0
  sh -c 'trap "" XFSZ; ulimit -f 1; exec "$1"' _ "$1" > "$tmp/out" 2> "$tmp/err" || rc=$?
}
cat > "$tmp/write.kai" <<KAI
import fs.file

fn main() : Unit / Stdout + File = {
  let text = string.repeat("x", 3500)
  Stdout.print("text #{file.write("$tmp/text", text) |> is_err()}")
  Stdout.print("bytes #{file.write_bytes("$tmp/bytes", string.to_byte_array(text)) |> is_err()}")
}
KAI
"$KAI" build "$tmp/write.kai" -o "$tmp/write" > "$tmp/out" 2> "$tmp/err" || :
full_disk "$tmp/write"
check "file.write: a full disk is an error" holds "$tmp/out" 'text true'
check "file.write_bytes: a full disk is an error" holds "$tmp/out" 'bytes true'

cat > "$tmp/record.kai" <<'KAI'
import cli_layout
import cli_ledger

fn main() : Int / Stdout + Stderr + Env + File + Ffi = {
  let l = cli_layout.Layout { root: "/none", dev: true, kaic2: "", stdlib: "" }
  match cli_ledger.record(l, "new", "src", "ref") {
    Ok(_) -> 0
    Err(rc) -> rc
  }
}
KAI
T="$ROOT/tools/kai"
mkdir -p "$tmp/rec"
cp "$T"/cli_*.kai "$tmp/record.kai" "$tmp/rec/"
rc=0
(cd "$tmp/rec" && CFLAGS="-std=c99 -O0 -w $T/cli_sys.c $T/cli_io.c $T/cli_cache.c $T/cli_budget.c" \
  "$KAI" build --backend=c record.kai -o "$tmp/record") > "$tmp/out" 2> "$tmp/err" || rc=$?
check "ledger: the harness builds" passed
i=0
while [ "$i" -lt 100 ]; do
  printf 'package%03d\t/a/long/enough/source\tlocal\n' "$i"
  i=$((i + 1))
done > "$P/.kai-installed"
cp "$P/.kai-installed" "$tmp/ledger"
full_disk "$tmp/record"
check "ledger: a full disk is an error" failed
check "ledger: a full disk keeps every entry" cmp -s "$P/.kai-installed" "$tmp/ledger"
check "ledger: a full disk leaves no partial file" test -z "$(ls -A "$P" | grep 'kai-installed\.' || :)"

finish
