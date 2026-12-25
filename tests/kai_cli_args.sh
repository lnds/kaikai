#!/bin/sh
# tests/kai_cli_args.sh — the kai CLI answers what it was asked: no argument is
# dropped without a word, and a failure below it reaches the user.

set -eu

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
name=kai_cli_args
. "$ROOT/tests/lib/checks.sh"
export KAI_BACKEND="${KAI_BACKEND:-c}"

# ---- kai test ----------------------------------------------------------------
mkdir -p "$tmp/t/sub"
printf 'name = "t"\n' > "$tmp/t/kai.toml"
printf 'name = "sub"\n' > "$tmp/t/sub/kai.toml"
printf 'fn main() : Int = 0\n' | tee "$tmp/t/main.kai" > "$tmp/t/sub/main.kai"
printf 'test "x" { assert true }\ntest "y" { assert true }\n' > "$tmp/t/a_test.kai"
printf 'test "p" { assert true }\ntest "q" { assert true }\n' > "$tmp/t/sub/b_test.kai"
ids() { sed -n 's/^{"type":"test","id":"\([^"]*\)".*/\1/p' "$tmp/out" | LC_ALL=C sort | tr '\n' ' '; }

kai_in t test . --json --list
check "test: options after the spec count" test "$(ids)" = "a_test.kai:x a_test.kai:y "
kai_in t test . --only a_test.kai:x --json
check "test: --only after the spec selects" test "$(ids)" = "a_test.kai:x "
kai_in t test ./... --only sub/b_test.kai:p --json
check "test ./...: --only after the spec selects" test "$(ids)" = "sub/b_test.kai:p "
kai_in t test --json --list --only sub/b_test.kai:p ./...
check "test ./...: --list honours --only" test "$(ids)" = "sub/b_test.kai:p "
kai_in t test --json --list ./...
check "test ./...: ids are relative to the walk's directory" \
  test "$(ids)" = "a_test.kai:x a_test.kai:y sub/b_test.kai:p sub/b_test.kai:q "
for verb in test bench check; do
  kai_in t "$verb" a_test.kai sub/b_test.kai
  check "$verb: a second spec is refused" test "$rc" -eq 2
  check "$verb: and named" holds "$tmp/err" "got also 'sub/b_test.kai'"
done
printf 'bench "b" { 1 + 1 }\n\nfn main() : Int = 0\n' > "$tmp/t/b.kai"
kai_in t bench b.kai --iters 7
check "bench: options after the spec count" holds "$tmp/err" 'b: 7 iter'
for iters in "" 0 abc; do
  kai_in t bench --iters="$iters" b.kai
  check "bench: --iters='$iters' is refused" test "$rc" -eq 2
done
"$KAI" check --help > "$tmp/out"
check "check --help names no variable nothing reads" lacks "$tmp/out" KAI_CHECK_ITERS

# ---- report modes ------------------------------------------------------------
kai_in t build --holes --target=wasm32-wasi main.kai
check "build --holes refuses --target" test "$rc" -eq 2

# ---- kai info ----------------------------------------------------------------
kai_in t info builtins --bogus
check "info builtins: an unknown flag is refused" test "$rc" -eq 2
mkdir -p "$tmp/pages"
printf '# ctl\n\ntag\n\n## One\n\na\001b\033c\n\n## Two\n\ntwo\n' > "$tmp/pages/ctl.md"
export KAIKAI_INFO_PATH="$tmp/pages"
kai_in t info ctl --json
check "info --json: control characters are escaped" holds "$tmp/out" 'a\u0001b\u001bc'
kai_in t info ctl --json --section one --section One
check "info --json: a repeated --section is one section" passed
check "info --json: and is printed" holds "$tmp/out" '"One"'
check "info --json: alone" lacks "$tmp/out" '"Two"'
kai_in t info ctl --json --section One --section Three
check "info --json: a missing section is still an error" failed
unset KAIKAI_INFO_PATH

# ---- kai.toml ----------------------------------------------------------------
mkdir -p "$tmp/late"
{ i=0; while [ "$i" -lt 35 ]; do echo "# line $i"; i=$((i + 1)); done
  printf 'name = "late"\nentry = "start.kai"\n\n[dependencies]\nname = "no"\n'; } > "$tmp/late/kai.toml"
printf 'fn main() : Unit / Stdout = Stdout.print("late")\n' > "$tmp/late/start.kai"
kai_in late run .
check "kai.toml: a late entry is read" holds "$tmp/out" late
check "kai.toml: so is a late name" holds "$tmp/err" "package 'late'"
mkdir -p "$tmp/fmtw"
printf 'name = "w"\n\n[fmt] # narrow\nwidth = 40\n' > "$tmp/fmtw/kai.toml"
printf 'fn main() : Unit / Stdout = Stdout.print("a line longer than forty")\n' > "$tmp/fmtw/main.kai"
kai_in fmtw fmt main.kai
check "kai.toml: a commented [fmt] header is read" test "$(wc -l < "$tmp/fmtw/main.kai")" -gt 1

