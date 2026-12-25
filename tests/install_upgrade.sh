#!/bin/sh
# tests/install_upgrade.sh — install.sh and `kai upgrade` replace the files a
# release ships and nothing else, offline, against a stub release.
#
# Pins: what `kai install` and the user keep in the prefix survives a re-run
# and an upgrade; a copy or rename that fails, or a TERM, leaves the previous
# version working and a non-zero status; the shell file each user's shell reads
# is the one wired, and the newest prefix wins; a release carries its licenses.

set -eu

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
tmp="$(mktemp -d)"
trap 'chmod -R u+rwx "$tmp" 2>/dev/null; rm -rf "$tmp"' EXIT
trap 'exit 1' INT TERM
fails=0

check() {
  label="$1"; shift
  if "$@"; then
    echo "  ok    $label"
  else
    echo "  FAIL  $label" >&2
    fails=$((fails + 1))
  fi
}
says() { [ "$("$1" 2>/dev/null)" = "$2" ]; }
holds() { grep -qF -- "$2" "$1" 2>/dev/null; }
lacks() { ! holds "$1" "$2"; }
nonzero() { [ "$1" -ne 0 ]; }
count_is() { [ "$(grep -cF -- "$2" "$1")" = "$3" ]; }
no_leftovers() { ! ls -d "$1"/.kai-swap.* >/dev/null 2>&1; }

sed -n '/^upgrade_platform() {/,/^}/p' "$ROOT/tools/kai/plugins/kai-upgrade" > "$tmp/platform.sh"
platform="$(sh -eu -c '. "$1"; upgrade_platform' _ "$tmp/platform.sh")" || {
  echo "install_upgrade: SKIP (no tarball is published for this platform)"
  exit 0
}

# ---- a stub release, v9.9.9 --------------------------------------------------
site="$tmp/site"
top="$site/kaikai-v9.9.9-$platform"
mkdir -p "$top/bin" "$top/libexec/kaikai" "$top/share/kaikai"
printf '#!/bin/sh\necho new\n' > "$top/bin/kai"
chmod +x "$top/bin/kai"
echo new > "$top/libexec/kaikai/kaic2"
echo 9.9.9 > "$top/share/kaikai/VERSION"
echo new > "$top/README.md"
tarball="kaikai-v9.9.9-$platform.tar.gz"
( cd "$site" && tar -czf "$tarball" "kaikai-v9.9.9-$platform" )
sha="$({ shasum -a 256 "$site/$tarball" 2>/dev/null || sha256sum "$site/$tarball"; } | cut -d' ' -f1)"
printf '{"schema":1,"tag":"v9.9.9","platforms":{"%s":{"url":"file://%s/%s","sha256":"%s"}}}\n' \
  "$platform" "$site" "$tarball" "$sha" > "$site/latest.json"

# A prefix holding v0.1.0, a package `kai install` put there and a file of the user's.
seed_prefix() {
  mkdir -p "$1/bin" "$1/libexec/kaikai" "$1/share/kaikai" "$1/share/fish/vendor_completions.d"
  printf '#!/bin/sh\necho old\n' > "$1/bin/kai"
  printf '#!/bin/sh\necho mine\n' > "$1/bin/mytool"
  chmod +x "$1/bin/kai" "$1/bin/mytool"
  echo old > "$1/libexec/kaikai/kaic2"
  echo gone > "$1/share/kaikai/dropped"
  echo 0.1.0 > "$1/share/kaikai/VERSION"
  echo 'complete -c mytool' > "$1/share/fish/vendor_completions.d/mytool.fish"
  printf 'mytool\t/src/mytool\tlocal\n' > "$1/.kai-installed"
  echo keep > "$1/notes.txt"
}

