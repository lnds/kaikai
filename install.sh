#!/bin/sh
# install.sh — rustup-style standalone installer for kaikai.
#
#   curl -fsSL https://raw.githubusercontent.com/kaikailang-org/kaikai/main/install.sh | sh
#
# Downloads the latest release tarball from kaikailang-org/kaikai,
# verifies its SHA-256, extracts it to ~/.kaikai/, and adds
# ~/.kaikai/bin to PATH. Independent of Homebrew; the two coexist.
#
# Supported platforms are the ones the release matrix publishes:
# darwin-arm64, linux-x86_64 and linux-aarch64. Anything else exits with a clear
# message rather than a 404. The binary is self-contained (libLLVM
# linked statically), so no system LLVM is required.

set -eu

REPO="kaikailang-org/kaikai"
PREFIX="${KAIKAI_HOME:-$HOME/.kaikai}"
BIN_DIR="$PREFIX/bin"

err() { printf 'install.sh: error: %s\n' "$*" >&2; exit 1; }
info() { printf '%s\n' "$*" >&2; }

need() {
  command -v "$1" >/dev/null 2>&1 || err "required tool '$1' not found in PATH"
}

# ---- platform detection ----------------------------------------------------
# Sets PLATFORM to the "<os>-<arch>" token naming the release tarball.
# The token MUST match what scripts/build-release.sh emits on the release
# runner, which uses a raw `uname -m`. Hence Linux's aarch64 is NOT folded
# into arm64: that tarball is named linux-aarch64, so folding would build a
# 404. Only Darwin's spelling is normalised.
# tools/test-release-platforms.sh asserts both sides agree.
detect_platform() {
  os="$(uname -s)"
  arch="$(uname -m)"
  case "$os" in
    Darwin) os_name="darwin" ;;
    Linux)  os_name="linux" ;;
    *) err "unsupported OS '$os'. kaikai publishes macOS and Linux tarballs." ;;
  esac
  case "$os_name-$arch" in
    darwin-arm64|darwin-aarch64) arch_name="arm64" ;;
    linux-x86_64|linux-aarch64)  arch_name="$arch" ;;
    *) err "unsupported platform '$os_name-$arch'. Published tarballs: darwin-arm64, linux-x86_64, linux-aarch64." ;;
  esac
  PLATFORM="$os_name-$arch_name"
}

# ---- release discovery -----------------------------------------------------
# Preferred path: a static manifest published as an asset of the newest
# release. This is github.com, not api.github.com, so it costs no API
# quota and works on a network that throttles api.github.com.
# KAIKAI_DIST_BASE repoints it at a mirror.
dist_base() {
  printf '%s\n' "${KAIKAI_DIST_BASE:-https://github.com/$REPO/releases/latest/download}"
}

