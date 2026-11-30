#!/bin/sh
# What a tier1 workflow run does on this event, printed as one word:
#   full    the whole suite
#   caches  only the builds whose caches pull requests restore from main
#   none    a scheduled run with nothing to test since a green full run
#
#   tools/ci-run-scope.sh <workflow file>
#
# Reads GITHUB_EVENT_NAME; a scheduled run also needs GITHUB_REPOSITORY,
# GH_TOKEN and the git history.
set -eu

workflow="${1:?usage: ci-run-scope.sh <workflow file>}"

case "$GITHUB_EVENT_NAME" in
  push) echo caches; exit 0 ;;
  schedule) ;;
  *) echo full; exit 0 ;;
esac

# A scheduled run that tested nothing is green too: its commit differs only in
# docs from a green one, so it is as good a base. An unanswered query yields no
# base, and no base means the full suite.
last="$(for event in schedule workflow_dispatch; do
  gh api "repos/$GITHUB_REPOSITORY/actions/workflows/$workflow/runs?branch=main&event=$event&status=success&per_page=1" \
    --jq '.workflow_runs[] | "\(.created_at) \(.head_sha)"'
done | sort | tail -n 1 | cut -d' ' -f2)"

# The ignored paths are the push trigger's `paths-ignore`. Without
# --no-renames, code moved under docs/ would list only its new name.
if [ -n "$last" ] && changed="$(git diff --no-renames --name-only "$last" HEAD)" &&
  ! printf '%s\n' "$changed" | grep -Evq '^(docs/|[^/]+\.md$|LICENSE$|VERSION$|\.cz\.toml$|$)'; then
  echo "nothing to test since the green run of $last" >&2
  echo none
else
  echo "last green full run: ${last:-none found}" >&2
  echo full
fi
