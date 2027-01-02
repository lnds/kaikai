#!/bin/sh
# gen-runtime-bc.sh — generate the native-runtime bitcode at BUILD TIME.
#
# P2 (docs/native-codegen-perf-plan.md §P2): the native backend links
# `stage0/runtime_llvm.bc` into the in-process LLVM module BEFORE the O2
# pass so the optimiser inlines the runtime ops (kaix_cons, the list spine,
# the arithmetic helpers) into hot heap-bound loops.
#
# WHY BUILD-TIME, NOT VENDORED. The bitcode encodes target-specific layout
# decisions (struct padding, alloca sizes, GEP byte offsets) under the data
# layout it was compiled for. A single committed .bc is NOT portable: a
# Mach-O (mac) bitcode linked into an ELF (Linux) module would mis-codegen
# silently (the GEP offsets are wrong, no crash, no diagnostic). So the .bc
# is generated locally, on the build machine, with that machine's native
# data layout — correct by construction. It is NOT committed (.gitignore'd);
# `make` regenerates it whenever its inputs change.
#
# The writer's LLVM major must match the reader's (the libLLVM kaic2 links),
# see resolve_clang. Without a matching clang there is no .bc and the build
# links runtime_llvm.c with cc: same behaviour, no inlining.
#
# USAGE
#   tools/gen-runtime-bc.sh                 # (re)generate if stale; no-op if fresh
#   tools/gen-runtime-bc.sh --force         # always regenerate
#   tools/gen-runtime-bc.sh --status        # machine state (see below); exit 0
#   tools/gen-runtime-bc.sh --status-line   # same state as one human line + remedy
#   tools/gen-runtime-bc.sh --clang         # the resolved clang; exit 1 if none
#   tools/gen-runtime-bc.sh --tool llvm-nm  # that clang's llvm-* binary; exit 1 if none
#   CLANG18=/path/to/clang tools/gen-runtime-bc.sh   # explicit override
#
# THREE STATES, NOT TWO. "optout" alone hides whether the host CAN run P2:
# a host with a matching clang and no .bc is one `make` away from active,
# while a host without one needs an install. --status prints
#   active                 the .bc is fresh; the native link inlines the runtime
#   optout needs-regen     matching clang resolvable, .bc missing or stale
#   optout no-clang18      no clang matching the reader on this host
# The first word keeps the original active/optout vocabulary, so callers that
# test it are unaffected by the added reason field.
#
# EXIT: 0 on success OR clean opt-out (no LLVM to be found). Non-zero on a
# generation error, and when the bitcode is left disabled although an LLVM is
# installed but not on PATH, or although --force asked for it: a run that is
# silently slower skews every timing taken with it. The build still treats a
# missing .bc as "P2 off" — except the release / CI job, which asserts P2 is
# active where it MUST be (see the release workflow +
# tools/assert-runtime-bc.sh).

set -eu

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
RUNTIME_C="$ROOT/stage0/runtime_llvm.c"
RUNTIME_H="$ROOT/stage2/runtime.h"      # runtime_llvm.c resolves <runtime.h> here (stage2 -I leads)
BC_OUT="$ROOT/stage0/runtime_llvm.bc"
STAMP="$ROOT/stage0/runtime_llvm.bc.stamp"   # input hash the current .bc was built from
# The twin the native backend merges into each unit, with its own staleness:
# O2 inlines the `kaix_*` hot ops into each partition, and the runtime state
# stays `external` (owned by the runtime TU at link), never duplicated. It is
# trimmed in place by tools/runtime-bc-trim.c, once here, not in each partition.
BC_INLINE="$ROOT/stage0/runtime_inline.bc"
TRIM_SRC="$ROOT/tools/runtime-bc-trim.c"
TRIM_BIN="$ROOT/stage2/build/runtime-bc-trim"

mode="${1:-}"

