#!/usr/bin/env bash
# The oracle's result per fixture, stored by one backend-parity walk and
# reused by the walks of the WebAssembly targets.
#
# A reference is the normalized stdout+stderr and the exit code at the
# fixture's thread pin, or at one thread when it declares none: the condition
# the WebAssembly targets run under. An oracle that does not build is a
# reference too, holding its build log.
#
#   <dir>/<fixture>.out + .rc      the run
#   <dir>/<fixture>.build-failed   the build log
#
# Expects tools/lib/corpus.sh sourced.

# Args: <dir> <fixture> <output file> <exit code>
parity_reference_store() {
  mkdir -p "$1/$(dirname "$2")"
  cp "$3" "$1/$2.out"
  echo "$4" > "$1/$2.rc"
}

# Args: <dir> <fixture> <build log>
parity_reference_store_build_failure() {
  mkdir -p "$1/$(dirname "$2")"
  cp "$3" "$1/$2.build-failed"
}

# Whether a fixture belongs to the shared corpus. The directories one target
# adds are walked by that gate alone, so it builds their oracle itself.
# Args: <fixture>
parity_reference_is_shared() {
  local dir
  for dir in $KAI_CORPUS_DEFAULT_DIRS; do
    case "$1" in "$dir"/*) return 0 ;; esac
  done
  return 1
}

# The shared fixtures of <entry-points file> that <dir> holds no reference
# for, one per line. Args: <dir> <entry-points file>
parity_reference_missing() {
  local fixture
  while IFS= read -r fixture; do
    parity_reference_is_shared "$fixture" || continue
    kai_corpus_is_skipped "$fixture" && continue
    [ -f "$1/$fixture.build-failed" ] && continue
    [ -f "$1/$fixture.out" ] && [ -f "$1/$fixture.rc" ] && continue
    printf '%s\n' "$fixture"
  done < "$2"
}
