#!/bin/sh
# Build-modes acceptance check. Verifies the three native build profiles on the
# panic_trace fixture:
#   --debug   : binary (or its .dSYM) carries DWARF whose line table names
#               the .kai source, AND a panic prints a kaikai-source stack
#               trace naming the .kai file.
#   --release : binary is stripped and measurably smaller than --optimized.
#   --debug   : bounce_stub.kai, whose stubs call user functions, builds
#               and prints its golden output.
#               closure_call_line.kai: a panic under a closure call names
#               the line of the call.
#               todo_line.kai: a `todo!` keeps its line.
#               foreign_copy.kai: a generic of another module is copied for its
#               types, and a panic in the function handed to it names this file.
#               export_from_module: C code of the link reaches an exported fn.
#               The code generator runs at its fast level, and guaranteed tail
#               calls hold there. The entry of a loop carries no line.
#   --optimized : builds and runs.
#   no flag   : is the --debug build (same trace), unless KAI_PROFILE names one.
#
# Usage: check.sh <path-to-bin/kai> [workdir]
# Exits 0 on pass, non-zero on the first failed assertion (with a message).
#
# Skips gracefully (exit 0 with a note) when the native backend is absent
# (a cc-only kaic2): DWARF is a native-only feature, so a C-only build has
# nothing to assert. CI runs this only on the KAI_LLVM=1 native build.
set -eu
unset KAI_PROFILE KAI_NATIVE_OPT KAI_C_OPT

KAI="${1:?usage: check.sh <bin/kai> [workdir]}"
KAI="$(cd "$(dirname "$KAI")" && pwd)/$(basename "$KAI")"
WORK="${2:-$(mktemp -d)}"
HERE="$(cd "$(dirname "$0")" && pwd)"
SRC="$HERE/panic_trace.kai"
mkdir -p "$WORK"
WORK="$(cd "$WORK" && pwd)"

# Sizes compare builds made in the same cache state: a warm build links a
# pruned core, so a shared cache warmed by other builds skews them.
KAI_CORE_CACHE_DIR="$WORK/core-cache"
rm -rf "$KAI_CORE_CACHE_DIR"
export KAI_CORE_CACHE_DIR

fail() { echo "build-modes check FAIL: $1" >&2; exit 1; }

# The machine code of a binary, disassembled, without the line that names the file.
code_of() { # binary out
  objdump -d "$1" >"$2.raw" || fail "objdump cannot disassemble $1"
  grep -v 'file format' "$2.raw" | sed "s|^$1:||" >"$2"
  grep -q 'main' "$2" || fail "the disassembly of $1 has no main"
}

# Detect native availability: a default build that prints the C-only note
# means no native backend → skip (DWARF is native-only).
if "$KAI" build "$SRC" -o "$WORK/probe" 2>"$WORK/probe.err"; then
  if grep -q "native backend unavailable" "$WORK/probe.err"; then
    echo "build-modes check SKIP: native backend not built (cc-only kaic2)"
    exit 0
  fi
else
  fail "default build errored: $(cat "$WORK/probe.err")"
fi

# --- --optimized: runs, exits non-zero via the panic, prints the message ---
"$KAI" build --optimized "$SRC" -o "$WORK/probe" 2>"$WORK/probe.err" || fail "optimized build errored: $(cat "$WORK/probe.err")"
opt_out="$("$WORK/probe" 2>&1 || true)"
echo "$opt_out" | grep -q "before panic" || fail "optimized binary did not run the body"
echo "$opt_out" | grep -q "panic: boom" || fail "optimized binary did not panic"
opt_size=$(wc -c < "$WORK/probe")

# --- --release: stripped, smaller than --optimized ---
"$KAI" build --release "$SRC" -o "$WORK/rel" 2>"$WORK/rel.err" || fail "release build errored: $(cat "$WORK/rel.err")"
rel_size=$(wc -c < "$WORK/rel")
[ "$rel_size" -lt "$opt_size" ] || fail "release ($rel_size) not smaller than --optimized ($opt_size)"
"$WORK/rel" >/dev/null 2>&1 || true   # must still run (panics, so non-zero is fine)
echo "build-modes check: release $rel_size < optimized $opt_size bytes (stripped) OK"

