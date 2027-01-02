#!/usr/bin/env bash
# tools/test-prebuilt-kaic2.sh — hermetic test of tools/prebuilt-kaic2.sh.
#
# Runs the script from a worktree of a normal clone and from one of a bare
# clone. The fixture repository stubs the boot release and the build, so the
# commands run in seconds with no network and no compiler. The fixture stays in
# the temporary directory. PREBUILT_SH names another script to test.

set -eu
unset KAI_PREBUILT_KEEP KAIC_BOOT_ROOT

HERE="$(cd "$(dirname "$0")" && pwd)"
PREBUILT_SH="${PREBUILT_SH:-$HERE/prebuilt-kaic2.sh}"

work="$(cd "$(mktemp -d "${TMPDIR:-/tmp}/prebuilt-kaic2-test.XXXXXX")" && pwd -P)"
log=/dev/null
fail() { echo "test-prebuilt-kaic2: FAIL: $1 (fixture in $work)" >&2; [ ! -s "$log" ] || cat "$log" >&2; exit 1; }

# No repository above the clones may stand in for one the script fails to find.
export GIT_CEILING_DIRECTORIES="$work"

up="$work/upstream"
mkdir -p "$up/tools/kai/plugins" "$up/stage0" "$up/stage2/runtime" "$up/stdlib"
echo 9.9.9     > "$up/VERSION"
echo hanga-roa > "$up/EDITION"
for f in tools/kai/plugins/p stage0/runtime.h stage2/runtime.h stage2/runtime/r.h stdlib/x.kai stage2/main.kai; do
  echo x > "$up/$f"
done
cp "$PREBUILT_SH" "$up/tools/prebuilt-kaic2.sh"
cat > "$up/tools/kaic-boot.sh" <<'EOF'
#!/bin/sh
echo "kaikai-v$(cat "$KAIC_BOOT_ROOT/VERSION")-stub 0000"
EOF
# The stub kaic2 emits the C it was "linked" from: the fixed point.
cat > "$up/stub-kaic2" <<'EOF'
#!/bin/sh
echo "/* stage2 */"
EOF
cat > "$up/Makefile" <<'EOF'
kaic2:
	mkdir -p stage2/build
	./stub-kaic2 > stage2/build/stage2.c
	cp stub-kaic2 stage2/kaic2
	echo "boot=release kaikai-v$$(cat VERSION)-stub 0000" > stage2/build/kaic2.id
bin/kai:
	mkdir -p bin
	git rev-parse HEAD > bin/kai
EOF
chmod +x "$up/tools/prebuilt-kaic2.sh" "$up/tools/kaic-boot.sh" "$up/stub-kaic2"
git init -q -b main "$up"
git -C "$up" add -A
git -C "$up" -c user.name=t -c user.email=t@t -c commit.gpgsign=false commit -qm fixture
sha="$(git -C "$up" rev-parse HEAD)"

git clone -q "$up" "$work/normal"
git clone -q --bare "$up" "$work/bare"
git -C "$work/bare" config remote.origin.fetch '+refs/heads/*:refs/remotes/origin/*'
git -C "$work/bare" fetch -q origin

check() { # kind
  local kind="$1" p=tools/prebuilt-kaic2.sh stored got
  log="$work/log-$kind"
  export KAI_PREBUILT_STORE="$work/store-$kind"
  stored="$KAI_PREBUILT_STORE/$sha-v9.9.9-stub"
  git -C "$work/$kind" worktree add -q --detach "$work/wt-$kind" "$sha"
  cd "$work/wt-$kind"

  if "$p" has >"$log" 2>&1; then fail "$kind: has found a build in an empty store"; fi
  "$p" build >"$log" 2>&1 || fail "$kind: build"
  [ "$(cat "$stored/bin/kai")" = "$sha" ] || fail "$kind: build stored no build of $sha"
  [ -f "$stored/stdlib/x.kai" ] || fail "$kind: the stored build lacks the commit's stdlib"
  "$p" has >"$log" 2>&1 || fail "$kind: has misses the stored build"
  got="$("$p" path 2>"$log")" || fail "$kind: path"
  [ "$got" = "$stored" ] || fail "$kind: path printed [$got], not [$stored]"
  "$p" seed >"$log" 2>&1 || fail "$kind: seed"
  cmp -s stage2/kaic2 "$stored/stage2/kaic2" || fail "$kind: seed restored no kaic2"
  [ "$(cat bin/kai)" = "$sha" ] || fail "$kind: seed restored no bin/kai"

  # A store whose build tree is another clone's, and the lock of a killed run.
  git init -q "$work/other-$kind"
  git -C "$work/other-$kind" -c user.name=t -c user.email=t@t -c commit.gpgsign=false commit -q --allow-empty -m other
  rm -rf "${stored:?}" "${KAI_PREBUILT_STORE:?}/tree"
  git -C "$work/other-$kind" worktree add -q --detach "$KAI_PREBUILT_STORE/tree" HEAD
  mkdir "$KAI_PREBUILT_STORE/lock"
  echo 999999999 > "$KAI_PREBUILT_STORE/lock/pid"
  "$p" build >"$log" 2>&1 || fail "$kind: build over another clone's tree and a dead lock"
  [ "$(cat "$stored/bin/kai")" = "$sha" ] || fail "$kind: rebuilt no build of $sha"
  echo "test-prebuilt-kaic2: ok — build, has, path and seed from a worktree of a $kind repository"
}

check normal & normal=$!
check bare & bare=$!
rc=0
wait "$normal" || rc=1
wait "$bare" || rc=1
exit $rc