# Homebrew keeps LLVM off PATH and its libraries (zstd, which static libLLVM
# links) off the linker's search path.
if [ -z "${LLVM_CONFIG:-}" ] && [ "$(uname -s)" = Darwin ] && ! command -v llvm-config >/dev/null 2>&1; then
  for brew in /opt/homebrew /usr/local; do
    if [ -x "$brew/opt/llvm/bin/llvm-config" ]; then
      PATH="$brew/opt/llvm/bin:$PATH"
      LIBRARY_PATH="$brew/lib${LIBRARY_PATH:+:$LIBRARY_PATH}"
      export PATH LIBRARY_PATH
      break
    fi
  done
fi

# The staleness key hashes the runtime sources, stage2/llvm/*.h, this script,
# the trimmer source and the clang identity, so a stale .bc is regenerated
# rather than silently linking an old runtime.
#
# macOS ships `shasum` (Perl); Debian/Ubuntu ship `sha256sum` (coreutils) and
# not always `shasum`. Resolve whichever exists so the stamp works on both
# the dev host and the CI/Docker Linux runner.
if command -v sha256sum >/dev/null 2>&1; then
  SHA256="sha256sum"
elif command -v shasum >/dev/null 2>&1; then
  SHA256="shasum -a 256"
else
  echo "gen-runtime-bc: neither sha256sum nor shasum found; cannot compute the staleness stamp." >&2
  exit 2
