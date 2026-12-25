# Shared by the shell fixtures of the kai CLI: a scratch directory `tmp`, one
# labelled check per line, and `finish`. The caller sets ROOT and `name`.

KAI="$ROOT/bin/kai"
tmp="$(mktemp -d)"
trap 'chmod -R u+rwx "${tmp:?}" 2>/dev/null; rm -rf "${tmp:?}"' EXIT
trap 'exit 1' INT TERM
fails=0
rc=0
: > "$tmp/out"
: > "$tmp/err"

check() {
  label="$1"; shift
  if "$@"; then
    echo "  ok    $label"
  else
    echo "  FAIL  $label" >&2
    sed 's/^/        /' "$tmp/out" "$tmp/err" >&2
    fails=$((fails + 1))
  fi
}
holds() { grep -qF -- "$2" "$1" 2>/dev/null; }
lacks() { ! holds "$1" "$2"; }
passed() { [ "$rc" -eq 0 ]; }
failed() { [ "$rc" -ne 0 ]; }

# kai_in <dir under tmp> <args...>: leaves the status in rc, the streams in out and err.
kai_in() {
  dir="$1"; shift
  rc=0
  (cd "$tmp/$dir" && "$KAI" "$@") > "$tmp/out" 2> "$tmp/err" || rc=$?
}

finish() {
  if [ "$fails" -gt 0 ]; then
    echo "$name: $fails check(s) failed" >&2
    exit 1
  fi
  echo "$name: all checks passed"
}