# --- --optimized and --release must not share a cached object ---
# They emit at different codegen levels, so their objects differ. The shared
# store of units is keyed by the backend tag; if the tag omitted the
# codegen level, whichever profile built first would serve its object to the
# other and silently hand a release build unoptimised core code. Interleaving
# the profiles must not perturb either one's output.
#
# Both baselines are taken warm (each profile has already populated its own
# cache entry above), because a cold-cache and a warm-cache link of the same
# input differ in bytes anyway — the Mach-O link stamps a build UUID — while
# keeping the same size. Size is what discriminates a served-from-the-wrong-
# profile object here.
"$KAI" build --optimized "$SRC" -o "$WORK/probe_w" 2>/dev/null || fail "optimized warm rebuild errored"
"$KAI" build --release "$SRC" -o "$WORK/rel_w" 2>/dev/null || fail "release warm rebuild errored"
opt_warm=$(wc -c < "$WORK/probe_w"); rel_warm=$(wc -c < "$WORK/rel_w")
"$KAI" build --optimized "$SRC" -o "$WORK/probe2" 2>"$WORK/probe2.err" || fail "optimized rebuild after release errored: $(cat "$WORK/probe2.err")"
"$KAI" build --release "$SRC" -o "$WORK/rel2" 2>"$WORK/rel2.err" || fail "release rebuild after default errored: $(cat "$WORK/rel2.err")"
[ "$(wc -c < "$WORK/probe2")" -eq "$opt_warm" ] || fail "optimized build changed size after a release build interleaved (unit key ignores the codegen level)"
[ "$(wc -c < "$WORK/rel2")" -eq "$rel_warm" ] || fail "release build changed size after an optimized build interleaved (unit key ignores the codegen level)"
[ "$rel_warm" -ne "$opt_warm" ] || fail "release and optimized produced identical-size binaries (the codegen level is not reaching the emitter)"
echo "$("$WORK/probe2" 2>&1 || true)" | grep -q "panic: boom" || fail "optimized rebuild did not panic"
echo "build-modes check: optimized and release keep distinct objects across interleaved builds OK"

# --- --debug: DWARF present + panic prints a .kai:line stack trace ---
"$KAI" build --debug "$SRC" -o "$WORK/dbg" 2>"$WORK/dbg.err" || fail "debug build errored: $(cat "$WORK/dbg.err")"

# The file that holds a debug binary's DWARF: the binary (ELF), or on Mach-O a
# bundle collected from the objects its debug map names.
dwarf_of() {
  if [ "$(uname -s)" = Darwin ]; then
    dsymutil -o "$1.check.dSYM" "$1" >/dev/null 2>&1 || true
    echo "$1.check.dSYM"
  else
    echo "$1"
  fi
}

# DWARF presence: the line table must name the .kai source.
dw=""
if command -v dwarfdump >/dev/null 2>&1; then
  dw=$(dwarfdump --debug-line "$(dwarf_of "$WORK/dbg")" 2>/dev/null || true)
elif command -v objdump >/dev/null 2>&1; then
  dw=$(objdump --dwarf=decodedline "$WORK/dbg" 2>/dev/null || true)
elif command -v readelf >/dev/null 2>&1; then
  dw=$(readelf --debug-dump=decodedline "$WORK/dbg" 2>/dev/null || true)
fi
[ -n "$dw" ] || fail "no DWARF dumper available (dwarfdump/objdump/readelf) to verify --debug"
echo "$dw" | grep -q "panic_trace.kai" || fail "--debug DWARF line table does not name panic_trace.kai"
echo "build-modes check: --debug DWARF line table names panic_trace.kai OK"

# Panic stack trace: the --debug binary's panic must print a kaikai-source
# trace naming the .kai file (resolved via atos/addr2line over the DWARF).
dbg_rc=0
dbg_out="$("$WORK/dbg" 2>&1)" || dbg_rc=$?
# A panic exits 1. Anything else means the trace path itself died — a signal
# status (128+n) is what a stack walk that runs off the fiber stack looks like.
[ "$dbg_rc" -eq 1 ] || fail "--debug panic exited $dbg_rc, expected 1 (the backtrace path crashed)"
echo "$dbg_out" | grep -q "panic: boom" || fail "--debug binary did not panic"
echo "$dbg_out" | grep -q "stack trace (kaikai source)" || fail "--debug panic printed no stack-trace header"
echo "$dbg_out" | grep -q "panic_trace.kai" || fail "--debug panic stack trace did not resolve to panic_trace.kai"
echo "build-modes check: --debug panic stack trace resolves to panic_trace.kai OK"

