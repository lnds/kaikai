#!/bin/sh
# tools/ci-install-toolchain.sh against a mirror whose translation index does
# not match its Release file: an update that asks for translations fails.
set -eu

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
major="$(sed -n 's/^LLVM_VERSION ?= *\([0-9]*\)\..*/\1/p' "$ROOT/mk/llvm.mk")"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT

stub() {
  printf '#!/bin/sh\n%s\n' "$2" > "$work/$1"
  chmod +x "$work/$1"
}

stub sudo 'exec "$@"'
stub timeout 'shift; exec "$@"'
stub sleep ':'
stub dpkg ':'
stub apt-cache ':'
stub "clang-$major" 'echo "stub clang"'
stub apt-get 'case " $* " in
  *" update "*)
    case " $* " in
      *" Acquire::Languages=none "*) ;;
      *) echo "E: Failed to fetch Translation-en.xz  File has unexpected size" >&2; exit 100 ;;
    esac ;;
esac'

if ! PATH="$work:$PATH" "$ROOT/tools/ci-install-toolchain.sh" bitcode > "$work/log" 2>&1; then
  echo "FAIL ci_install_toolchain: a stale translation index failed the install"
  cat "$work/log"
  exit 1
fi
echo "OK ci_install_toolchain"