fi
# The writer's identity is part of the key: a host that changes clang (or
# whose llvm-config moves to another major) must re-emit, or it keeps
# linking a bitcode written for a different LLVM. This script is too, so a
# change to its flags re-emits.
input_hash() {
  { $SHA256 "$RUNTIME_C" "$RUNTIME_H" "$ROOT"/stage2/runtime/*.h "$ROOT"/stage2/llvm/*.h "$ROOT/tools/gen-runtime-bc.sh" "$TRIM_SRC"
    printf '%s\n' "$(resolve_clang 2>/dev/null || echo none)"
    printf '%s\n' "$(clang_major "$(resolve_clang 2>/dev/null || echo false)" 2>/dev/null || echo 0)"
  } | $SHA256 | awk '{print $1}'
}

clang_major() {
  "$1" --version 2>/dev/null | sed -n '1s/.*version \([0-9]*\)\..*/\1/p'
}

# The major version of the libLLVM kaic2 links — the READER of this
# bitcode. `llvm-config` is what stage2/Makefile probes to decide the
# native backend, so it is the same LLVM the in-process parser will be.
reader_major() {
  _rm_cfg="${LLVM_CONFIG:-llvm-config}"
  command -v "$_rm_cfg" >/dev/null 2>&1 || return 1
  "$_rm_cfg" --version 2>/dev/null | sed -n '1s/^\([0-9]*\)\..*/\1/p'
}

# A Homebrew LLVM is keg-only: installed, and invisible until its bin is on PATH.
unlisted_llvm_config() {
  [ -z "${LLVM_CONFIG:-}" ] && ! command -v llvm-config >/dev/null 2>&1 || return 1
  for d in /opt/homebrew/opt/llvm/bin /opt/homebrew/opt/llvm@*/bin /usr/local/opt/llvm/bin /usr/local/opt/llvm@*/bin; do
    if [ -x "$d/llvm-config" ]; then echo "$d/llvm-config"; return 0; fi
  done
  return 1
}

# Ends a run that left the bitcode disabled, after its reason was printed.
leave_disabled() {
  _ld_cfg="$(unlisted_llvm_config || true)"
  if [ -n "$_ld_cfg" ]; then
    _ld_bin="$(dirname "$_ld_cfg")"
    echo "gen-runtime-bc: ERROR: LLVM is installed in $_ld_bin but is not on PATH. Run:" >&2
    echo "gen-runtime-bc:   export PATH=$_ld_bin:\$PATH LIBRARY_PATH=$("$_ld_bin/llvm-config" --prefix | sed 's,/opt/llvm[^/]*$,,;s,/Cellar/.*$,,')/lib" >&2
    echo "gen-runtime-bc: then run this again." >&2
    exit 2
  fi
  if [ "$mode" = "--force" ]; then
    echo "gen-runtime-bc: ERROR: --force asked for the bitcode and none was generated." >&2
    exit 2
  fi
  exit 0
}

# The writer must MATCH the reader, not a fixed version. LLVM's rule is
# writer <= reader, but a writer OLDER than the reader still costs: the
# reader warns once per function about target features that version
# renamed or retired (`'+zcm' is not a recognized feature`), which lands
# on the user's stderr for every native build. Same major on both sides
# is the only combination that is both parseable and quiet.
#
# CLANG18 stays honoured as an explicit override (the historical name;
# it pins whichever clang the caller names). Otherwise: the clang paired
# with the resolved llvm-config first, then the version-suffixed and
# generic candidates, accepting the first whose major matches the
# reader's. Without a reader (no llvm-config → no native backend, so no
# bitcode consumer) any clang is as good as none, so the search falls
# back to the historical 18.
resolve_clang() {
  if [ -n "${CLANG18:-}" ]; then echo "$CLANG18"; return 0; fi
  _rc_want="$(reader_major || true)"
  [ -n "$_rc_want" ] || _rc_want=18
  _rc_paired=""
  if command -v "${LLVM_CONFIG:-llvm-config}" >/dev/null 2>&1; then
    _rc_paired="$("${LLVM_CONFIG:-llvm-config}" --bindir 2>/dev/null)/clang"
  fi
  for c in \
    "$_rc_paired" \
    "clang-$_rc_want" \
    "/opt/homebrew/opt/llvm@$_rc_want/bin/clang" \
    "/usr/local/opt/llvm@$_rc_want/bin/clang" \
    "/usr/lib/llvm-$_rc_want/bin/clang" \
    clang \
    cc
  do
    [ -n "$c" ] || continue
    if command -v "$c" >/dev/null 2>&1 && [ "$(clang_major "$c")" = "$_rc_want" ]; then
      echo "$c"
      return 0
    fi
  done
  return 1
}

# The llvm-* binary of the writer's version: a reader older than the writer
# cannot parse its bitcode. The version-suffixed name goes first, because
# next to a `clang-N` on PATH sits the distribution's default, not N's.
resolve_llvm_tool() {
  _rt_clang="$(resolve_clang)" || return 1
  _rt_major="$(clang_major "$_rt_clang")"
  _rt_bindir="$(dirname "$(command -v "$_rt_clang")")"
  for t in "$1-$_rt_major" "$_rt_bindir/$1" "$1"; do
    if command -v "$t" >/dev/null 2>&1; then command -v "$t"; return 0; fi
  done
  return 1
}

# The trimmer reads and writes bitcode, so it links the libLLVM kaic2 links:
# the same components as stage2/Makefile LLVM_COMPONENTS.
TRIM_COMPONENTS="passes core analysis target nativecodegen bitwriter"

# Sets TRIM to the runtime-bc-trim of the reader's libLLVM, building it when
# RUNTIME_BC_TRIM does not name one. Returns 1 when llvm-config is absent, since
# there is then no reader; a build that fails is a generation error.
ensure_trimmer() {
  if [ -n "${RUNTIME_BC_TRIM:-}" ]; then TRIM="$RUNTIME_BC_TRIM"; return 0; fi
  _et_llvm="${LLVM_CONFIG:-llvm-config}"
  command -v "$_et_llvm" >/dev/null 2>&1 || return 1
  mkdir -p "$(dirname "$TRIM_BIN")"
  # The C++ driver links libc++ or libstdc++, which static libLLVM needs.
  # shellcheck disable=SC2046
  { "${CC:-cc}" -c "$TRIM_SRC" -o "$TRIM_BIN.o" $("$_et_llvm" --cflags) &&
    "${CXX:-c++}" "$TRIM_BIN.o" -o "$TRIM_BIN.tmp" $("$_et_llvm" --ldflags) \
      $("$_et_llvm" --link-static --libs $TRIM_COMPONENTS) $("$_et_llvm" --link-static --system-libs $TRIM_COMPONENTS); } \
    || { echo "gen-runtime-bc: cannot build $TRIM_SRC against $("$_et_llvm" --version | sed -n 1p); the runtime bitcode cannot be trimmed." >&2
         echo "gen-runtime-bc:   if the linker could not find a system library (zstd), set LIBRARY_PATH to where it lives (macOS: export LIBRARY_PATH=/opt/homebrew/lib)." >&2; exit 3; }
  rm -f "$TRIM_BIN.o"
  mv -f "$TRIM_BIN.tmp" "$TRIM_BIN"
  TRIM="$TRIM_BIN"
}

# Replaces the bitcode at $1 with its trimmed form. A failure leaves $1 as it was.
trim_in_place() {
  if "$TRIM" "$1" "$1.trim" && mv -f "$1.trim" "$1"; then return 0; fi
  rm -f "$1.trim"
  echo "gen-runtime-bc: runtime-bc-trim failed on $1" >&2
  return 1
}

# WebAssembly twins. The libLLVM that reads them is the one kaic2 links, so the
# writer is the same CLANG as above, pointed at a wasi-sdk sysroot for the C
# library headers; wasi-sdk's own clang is a newer LLVM and cannot write them.
# Each target gets the macros the C path builds that target with, so the
# bitcode and the runtime owner object agree on the layout of KaiFiber.
# Skipped, without failing, where no sysroot is found.
wasm_sysroot() {
  for d in "${WASI_SYSROOT:-}" "${KAI_WASI_SDK:-/nonexistent}/share/wasi-sysroot" \
    "${WASI_SDK:-/nonexistent}/share/wasi-sysroot" /opt/wasi-sdk/share/wasi-sysroot \
    "$HOME"/Library/Caches/kai/wasi-sdk/*/share/wasi-sysroot \
    "${XDG_CACHE_HOME:-$HOME/.cache}"/kai/wasi-sdk/*/share/wasi-sysroot; do
    if [ -n "$d" ] && [ -f "$d/include/wasm32-wasip1/stdio.h" ]; then echo "$d"; return 0; fi
  done
  return 1
}

WASM_COMMON="--target=wasm32-wasip1 -mexception-handling -mtail-call -D_WASI_EMULATED_SIGNAL -D_WASI_EMULATED_MMAN -D_WASI_EMULATED_PROCESS_CLOCKS -D_WASI_EMULATED_GETPID -D_DEFAULT_SOURCE"
WASM_TARGETS="wasm32-wasi:-DKAI_HOST_JS=0 wasm32-wasi-switch:-DKAI_HOST_JS=0,-DKAI_WASM_SWITCH=1 wasm32-browser:"

gen_wasm_bc() {
  _gw_clang="$(resolve_clang || true)"
  [ -n "$_gw_clang" ] || return 0
  _gw_sysroot="$(wasm_sysroot || true)"
  if [ -z "$_gw_sysroot" ]; then
    rm -f "$ROOT"/stage0/runtime_llvm.wasm32-* "$ROOT"/stage0/runtime_inline.wasm32-*
    return 0
  fi
  _gw_want="$(printf '%s\n%s\n%s\n' "$(input_hash)" "$_gw_sysroot" "$WASM_COMMON $WASM_TARGETS" | $SHA256 | awk '{print $1}')"
  for entry in $WASM_TARGETS; do
    _gw_t="${entry%%:*}"
    _gw_defs="$(printf '%s' "${entry#*:}" | tr , ' ')"
    _gw_bc="$ROOT/stage0/runtime_llvm.$_gw_t.bc"
    _gw_inl="$ROOT/stage0/runtime_inline.$_gw_t.bc"
    _gw_stamp="$ROOT/stage0/runtime_llvm.$_gw_t.stamp"
    if [ "$mode" != "--force" ] && [ -f "$_gw_bc" ] && [ -f "$_gw_inl" ] && [ "$(cat "$_gw_stamp" 2>/dev/null)" = "$_gw_want" ]; then continue; fi
    ensure_trimmer || return 1
    for out in "$_gw_bc" "$_gw_inl"; do
      # shellcheck disable=SC2086
      "$_gw_clang" $WASM_COMMON $_gw_defs --sysroot="$_gw_sysroot" -std=c99 -Wno-unused-function -Wno-unused-variable -O2 \
        -emit-llvm -c -DKAI_HOT_ONLY=1 -DKAI_SEPARATE_COMPILATION=1 \
        -I "$ROOT/stage2" -I "$ROOT/stage0" "$RUNTIME_C" -o "$out" || { rm -f "$_gw_bc" "$_gw_inl" "$_gw_stamp"; return 1; }
    done
    trim_in_place "$_gw_inl" || { rm -f "$_gw_bc" "$_gw_inl" "$_gw_stamp"; return 1; }
    printf '%s\n' "$_gw_defs" > "$_gw_bc.macros"
    echo "$_gw_want" > "$_gw_stamp"
    echo "gen-runtime-bc: generated $_gw_bc + $_gw_inl" >&2
  done
}

# "active" requires BOTH bitcodes: the whole-program bc AND the
# separate-compilation twin the native backend merges into each unit.
# A tree with only the former would report active yet build user code
# with every kaix_* op out-of-line on the modular (default) path.
p2_state() {
  if [ -f "$BC_OUT" ] && [ -f "$BC_INLINE" ] && [ -f "$STAMP" ] && [ "$(cat "$STAMP")" = "$(input_hash)" ]; then
    echo "active"
  elif [ -n "$(resolve_clang || true)" ]; then
    echo "optout needs-regen"
  else
    echo "optout no-clang18"
  fi
}

# One line a build banner / version field / benchmark header can print
# verbatim: the state, what it costs, and the single command that fixes it.
p2_status_line() {
  case "$(p2_state)" in
    active)
      echo "ACTIVE (the native link inlines the runtime before O2)" ;;
    "optout needs-regen")
      echo "OPTOUT: bitcode not generated, but a matching clang IS installed ($(resolve_clang || true)) — heap-bound native code runs several times slower than CI's until you run: make KAI_LLVM=1 kaic2" ;;
    *)
      echo "OPTOUT: no clang matching the libLLVM kaic2 links (major $(reader_major || echo 18)) on this host — heap-bound native code runs several times slower than CI's; install one: brew install llvm@$(reader_major || echo 18) / apt-get install clang-$(reader_major || echo 18)" ;;
  esac
}