# --- no profile flag: the debug build ---
"$KAI" build "$SRC" -o "$WORK/plain" 2>"$WORK/plain.err" || fail "plain build errored: $(cat "$WORK/plain.err")"
plain_out="$("$WORK/plain" 2>&1 || true)"
echo "$plain_out" | grep -q "panic_trace.kai" || fail "a build with no profile flag is not a debug build"
KAI_PROFILE=optimized "$KAI" build "$SRC" -o "$WORK/named" 2>"$WORK/named.err" || fail "KAI_PROFILE build errored: $(cat "$WORK/named.err")"
named_out="$("$WORK/named" 2>&1 || true)"
echo "$named_out" | grep -q "panic_trace.kai" && fail "KAI_PROFILE=optimized still built a debug binary"
echo "build-modes check: no flag is --debug, KAI_PROFILE names another OK"

# --- --debug: a call in compiler-generated code carries a location ---
# LLVM's verifier rejects the module otherwise.
"$KAI" build --backend=native --debug "$HERE/bounce_stub.kai" -o "$WORK/bounce" 2>"$WORK/bounce.err" \
  || fail "debug build of bounce_stub.kai errored: $(cat "$WORK/bounce.err")"
"$WORK/bounce" >"$WORK/bounce.out" 2>&1 || fail "debug bounce_stub exited $?"
diff "$HERE/bounce_stub.out.expected" "$WORK/bounce.out" || fail "debug bounce_stub output differs from its golden"
echo "build-modes check: --debug builds and runs calls made by generated stubs OK"

# --- --debug: a call through a closure keeps its own line in the trace ---
"$KAI" build --backend=native --debug "$HERE/closure_call_line.kai" -o "$WORK/closure" 2>"$WORK/closure.err" \
  || fail "debug build of closure_call_line.kai errored: $(cat "$WORK/closure.err")"
call_line=$(grep -n '^    f(a) + 1$' "$HERE/closure_call_line.kai" | cut -d: -f1)
clo_out="$("$WORK/closure" 2>&1 || true)"
echo "$clo_out" | grep "apply_first" | grep -Eq "closure_call_line\.kai:$call_line([^0-9]|\$)" \
  || fail "the trace does not place the closure call at line $call_line: $clo_out"
echo "build-modes check: --debug trace places a closure call at its own line OK"

# --- --debug: a copy of another module's generic keeps the caller's lines ---
"$KAI" build --backend=native --debug "$HERE/foreign_copy.kai" -o "$WORK/foreign" 2>"$WORK/foreign.err" \
  || fail "debug build of foreign_copy.kai errored: $(cat "$WORK/foreign.err")"
nm "$WORK/foreign" | grep -q 'vec__foldl_loop__mono__' || fail "a debug build did not copy vec.foldl for its types"
for_out="$("$WORK/foreign" 2>&1 || true)"
call_line=$(grep -n 'acc + vet(x)' "$HERE/foreign_copy.kai" | cut -d: -f1)
echo "$for_out" | grep -q "foreign_copy\.kai:" || fail "the trace does not name foreign_copy.kai: $for_out"
echo "$for_out" | grep -Eq "vec\.kai:$call_line([^0-9]|\$)" \
  && fail "the trace puts the caller's line in vec.kai: $for_out"
echo "build-modes check: --debug copies a foreign generic and keeps the caller's lines OK"

# --- --debug: every kaikai frame of a panic is in the trace, in order ---
# vec.kai lines move with the stdlib, so only its function names are compared.
for threads in 1 4; do
  "$KAI" build --backend=native --debug "$HERE/panic_frames.kai" -o "$WORK/frames" 2>"$WORK/frames.err" \
    || fail "debug build of panic_frames.kai errored: $(cat "$WORK/frames.err")"
  KAI_THREADS=$threads "$WORK/frames" >"$WORK/frames.out" 2>&1 || true
  sed -nE 's/^  _*([^ ]+) .*[ \/(]([^ \/(:]+\.kai:[0-9]+).*/\1 \2/p' "$WORK/frames.out" \
    | sed -E 's/__mono__[^ ]*//; s/(kaiu_lam_main)[0-9_]*/\1/; s/(vec\.kai):[0-9]+/\1/' >"$WORK/frames.trace"
  diff "$HERE/panic_frames.trace.expected" "$WORK/frames.trace" \
    || fail "the trace at KAI_THREADS=$threads lost or moved a frame: $(cat "$WORK/frames.out")"
done
for backend in native c; do
  "$KAI" build --backend=$backend "$HERE/panic_frames.kai" -o "$WORK/frames_$backend" 2>"$WORK/frames.err" \
    || fail "$backend build of panic_frames.kai errored: $(cat "$WORK/frames.err")"
  rc=0
  "$WORK/frames_$backend" >"$WORK/frames.out" 2>&1 || rc=$?
  [ "$rc" -eq 1 ] && grep -q "panic: boom" "$WORK/frames.out" \
    || fail "$backend panic_frames exited $rc: $(cat "$WORK/frames.out")"
