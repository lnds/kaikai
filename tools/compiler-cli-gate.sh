#!/usr/bin/env bash
# tools/compiler-cli-gate.sh — what kaic2 answers on the surfaces no fixture
# directory covers: dumps, queries, batch and cache modes, and the JSON
# verdicts of a program whose error sits in an imported module.
#
# Environment: KAIC2 (the compiler; default stage2/kaic2), STDLIB.

set -u
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
KAIC2="${KAIC2:-$ROOT/stage2/kaic2}"
STDLIB="${STDLIB:-$ROOT/stdlib}"
EDITION="$(cat "$ROOT/EDITION")"
W="$(mktemp -d)"
trap 'rm -rf "$W"' EXIT INT TERM

[ -x "$KAIC2" ] || { echo "compiler-cli: no compiler at $KAIC2 (build it: make kaic2)" >&2; exit 2; }

k() { "$KAIC2" --edition "$EDITION" --path "$STDLIB" "$@"; }
fail=0
ok() { echo "compiler-cli OK $1"; }
bad() { echo "compiler-cli FAIL $1"; shift; printf '%s\n' "$@" | head -20; fail=1; }
# want <name> <text> <needle>...: every needle is in the text
want() {
  local name="$1" text="$2" n; shift 2
  for n in "$@"; do
    case "$text" in *"$n"*) ;; *) bad "$name (missing: $n)" "$text"; return ;; esac
  done
  ok "$name"
}
# lack <name> <text> <needle>: the needle is not in the text
lack() { case "$2" in *"$3"*) bad "$1 (unexpected: $3)" "$2" ;; *) ok "$1" ;; esac; }

# ---- --dump-typed reaches what a region, a handler and a unit literal hold
cat > "$W/typed.kai" <<'K'
unit m
effect Ask { ask() : Int }
fn held() : Int = handle { Ask.ask() + 41 } with Ask { ask(resume) -> resume(42) }
fn main() : Int = region { held() + 43 }
K
want "dump-typed descends" "$(k --dump-typed "$W/typed.kai" 2>&1)" "int 41 : Int" "int 42 : Int" "int 43 : Int"

# ---- --dump-mono lists the root file's calls only, under the emitted names
cat > "$W/lib.kai" <<'K'
pub fn idg[t](x: t) : t = x
pub const C : Int = idg(5)
K
cat > "$W/mono.kai" <<'K'
import lib
unit m
fn tagv[t: Show](x: t) : String = show(x)
fn main() : Unit / Stdout = Stdout.print("#{lib.C} #{tagv(1.0<m>)}")
K
mono="$(k --dump-mono-out "$W/mono.kai" 2>&1)"
lack "dump-mono skips an imported constant" "$mono" "idg@"
want "dump-mono names the specialisation as emitted" "$mono" "tagv__mono__Real_U_m"

# ---- --dump=evidence-obligations walks lambdas and regions
cat > "$W/ev.kai" <<'K'
effect Log { note(m: String) : Unit }
fn in_lambda() : Unit / Log = { let f = () => Log.note("x"); f() }
fn in_region() : Unit / Log = region { Log.note("z") }
fn main() : Unit = handle { in_lambda(); in_region() } with Log { note(m, resume) -> resume(()) }
K
ev="$(k --dump=evidence-obligations "$W/ev.kai" 2>&1)"
want "evidence walks a lambda" "$(printf '%s\n' "$ev" | sed -n '/fn in_lambda/,/^fn in_region/p')" "Log  (via note)"
want "evidence walks a region" "$(printf '%s\n' "$ev" | sed -n '/fn in_region/,/^fn main/p')" "Log  (via note)"

# ---- --holes: a candidate that fails to unify leaves nothing behind
cat > "$W/holes.kai" <<'K'
type Wanted = Wanted(Int)
fn cand_ok[b](x: Wanted, y: b) : Int = 1
fn use_it(f: (Wanted, Bool) -> Int) : Wanted = Wanted(1)
fn cand_bad[a](x: a, y: a) : Int = 1
fn main() : Unit / Stdout {
  let _r : Wanted = ?
  print("x")
}
K
want "holes keep a generic candidate" "$(k --holes "$W/holes.kai" 2>&1)" "use_it(cand_ok)"

# ---- a local read beside a borrowed parameter does not cost the borrow
cat > "$W/borrow.kai" <<'K'
type P = Red | Green | Node(P, P)
fn beside(p: P, q: Array[Int]) : Int = match p { Red -> array_length(q)  _ -> 0 }
fn named(p: P) : String = match p { Red -> "red"  _ -> "other" }
fn main() : Unit / Stdout + Mutable {
  let p = Node(Red, Green)
  print("#{beside(p, array_make(3, 0))} #{named(p)} #{named(p)}")
}
K
kir="$(k --emit=kir "$W/borrow.kai" 2>/dev/null)"
want "borrow beside a lent local" "$(printf '%s\n' "$kir" | grep 'fn kaiu_borrow__beside')" "&p"
want "borrow beside a string literal" "$(printf '%s\n' "$kir" | grep 'fn kaiu_borrow__named')" "&p"