case "$mode" in
  --status)      p2_state;       exit 0 ;;
  --status-line) p2_status_line; exit 0 ;;
  # The resolved clang, for tools that must reach the matching llvm-* binaries
  # (bitcode readers are version-locked to their writer). Empty + exit 1 when
  # there is none, so a caller can tell "no matching clang" from a resolution.
  --clang)       resolve_clang || exit 1; exit 0 ;;
  --tool)        resolve_llvm_tool "${2:?--tool needs a name}" || exit 1; exit 0 ;;
esac

CLANG="$(resolve_clang || true)"
if [ -z "$CLANG" ]; then
  # No matching clang — clean opt-out. Drop any stale .bc so the native link does
  # not pick up a runtime that no longer matches the sources.
  rm -f "$BC_OUT" "$BC_INLINE" "$STAMP"
  _need="$(reader_major || echo 18)"
  echo "gen-runtime-bc: no clang $_need found (must match the libLLVM kaic2 links); native P2 bitcode disabled (build falls back to cc-links-runtime_llvm.c)." >&2
  echo "gen-runtime-bc:   install one to enable P2 — brew install llvm@$_need  /  apt-get install clang-$_need" >&2
  leave_disabled
fi

want="$(input_hash)"
if [ "$mode" != "--force" ] && [ -f "$BC_OUT" ] && [ -f "$BC_INLINE" ] && [ -f "$STAMP" ] && [ "$(cat "$STAMP")" = "$want" ]; then
  gen_wasm_bc
  exit 0    # fresh — nothing to do