done
echo "build-modes check: --debug panic trace keeps every kaikai frame OK"

# --- --debug: a `todo!` is placed at its own line in the line table ---
"$KAI" build --backend=native --debug "$HERE/todo_line.kai" -o "$WORK/todo" 2>"$WORK/todo.err" \
  || fail "debug build of todo_line.kai errored: $(cat "$WORK/todo.err")"
dbg_bin=$(dwarf_of "$WORK/todo")
if command -v dwarfdump >/dev/null 2>&1; then rows=$(dwarfdump --debug-line "$dbg_bin" | awk '/^0x/ { print $2 }')
elif command -v objdump >/dev/null 2>&1; then rows=$(objdump --dwarf=decodedline "$dbg_bin" | awk '$1 == "todo_line.kai" { print $2 }')
else rows=$(readelf --debug-dump=decodedline "$dbg_bin" | awk '$1 == "todo_line.kai" { print $2 }'); fi
want=$(grep -n '^  todo!' "$HERE/todo_line.kai" | cut -d: -f1)
echo "$rows" | grep -qx "$want" || fail "the line table has no row for the todo! at line $want"
echo "build-modes check: --debug places a todo! at its own line OK"

# --- --debug: C code of the link reaches an exported fn ---
# A debug build links one whole-program object, which hides its other symbols.
APP="$HERE/../packages/export_from_module/app"
(cd "$APP" && KAIKAI_CACHE="$WORK/pkg-cache" "$KAI" build --backend=native --debug . -o "$WORK/export") 2>"$WORK/export.err" \
  || fail "debug build of export_from_module errored: $(cat "$WORK/export.err")"
"$WORK/export" >"$WORK/export.out" 2>&1 || fail "debug export_from_module exited $?"
diff "$APP/main.out.expected" "$WORK/export.out" || fail "debug export_from_module output differs from its golden"
echo "build-modes check: --debug keeps the C entry of an exported fn OK"

# --- --debug: the code generator runs at the level of its O0 pipeline ---
# KAI_NATIVE_CGLEVEL forces a level: 0 the fast one, 1 the default one.
for lvl in 0 1; do
  KAI_NATIVE_CGLEVEL=$lvl "$KAI" build --backend=native --debug "$SRC" -o "$WORK/dbg_cg$lvl" 2>"$WORK/dbg_cg$lvl.err" \
    || fail "debug build at codegen level $lvl errored: $(cat "$WORK/dbg_cg$lvl.err")"
done
for b in dbg dbg_cg0 dbg_cg1; do code_of "$WORK/$b" "$WORK/$b.asm"; done
cmp -s "$WORK/dbg.asm" "$WORK/dbg_cg0.asm" || fail "--debug does not generate code at the fast level"
! cmp -s "$WORK/dbg.asm" "$WORK/dbg_cg1.asm" || fail "--debug generates the code of the default level"
echo "build-modes check: --debug generates code at the fast level OK"

# --- --debug: a breakpoint on a self-recursive function stops at every call ---
# Its body is a loop, and a line on the branch that enters the loop would take
# the breakpoint out of it.
KAI_NATIVE_DUMP_IR="$WORK/loop.ll" \
  "$KAI" build --backend=native --debug "$SRC" -o "$WORK/loop" 2>"$WORK/loop.err" || fail "debug build with an IR dump errored: $(cat "$WORK/loop.err")"
loc=$(awk '/^define .*panic_trace__inner\(/ { f = 1 } f && /^  br label/ { sub(/.*!dbg /, ""); print; exit }' "$WORK/loop.ll")
[ -n "$loc" ] || fail "found no entry branch with a location in inner"
grep -q "^$loc = !DILocation(line: 0," "$WORK/loop.ll" || fail "the entry of the loop in inner carries a source line"
echo "build-modes check: --debug keeps a breakpoint inside a self-recursive loop OK"

# --- --debug: a guaranteed tail call holds at that level ---
for t in tco/tail_closure_cycle tco/tail_closure_wide tco/tail_jump_protocol tco_native/tail_protocol_mutual; do
  bin="$WORK/$(basename "$t")"
  "$KAI" build --backend=native --debug "$HERE/../$t.kai" -o "$bin" 2>"$bin.err" || fail "debug build of $t.kai errored: $(cat "$bin.err")"
  "$bin" >"$bin.out" 2>&1 || fail "debug $t exited $?"
  diff "$HERE/../$t.out.expected" "$bin.out" || fail "debug $t output differs from its golden"
done
echo "build-modes check: --debug keeps guaranteed tail calls OK"

echo "build-modes check PASS"