# Print "<tag>\t<url>\t<sha256>" for platform $1, or fail quietly so the
# caller falls back to the API — a release predating the manifest must
# still install exactly as before.
manifest_entry() {
  platform="$1"
  json="$2"
  curl -fsSL --max-time 20 -o "$json" "$(dist_base)/latest.json" 2>/dev/null || return 1

  m_tag="$(tr -d ' \n\r\t' <"$json" | sed -n 's/.*"tag":"\(v[0-9][0-9]*\.[0-9][0-9]*\.[0-9][0-9]*\)".*/\1/p')"
  [ -n "$m_tag" ] || return 1

  # Isolate the platform's object first: reading "url" from the whole
  # document would match whichever platform happens to come last.
  entry="$(tr -d ' \n\r\t' <"$json" | sed -n 's/.*"'"$platform"'":{\([^}]*\)}.*/\1/p')"
  [ -n "$entry" ] || return 1

  m_url="$(printf '%s' "$entry" | sed -n 's/.*"url":"\([^"]*\)".*/\1/p')"
  m_sha="$(printf '%s' "$entry" | sed -n 's/.*"sha256":"\([0-9a-f]\{64\}\)".*/\1/p')"
  [ -n "$m_url" ] && [ -n "$m_sha" ] || return 1

  printf '%s\t%s\t%s\n' "$m_tag" "$m_url" "$m_sha"
}

# Resolve the newest release tag via the GitHub tags API, with no `gh`
# dependency — `curl` is all an end user has. Tags are created by every
# `cz bump`, so they always exist, unlike releases/latest which 404s
# until a Release is published. Honours GITHUB_TOKEN/GH_TOKEN to lift
# the 60/h unauthenticated rate limit. On failure, writes the reason
# (network|ratelimit|notag) to the file named by $2 so the caller can
# diagnose across the command-substitution subshell.
latest_tag() {
  hdr="$1"
  err_file="$2"
  url="https://api.github.com/repos/$REPO/tags?per_page=100"
  token="${GITHUB_TOKEN:-${GH_TOKEN:-}}"
  if [ -n "$token" ]; then
    body="$(curl -sSL -H "Authorization: Bearer $token" -D "$hdr" "$url" 2>/dev/null)" || { printf 'network' >"$err_file"; return 1; }
  else
    body="$(curl -sSL -D "$hdr" "$url" 2>/dev/null)" || { printf 'network' >"$err_file"; return 1; }
  fi

  status="$(sed -n 's/^HTTP\/[0-9.]* \([0-9][0-9][0-9]\).*/\1/p' "$hdr" | tail -n1)"
  remaining="$(sed -n 's/^[Xx]-[Rr]ate[Ll]imit-[Rr]emaining:[[:space:]]*\([0-9][0-9]*\).*/\1/p' "$hdr" | tail -n1)"
  if [ "$status" = "403" ] || [ "$status" = "429" ] || [ "$remaining" = "0" ] \
     || printf '%s' "$body" | grep -qi 'rate limit'; then
    printf 'ratelimit' >"$err_file"
    return 1
  fi

  # tr splits objects onto their own lines first: sed's greedy `.*`
  # would otherwise grab the *last* tag when the JSON is minified.
  tag="$(printf '%s' "$body" | tr ',' '\n' \
    | sed -n 's/.*"name"[[:space:]]*:[[:space:]]*"\(v[0-9][0-9]*\.[0-9][0-9]*\.[0-9][0-9]*\)".*/\1/p' \
    | head -n1)"
  if [ -z "$tag" ]; then
    printf 'notag' >"$err_file"
    return 1
  fi
  printf '%s\n' "$tag"
}

# ---- system libraries ------------------------------------------------------
# A Linux tarball lists the glibc and libstdc++ its binaries were linked
# against in share/kaikai/REQUIRES. On an older system they do not start, so
# stop before anything is replaced and name both sides.
check_requires() {
  req="$1/share/kaikai/REQUIRES"
  [ -f "$req" ] || return 0
  if "$1/libexec/kaikai/kaic2" --version >/dev/null 2>&1 \
     && "$1/bin/kai" --version >/dev/null 2>&1; then
    return 0
  fi
  need_glibc="$(sed -n 's/^glibc //p' "$req")"
  need_cxx="$(sed -n 's/^glibcxx //p' "$req")"
  have_glibc="$(getconf GNU_LIBC_VERSION 2>/dev/null | sed -n 's/^glibc //p')"
  cxx_lib="$(PATH="$PATH:/sbin:/usr/sbin" ldconfig -p 2>/dev/null \
    | sed -n 's/.*libstdc++\.so\.6 .*=> //p' | head -n1)"
  have_cxx=""
  if [ -n "$cxx_lib" ]; then
    have_cxx="$(grep -ao 'GLIBCXX_[0-9][0-9.]*' "$cxx_lib" 2>/dev/null \
      | sort -u -t. -k2,2n -k3,3n -k4,4n | tail -n1)"
  fi
  err "this kaikai release does not start on this system.
  needs: glibc $need_glibc and libstdc++ GLIBCXX_$need_cxx
  found: glibc ${have_glibc:-none} and libstdc++ ${have_cxx:-none}
Nothing was installed. Upgrade the system, or build kaikai from source."
}

# ---- checksum verification -------------------------------------------------
# The .sha256 file is GNU-style "<hash>  <filename>"; we compare only
# the hash so a renamed download still verifies.
sha256_of() {
  if command -v shasum >/dev/null 2>&1; then
    shasum -a 256 "$1" | awk '{print $1}'
  elif command -v sha256sum >/dev/null 2>&1; then
    sha256sum "$1" | awk '{print $1}'
  else
    err "no sha256 tool (shasum or sha256sum) found"
  fi
}

# ---- swapping a release in -------------------------------------------------
# Replace what release $1 ships in prefix $2 and nothing else: what `kai
# install` or the user keeps there is never moved. The release is copied
# beside its destination first, so a failed copy leaves the prefix as it was;
# the swap is then renames alone, with signals ignored and undone if one fails.
# install.sh and kai-upgrade carry the same text; tests/install_upgrade.sh
# compares them.
swap_release() {
  swap_dir="$(mktemp -d "$2/.kai-swap.XXXXXX")" || return 1
  if ! mkdir "$swap_dir/new" "$swap_dir/old" || ! cp -Rp "$1/." "$swap_dir/new/"; then
    echo "cannot copy the release into $2; nothing was replaced" >&2
    return 1
  fi
  trap '' HUP INT TERM
  swap_done=""
  for swap_path in "$swap_dir/new"/* "$swap_dir/new"/*/*; do
    swap_entry="${swap_path#"$swap_dir/new/"}"
    case "$swap_entry" in
      */*) ;;
      *) [ -f "$swap_path" ] || continue ;;
    esac
    [ -e "$swap_path" ] || continue
    swap_done="$swap_entry $swap_done"
    if ! swap_one "$2"; then
      swap_undo "$2"
      return 1
    fi
  done
  rm -rf "$swap_dir"
  swap_dir=""
  swap_signals
}

swap_one() {
  mkdir -p "$1/$(dirname "$swap_entry")" "$swap_dir/old/$(dirname "$swap_entry")" || return 1
  if [ -e "$1/$swap_entry" ] || [ -L "$1/$swap_entry" ]; then
    mv "$1/$swap_entry" "$swap_dir/old/$swap_entry" || return 1
  fi
  mv "$swap_path" "$1/$swap_entry"
}

# Drop what was moved in, then put back what was moved out.
swap_undo() {
  for swap_entry in $swap_done; do
    [ -e "$swap_dir/new/$swap_entry" ] || rm -rf "$1/$swap_entry"
    [ -e "$swap_dir/old/$swap_entry" ] || [ -L "$swap_dir/old/$swap_entry" ] || continue
    if ! mv "$swap_dir/old/$swap_entry" "$1/$swap_entry"; then
      echo "cannot put $1/$swap_entry back; the previous version is in $swap_dir/old" >&2
      swap_dir=""
      return
    fi
  done
  echo "cannot replace the files in $1; the previous version was put back" >&2
}

# An interrupted run stops with the signal's status; the EXIT trap cleans up.
swap_signals() {
  trap 'exit 129' HUP
  trap 'exit 130' INT
  trap 'exit 143' TERM
}
# ---- end of the swap -------------------------------------------------------

main() {
  need curl
  need tar
  need uname

  detect_platform

  tmp="$(mktemp -d "${TMPDIR:-/tmp}/kaikai-install.XXXXXX")"
  swap_dir=""
  trap 'rm -rf "$tmp" ${swap_dir:+"$swap_dir"}' EXIT
  swap_signals

  info "==> resolving latest kaikai release"
  tarball_url=""
  want=""
  entry=""
  entry="$(manifest_entry "$PLATFORM" "$tmp/latest.json")" || true
  if [ -n "$entry" ]; then
    tag="$(printf '%s' "$entry" | cut -f1)"
    tarball_url="$(printf '%s' "$entry" | cut -f2)"
    want="$(printf '%s' "$entry" | cut -f3)"
  else
    tag="$(latest_tag "$tmp/tags.hdr" "$tmp/tags.err")" || true
    if [ -z "$tag" ]; then
      case "$(cat "$tmp/tags.err" 2>/dev/null)" in
        network)   err "cannot reach $(dist_base) or github.com — check your network connection" ;;
        ratelimit) err "GitHub API rate limit reached (60/h unauthenticated). Retry in a few minutes, or set GITHUB_TOKEN." ;;
        *)         err "could not find a release tag matching v<major>.<minor>.<patch> on GitHub" ;;
      esac
    fi
  fi

  tarball="kaikai-$tag-$PLATFORM.tar.gz"
  if [ -z "$tarball_url" ]; then
    tarball_url="https://github.com/$REPO/releases/download/$tag/$tarball"
  fi
  info "==> downloading $tarball"

  curl -fsSL -o "$tmp/$tarball" "$tarball_url" \
    || err "failed to download $tarball from $tarball_url"

  if [ -z "$want" ]; then
    curl -fsSL -o "$tmp/$tarball.sha256" "$tarball_url.sha256" \
      || err "failed to download $tarball.sha256"
    want="$(awk '{print $1}' "$tmp/$tarball.sha256")"
  fi

  info "==> verifying checksum"
  got="$(sha256_of "$tmp/$tarball")"
  if [ "$want" != "$got" ]; then
    err "checksum mismatch for $tarball
  expected: $want
  actual:   $got
The download is corrupt or tampered — aborting."
  fi
  info "    ok ($got)"

  # The tarball holds a single top-level dir (kaikai-<tag>-<platform>/);
  # unpack and check it in a scratch dir, then swap its contents into
  # $PREFIX, over a prior install when there is one.
  mkdir -p "$tmp/unpack"
  tar -xzf "$tmp/$tarball" -C "$tmp/unpack"
  top="$tmp/unpack/kaikai-$tag-$PLATFORM"
  [ -d "$top" ] || top="$(find "$tmp/unpack" -mindepth 1 -maxdepth 1 -type d | head -n1)"
  [ -d "$top" ] || err "unexpected tarball layout: no top-level directory"
  [ -x "$top/bin/kai" ] || err "tarball missing bin/kai"
  check_requires "$top"

  info "==> extracting to $PREFIX"
  mkdir -p "$PREFIX"
  swap_release "$top" "$PREFIX" || err "cannot install into $PREFIX"

  [ -x "$BIN_DIR/kai" ] || err "install failed: $BIN_DIR/kai not executable"

  add_to_path
  add_completion_path
  info "==> installed kaikai $tag to $PREFIX"
  "$BIN_DIR/kai" --version >&2 || true

  info ""
  info "kaikai is installed. To use it in this shell now:"
  info "    $path_line"
  info "Open a new terminal (or source your profile) for it to persist."
  info "Upgrade later with: kai upgrade"
}

# ---- PATH wiring -----------------------------------------------------------
# The line after the last `$1` marker in file $2: what the newest run wired.
wired_line() {
  [ -f "$2" ] || return 0
  awk -v marker="$1" 'found { last = $0; found = 0 } $0 == marker { found = 1 } END { print last }' "$2"
}

# Append a PATH line, under a marker comment, to the file the user's shell
# reads at startup. A re-run into the same prefix adds nothing; one into
# another prefix adds a line that goes ahead of the old one.
add_to_path() {
  path_line="export PATH=\"$BIN_DIR:\$PATH\""
  marker="# added by kaikai install.sh"

  shell_name="$(basename "${SHELL:-}")"
  case "$shell_name" in
    zsh)  profile="${ZDOTDIR:-$HOME}/.zprofile" ;;
    bash)
      if [ -f "$HOME/.bash_profile" ]; then profile="$HOME/.bash_profile";
      else profile="$HOME/.profile"; fi ;;
    fish)
      profile="${XDG_CONFIG_HOME:-$HOME/.config}/fish/conf.d/kaikai.fish"
      path_line="set -gx PATH \"$BIN_DIR\" \$PATH" ;;
    *)    profile="$HOME/.profile" ;;
  esac

  if [ "$(wired_line "$marker" "$profile")" = "$path_line" ]; then
    info "    PATH already configured in $profile"
    return 0
  fi

  mkdir -p "$(dirname "$profile")" 2>/dev/null || :
  {
    printf '\n%s\n' "$marker"
    printf '%s\n' "$path_line"
  } >> "$profile" || {
    info "Could not write $profile. Add this line manually:"
    info "    $path_line"
    return 0
  }
  info "    added $BIN_DIR to PATH in $profile"
}

# ---- completion wiring -----------------------------------------------------
# Point the user's shell at $PREFIX/share, where `kai install` drops the
# completions a package declares. Wired once here so every later install
# just works, with no per-package step and no root.
#
# zsh PREPENDS to fpath. Appended, a stock function of the same name still
# wins — zsh's `_mh` claims `mark`, and returns non-zero rather than
# declining, which suppresses even file completion.
#
# The interactive rc file, not the login profile: fpath must be set before
# compinit runs, and fish reads only conf.d/.
add_completion_path() {
  marker="# added by kaikai install.sh (completions)"
  shell_name="$(basename "${SHELL:-}")"

  case "$shell_name" in
    zsh)
      rc="${ZDOTDIR:-$HOME}/.zshrc"
      line="fpath=(\"$PREFIX/share/zsh/site-functions\" \$fpath)" ;;
    bash)
      rc="$HOME/.bashrc"
      line="for f in \"$PREFIX/share/bash-completion/completions/\"*; do [ -r \"\$f\" ] && . \"\$f\"; done" ;;
    fish)
      rc="${XDG_CONFIG_HOME:-$HOME/.config}/fish/conf.d/kaikai.fish"
      line="set -p fish_complete_path \"$PREFIX/share/fish/vendor_completions.d\"" ;;
    *)
      return 0 ;;
  esac

  if [ "$(wired_line "$marker" "$rc")" = "$line" ]; then
    info "    completions already configured in $rc"
    return 0
  fi

  mkdir -p "$(dirname "$rc")" 2>/dev/null || :
  {
    printf '\n%s\n' "$marker"
    printf '%s\n' "$line"
  } >> "$rc" || {
    info "Could not write $rc. Add this line manually:"
    info "    $line"
    return 0
  }
  info "    wired package completions in $rc"
}

main "$@"