# ---- --diags-json carries the diagnostics of an imported module
printf 'pub fn f() : String = "open\n' > "$W/lexbad.kai"
printf 'pub fn f() : Int = 1\n\npub fn f() : Int = 2\n' > "$W/dup.kai"
for m in lexbad dup; do printf 'import %s\nfn main() : Int = 0\n' "$m" > "$W/use_$m.kai"; done
want "diags-json lexical error in an import" "$(k --diags-json "$W/use_lexbad.kai" 2>/dev/null)" "unterminated string"
want "diags-json duplicate fn in an import" "$(k --diags-json "$W/use_dup.kai" 2>/dev/null)" '"severity": "error"'
cat > "$W/halt.kai" <<'K'
type P = { x: Int, y: Int }
type F = { f: (Int) -> Int / e }
fn main() : Int { let p = P { 1 + 1 }; p.x }
K
want "diags-json keeps both errors of a positional-record halt" "$(k --diags-json "$W/halt.kai" 2>/dev/null)" "row variable" "P"

# ---- a module with an error is not cached as sound
printf '#[doc("one")]\n\n#[doc("two")]\n\n#[doc("f")]\npub fn f() : Int = 1\n' > "$W/twodocs.kai"
printf 'import twodocs\nfn main() : Int = twodocs.f()\n' > "$W/use_twodocs.kai"
mkdir -p "$W/uc"
for n in first second; do
  if out="$(k --user-cache --user-cache-dir "$W/uc" "$W/use_twodocs.kai" 2>&1 >/dev/null)"; then
    bad "doc error reported on the $n build" "$out"
  else
    want "doc error reported on the $n build" "$out" 'second module-level `#[doc(...)]`'
  fi
done

# ---- a temp file another publisher holds is left alone. A directory in the
# way of the entry makes the rename fail, which shows the temp name in use.
printf 'pub fn f() : Int = 1\n' > "$W/shared.kai"
printf 'import shared\nfn main() : Int = shared.f()\n' > "$W/use_shared.kai"
mkdir -p "$W/uc2"
publish() { k --user-cache --user-cache-dir "$W/uc2" "$W/use_shared.kai" > /dev/null 2>&1; }
publish
blob="$(find "$W/uc2" -type f ! -name '*.tmp' | head -1)"
rm "$blob"; mkdir "$blob"; : > "$blob/x"
publish
tmp="$(find "$W/uc2" -type f -name '*.tmp' | head -1)"
tmp="${tmp:-$blob.0.tmp}"
rm -r "$blob"; printf 'held' > "$tmp"
publish
if [ "$(cat "$tmp" 2>/dev/null)" = held ] && [ -f "$blob" ]; then
  ok "cache publishes past a held temp file"
else
  bad "cache publishes past a held temp file" "$(ls "$W/uc2")"
fi

# ---- a malformed batch line stops the batch
printf 'a.kai out.c\n' > "$W/list"
if out="$(k --batch-list "$W/list" 2>&1)"; then
  bad "batch list without a tab is refused" "$out"
else
  want "batch list without a tab is refused" "$out" 'found `a.kai out.c`'
fi

# ---- an FFI header that cannot be written is an error
printf 'extern "C" type V = { x: I32 }\nextern "C" fn f(v: V) : Int / Ffi\nfn main() : Int / Ffi = f(V { x: 1 })\n' > "$W/ffi.kai"
if out="$(k --ffi-header-out "$W/none/kai_ffi.h" "$W/ffi.kai" 2>&1 >/dev/null)"; then
  bad "unwritable FFI header is an error" "$out"
else
  want "unwritable FFI header is an error" "$out" "cannot write the FFI header"
fi

# ---- the tail-call report names a function as its source does
sed 's/count_down/parse__head/g' > "$W/tail.kai" <<'K'
fn count_down(n: Int, acc: Int) : Int
  ensures result >= 0
{ if n == 0 { acc } else { count_down(n - 1, acc + 1) } }
fn main() : Unit / Stdout = Stdout.print("#{count_down(3, 0)}")
K
want "tail report keeps a double underscore" "$(k "$W/tail.kai" 2>&1 >/dev/null)" '`parse__head`'

[ $fail = 0 ] && echo "compiler-cli OK" || echo "compiler-cli FAILED" >&2
exit $fail