# install <home> <shell> <prefix>: install.sh with nothing of this machine's environment.
install() {
  mkdir -p "$1"
  rc=0
  env -i PATH="${SHIM:+$SHIM:}$PATH" HOME="$1" SHELL="$2" KAIKAI_HOME="$3" TMPDIR="$tmp" \
    KAIKAI_DIST_BASE="file://$site" sh "$ROOT/install.sh" > "$tmp/out" 2>&1 || rc=$?
}
upgrade() {
  rc=0
  env -i PATH="${SHIM:+$SHIM:}$PATH" HOME="$tmp" KAIKAI_HOME="$1" TMPDIR="$tmp" \
    KAIKAI_DIST_BASE="file://$site" sh "$ROOT/tools/kai/plugins/kai-upgrade" > "$tmp/out" 2>&1 || rc=$?
}
user_files_kept() {
  says "$1/bin/mytool" mine \
    && holds "$1/share/fish/vendor_completions.d/mytool.fish" 'complete -c mytool' \
    && holds "$1/.kai-installed" mytool \
    && holds "$1/notes.txt" keep
}
SHIM=""

# ---- a re-run and an upgrade keep what is not the toolchain's -----------------
for how in install upgrade; do
  p="$tmp/$how"
  seed_prefix "$p"
  if [ "$how" = install ]; then install "$tmp/h1" /bin/zsh "$p"; else upgrade "$p"; fi
  check "$how: exits 0" test "$rc" -eq 0
  check "$how: replaces the toolchain" says "$p/bin/kai" new
  check "$how: replaces libexec" holds "$p/libexec/kaikai/kaic2" new
  check "$how: a toolchain file the release dropped goes" test ! -e "$p/share/kaikai/dropped"
  check "$how: keeps the user's binaries, completions, ledger and files" user_files_kept "$p"
  check "$how: leaves no staging directory" no_leftovers "$p"
done
p="$tmp/fresh/prefix"
install "$tmp/h1" /bin/zsh "$p"
check "install: creates a missing prefix" says "$p/bin/kai" new

# ---- a user binary that cannot be read ---------------------------------------
p="$tmp/unreadable"
seed_prefix "$p"
chmod 000 "$p/bin/mytool"
upgrade "$p"
chmod 755 "$p/bin/mytool" 2>/dev/null || :
check "upgrade: an unreadable user binary survives" says "$p/bin/mytool" mine

# ---- a rename that fails, and a TERM, in the middle of the swap ---------------
# The shims act on the rename that puts the new libexec/ in place, when bin/ is
# already the new one.
real_mv="$(command -v mv)"
mkdir -p "$tmp/failing" "$tmp/killing"
cat > "$tmp/failing/mv" <<SH
#!/bin/sh
case "\$1" in */new/libexec/kaikai) exit 1 ;; esac
exec "$real_mv" "\$@"
SH
cat > "$tmp/killing/mv" <<SH
#!/bin/sh
case "\$1" in */new/libexec/kaikai) kill -TERM "\$PPID"; sleep 1 ;; esac
exec "$real_mv" "\$@"
SH
cat > "$tmp/killing/cp" <<'SH'
#!/bin/sh
[ -z "${KILL_AT_COPY:-}" ] || { kill -TERM "$PPID"; sleep 1; }
exec /bin/cp "$@"
SH
chmod +x "$tmp/failing/mv" "$tmp/killing/mv" "$tmp/killing/cp"

for how in install upgrade; do
  SHIM="$tmp/failing"
  p="$tmp/failed-$how"
  seed_prefix "$p"
  if [ "$how" = install ]; then install "$tmp/h1" /bin/zsh "$p"; else upgrade "$p"; fi
  check "$how: a failed rename is an error" nonzero "$rc"
  check "$how: a failed rename puts the previous version back" says "$p/bin/kai" old
  check "$how: a failed rename puts libexec back" holds "$p/libexec/kaikai/kaic2" old
  check "$how: a failed rename keeps the user's files" user_files_kept "$p"

  SHIM="$tmp/killing"
  p="$tmp/killed-$how"
  seed_prefix "$p"
  if [ "$how" = install ]; then install "$tmp/h1" /bin/zsh "$p"; else upgrade "$p"; fi
  check "$how: a TERM during the swap does not cut it" says "$p/bin/kai" new
  check "$how: a TERM during the swap completes libexec" holds "$p/libexec/kaikai/kaic2" new
  check "$how: a TERM during the swap keeps the user's files" user_files_kept "$p"
  SHIM=""