fi

if ! ensure_trimmer; then
  rm -f "$BC_OUT" "$BC_INLINE" "$STAMP"
  echo "gen-runtime-bc: llvm-config not found, so the runtime bitcode cannot be trimmed; native P2 bitcode disabled." >&2
  leave_disabled
fi

# HOT/OWNER SPLIT. Both bitcodes are compiled -DKAI_HOT_ONLY: they are merged
# into emitted frames that span parks (see runtime_llvm.c's header note), so
# under KAI_HOT_ONLY this TU exposes ONLY the leaf value/RC/arithmetic ops that
# never reach swapcontext — safe to inline. The scheduler + everything that
# suspends a fiber comes from the cc-compiled runtime OWNER object, linked by
# bin/kai on both native paths. Because main + the
# scheduler are now owner-only, the hot bitcode carries no internal runtime
# state either, so both twins compile with KAI_SEPARATE_COMPILATION (state
# `external`, owner-defined).
#
# Same -I order as the cc link (stage2 ahead of stage0) so <runtime.h> binds
# to the Koka runtime, and the same -O2 the C path gets, so the runtime's own
# static helpers are pre-optimised. The target data layout is the build
# host's native one (clang's default) — exactly what the in-process module
# carries on this platform, so the link is layout-correct by construction.
# `-fexceptions` keeps a trap's path from being `nounwind`: without it LLVM
# turns every `invoke` that reaches a trap into a call, and no landing pad
# runs.
"$CLANG" -std=c99 -Wno-unused-function -Wno-unused-variable -O2 -fexceptions -emit-llvm -c \
  -DKAI_HOT_ONLY=1 -DKAI_SEPARATE_COMPILATION=1 \
  -I "$ROOT/stage2" -I "$ROOT/stage0" \
  "$RUNTIME_C" -o "$BC_OUT"

