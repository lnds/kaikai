#!/bin/sh
# tools/ci-install-toolchain.sh against a mirror whose translation index does
# not match its Release file, and a runner carrying a third-party source whose
# server refuses: an update that reads either fails.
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
mkdir "$work/sources"
touch "$work/sources/ubuntu.sources" "$work/sources/microsoft-prod.list"
export APT_SOURCES_DIR="$work/sources"

stub apt-get 'parts="$APT_SOURCES_DIR"
for arg in "$@"; do
  case "$arg" in Dir::Etc::SourceParts=*) parts="${arg#*=}" ;; esac
done
case " $* " in
  *" update "*)
    [ -f "$parts/ubuntu.sources" ] || { echo "E: no distribution source" >&2; exit 100; }
    [ ! -f "$parts/microsoft-prod.list" ] || { echo "E: 403 Forbidden" >&2; exit 100; }
    case " $* " in
      *" Acquire::Languages=none "*) ;;
      *) echo "E: Failed to fetch Translation-en.xz  File has unexpected size" >&2; exit 100 ;;
    esac ;;
esac'

run() {
  if ! PATH="$work:$PATH" "$ROOT/tools/ci-install-toolchain.sh" "$@" > "$work/log" 2>&1; then
    echo "FAIL ci_install_toolchain: '$*' read a source that fails the update"
    cat "$work/log"
    exit 1
  fi
}

run bitcode
run packages cmake
echo "OK ci_install_toolchain"