# ---- help and version --------------------------------------------------------
rc=0
KAIKAI_CACHE="$tmp/somewhere" "$KAI" add --help > "$tmp/out" 2> "$tmp/err" || rc=$?
check "add --help: names the cache in use" holds "$tmp/out" "$tmp/somewhere"
# backend_of <what kaic2 --backend-tag prints> <with the runtime bitcode?>
backend_of() {
  I="$tmp/inst-$2-${1:-none}"
  mkdir -p "$I/bin" "$I/libexec/kaikai" "$I/share/kaikai/stdlib" "$I/share/kaikai/include"
  cp "$KAI" "$I/bin/kai"
  printf '#!/bin/sh\necho "%s"\n' "$1" > "$I/libexec/kaikai/kaic2"
  chmod +x "$I/libexec/kaikai/kaic2"
  [ "$2" = no ] || : > "$I/share/kaikai/include/runtime_llvm.bc"
  XDG_CACHE_HOME="$I/cache" "$I/bin/kai" --version | sed -n 's/^backend: *//p'
}
check "--version: native without the bitcode is native" test "$(backend_of llvm no)" = native
check "--version: a compiler without libLLVM is c" test "$(backend_of "" yes)" = c

# A compiler that cannot be asked about a flag is still handed it.
I="$tmp/mute"
mkdir -p "$I/bin" "$I/libexec/kaikai" "$I/share/kaikai/stdlib"
cp "$KAI" "$I/bin/kai"
cp "$ROOT/tools/kai-pkg/kai-pkg" "$I/libexec/kaikai/kai-pkg" 2>/dev/null || :
cat > "$I/libexec/kaikai/kaic2" <<SH
#!/bin/sh
echo "\$*" >> "$tmp/argv"
[ "\${1:-}" != --help ] || echo "usage: --package-root" >&2
exit 1
SH
chmod +x "$I/libexec/kaikai/kaic2"
mkdir -p "$tmp/ro/core"
tid="$("$I/bin/kai" env KAI_TOOLCHAIN_ID)"
mkdir -p "$tmp/ro/core/$tid"
chmod 555 "$tmp/ro/core/$tid"
: > "$tmp/argv"
(cd "$tmp/late" && KAI_CORE_CACHE_DIR="$tmp/ro/core" "$I/bin/kai" typecheck .) > "$tmp/out" 2> "$tmp/err" || :
chmod 755 "$tmp/ro/core/$tid"
check "an unwritable core cache does not drop --package-root" holds "$tmp/argv" '--package-root /'

# ---- kai doc -----------------------------------------------------------------
mkdir -p "$tmp/doc"
printf 'name = "doc"\n\n[dependencies]\ngone = "file://%s/gone@v1"\n' "$tmp" > "$tmp/doc/kai.toml"
printf '#[doc("mod")]\n\n#[doc("f")]\npub fn f() : Int = 1\n' > "$tmp/doc/mymod.kai"
kai_in doc doc mymod
check "doc: an unresolved dependency is an error" failed
check "doc: and is the one reported" holds "$tmp/err" 'cannot resolve'
check "doc: not a missing module" lacks "$tmp/err" 'no module'
kai_in doc doc Stdout
check "doc: a core effect needs no dependency" passed
printf 'name = "doc"\n' > "$tmp/doc/kai.toml"
printf 'pub fn f( : Int = \n' > "$tmp/doc/bad.kai"
kai_in doc doc bad
check "doc: a module that does not parse is an error" failed
check "doc: and says why" holds "$tmp/err" 'bad.kai:1'
kai_in doc doc mymod
check "doc: a module resolves without noise" test ! -s "$tmp/err"

# ---- kai install <git source> ------------------------------------------------
mkdir -p "$tmp/fake" "$tmp/home"
printf '#!/bin/sh\necho "$*" > "%s"\nexit 1\n' "$tmp/git" > "$tmp/fake/git"
chmod +x "$tmp/fake/git"
while read -r spec url ref; do
  KAIKAI_HOME="$tmp/home" PATH="$tmp/fake:$PATH" "$KAI" install "$spec" > "$tmp/out" 2> "$tmp/err" || :
  check "install $spec" holds "$tmp/git" "--branch $ref $url "
done <<'SPECS'
git@github.com:o/r git@github.com:o/r main
git@github.com:o/r@v1 git@github.com:o/r v1
ssh://git@host/r ssh://git@host/r main
ssh://git@host/r@v1 ssh://git@host/r v1
github.com/o/r@v1 https://github.com/o/r v1
SPECS
mkdir -p "$tmp/at/a@b"
printf 'name = "atb"\n\n[completions] # shells\nfish = "c.fish"\n' > "$tmp/at/a@b/kai.toml"
printf 'fn main() : Int = 0\n' > "$tmp/at/a@b/main.kai"
echo 'complete -c atb' > "$tmp/at/a@b/c.fish"
export KAIKAI_HOME="$tmp/home"
kai_in at install ./a@b
check "install: a directory may hold an '@'" test -x "$tmp/home/bin/atb"
check "install: a commented [completions] header is read" \
  test -f "$tmp/home/share/fish/vendor_completions.d/atb.fish"

finish
