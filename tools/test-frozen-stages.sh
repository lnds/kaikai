#!/usr/bin/env bash
# The frozen bootstrap compilers, kaic0 and kaic1, on the programs that
# examples/frozen-stages pins. Every program must compile under both, build with
# cc, and print its `.out.expected` (stdout and stderr together); a `.err.expected`
# program must be rejected by both, with each of its lines in stderr. A
# `*.test.kai` program is built with --test. examples/stage1-tail-homonyms is a
# package, so kaic1 alone builds it (kaic0 does not resolve imports).
set -u

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
KAIC0="$ROOT/stage0/kaic0"
KAIC1="$ROOT/stage1/kaic1"
DIR="$ROOT/examples/frozen-stages"
PKG="$ROOT/examples/stage1-tail-homonyms"

for c in "$KAIC0" "$KAIC1"; do
    if [ ! -x "$c" ]; then
        echo "test-frozen-stages: missing $c (run make kaic0 kaic1)" >&2
        exit 1
    fi
done

tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
fail=0

check_run() { # compiler label src expected [--test]
    local c="$1" label="$2" src="$3" expected="$4"
    shift 4
    if ! "$c" "$@" "$src" > "$tmp/$label.c" 2> "$tmp/$label.err"; then
        echo "FAIL $label: compiler rejected the program"
        fail=1
        return
    fi
    if ! cc -std=c99 -w -I "$ROOT/stage0" "$tmp/$label.c" -o "$tmp/$label" -lm; then
        echo "FAIL $label: generated C does not compile"
        fail=1
        return
    fi
    if ! diff -u "$expected" <("$tmp/$label" 2>&1) > "$tmp/$label.diff"; then
        echo "FAIL $label: output differs from $(basename "$expected")"
        head -20 "$tmp/$label.diff"
        fail=1
    fi
}

check_reject() { # compiler label src expected-fragments
    local c="$1" label="$2" src="$3" frags="$4"
    if "$c" "$src" > /dev/null 2> "$tmp/$label.err"; then
        echo "FAIL $label: accepted a program the frozen stage must reject"
        fail=1
        return
    fi
    while IFS= read -r line; do
        [ -n "$line" ] || continue
        if ! grep -qF -- "$line" "$tmp/$label.err"; then
            echo "FAIL $label: stderr lacks \"$line\""
            cat "$tmp/$label.err"
            fail=1
            return
        fi
    done < "$frags"
}

for src in "$DIR"/*.kai; do
    base="$(basename "$src" .kai)"
    mode=()
    case "$base" in *.test) mode=(--test) ;; esac
    if [ -f "$DIR/$base.err.expected" ]; then
        check_reject "$KAIC0" "kaic0-$base" "$src" "$DIR/$base.err.expected"
        check_reject "$KAIC1" "kaic1-$base" "$src" "$DIR/$base.err.expected"
    else
        check_run "$KAIC0" "kaic0-$base" "$src" "$DIR/$base.out.expected" ${mode[@]+"${mode[@]}"}
        check_run "$KAIC1" "kaic1-$base" "$src" "$DIR/$base.out.expected" ${mode[@]+"${mode[@]}"}
    fi
done

check_run "$KAIC1" "kaic1-stage1-tail-homonyms" "$PKG/main.kai" "$PKG/main.out.expected"

if [ "$fail" -ne 0 ]; then
    echo "test-frozen-stages: FAILED"
    exit 1
fi
echo "test-frozen-stages: all frozen-stage fixtures OK"