done

# A TERM before the swap stops the run with the prefix untouched.
p="$tmp/killed-early"
seed_prefix "$p"
rc=0
env -i PATH="$tmp/killing:$PATH" HOME="$tmp" KAIKAI_HOME="$p" TMPDIR="$tmp" KILL_AT_COPY=1 \
  KAIKAI_DIST_BASE="file://$site" sh "$ROOT/tools/kai/plugins/kai-upgrade" > "$tmp/out" 2>&1 || rc=$?
check "upgrade: a TERM before the swap is an error" nonzero "$rc"
check "upgrade: a TERM before the swap does not report success" lacks "$tmp/out" 'upgraded to'
check "upgrade: a TERM before the swap changes nothing" says "$p/bin/kai" old
check "upgrade: a TERM before the swap leaves no staging directory" no_leftovers "$p"

# ---- both scripts carry the same swap ----------------------------------------
for f in install.sh tools/kai/plugins/kai-upgrade; do
  sed -n '/^# ---- swapping a release in/,/^# ---- end of the swap/p' "$ROOT/$f" \
    > "$tmp/$(basename "$f").swap"
done
check "install.sh and kai-upgrade carry a swap" test -s "$tmp/install.sh.swap"
check "install.sh and kai-upgrade carry the same swap" \
  cmp -s "$tmp/install.sh.swap" "$tmp/kai-upgrade.swap"

# ---- PATH wiring --------------------------------------------------------------
h="$tmp/fish-home"
conf="$h/.config/fish/conf.d/kaikai.fish"
install "$h" /usr/bin/fish "$tmp/one"
check "fish: PATH goes to a file fish reads" holds "$conf" "set -gx PATH \"$tmp/one/bin\" \$PATH"
check "fish: ~/.profile is left alone" test ! -e "$h/.profile"
check "fish: completions are wired too" holds "$conf" 'fish_complete_path'
install "$h" /usr/bin/fish "$tmp/one"
check "fish: a re-run adds nothing" count_is "$conf" 'set -gx PATH' 1

h="$tmp/zsh-home"
install "$h" /bin/zsh "$tmp/one"
install "$h" /bin/zsh "$tmp/one"
check "zsh: a re-run adds nothing" count_is "$h/.zprofile" 'export PATH=' 1
first_kai() { env -i HOME="$1" PATH=/usr/bin:/bin sh -c '. "$HOME/.zprofile"; command -v kai'; }
install "$h" /bin/zsh "$tmp/two"
check "another prefix goes ahead of the old one" test "$(first_kai "$h")" = "$tmp/two/bin/kai"
check "another prefix rewires the completions" holds "$h/.zshrc" "$tmp/two/share/zsh"
install "$h" /bin/zsh "$tmp/one"
check "going back to the first prefix wins again" test "$(first_kai "$h")" = "$tmp/one/bin/kai"

# ---- the licenses a release carries -------------------------------------------
grep '^cp LICENSE' "$ROOT/scripts/build-release.sh" > "$tmp/licenses.sh" || :
mkdir -p "$tmp/stage"
rc=0
( cd "$ROOT" && STAGE="$tmp/stage" sh -eu "$tmp/licenses.sh" ) || rc=$?
check "release: copying the licenses succeeds" test "$rc" -eq 0
for f in "$ROOT"/LICENSE*; do
  check "release: carries $(basename "$f")" cmp -s "$f" "$tmp/stage/$(basename "$f")"
done

if [ "$fails" -gt 0 ]; then
  echo "install_upgrade: $fails check(s) failed" >&2
  exit 1
fi
echo "install_upgrade: all checks passed"