# The twin of the units. Identical flags today (the split made the two
# bitcodes content-identical), kept as a distinct artifact so the two native
# link paths can evolve independently and their staleness keys stay separate.
"$CLANG" -std=c99 -Wno-unused-function -Wno-unused-variable -O2 -fexceptions -emit-llvm -c \
  -DKAI_HOT_ONLY=1 -DKAI_SEPARATE_COMPILATION=1 \
  -I "$ROOT/stage2" -I "$ROOT/stage0" \
  "$RUNTIME_C" -o "$BC_INLINE"
trim_in_place "$BC_INLINE" || { rm -f "$BC_OUT" "$BC_INLINE" "$STAMP"; exit 5; }

# Soundness gate for the split: the hot bitcode must contain NO function that
# reaches swapcontext or the stack-segment switch. If clang compiled a
# suspend-point op into it, that op would be miscompiled under work-stealing.
# Either symbol defined or referenced in the bitcode means a KAI_HOT_ONLY gate
# is missing — fail the build loudly
# rather than ship an unsound runtime.
LLVM_NM="$(resolve_llvm_tool llvm-nm || true)"
if [ -n "$LLVM_NM" ]; then
  for bc in "$BC_OUT" "$BC_INLINE"; do
    if "$LLVM_NM" "$bc" 2>/dev/null | grep -qE 'swapcontext|kai_seg_switch'; then
      echo "gen-runtime-bc: FATAL — $bc references a context switch; a KAI_HOT_ONLY gate is missing in runtime_llvm.c." >&2
      rm -f "$BC_OUT" "$BC_INLINE" "$STAMP"
      exit 3
    fi
  done
fi

# Second soundness gate for the split, on the other side of the call: no
# thread-local address may be materialised by a function the optimiser can fold
# into an emitted kaikai frame, because those frames span parks and a park can
# migrate the fiber to another OS thread. See tools/tls-hoist-gate.sh.
if ! CLANG18="$CLANG" "$ROOT/tools/tls-hoist-gate.sh"; then
  echo "gen-runtime-bc: FATAL — the hot bitcode fails the thread-local hoist gate." >&2
  rm -f "$BC_OUT" "$BC_INLINE" "$STAMP"
  exit 4
fi

echo "$want" > "$STAMP"
gen_wasm_bc
echo "gen-runtime-bc: generated $BC_OUT + $BC_INLINE ($("$CLANG" --version | sed -n 1p))" >&2
