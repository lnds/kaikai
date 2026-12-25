# com: .cz.toml

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `.cz.toml`

### 17-22  net 3, risk low, history-comment
- **Claim** (P265-4, C4-false-comment, 17-22): Comment says each bump commit costs ~2-3 minutes of tier1, and carries a date and version anecdote. Only the reason for not adding [skip ci] needs to stay.
  - Evidence: tier1.yml push paths-ignore lists '*.md', VERSION and .cz.toml (lines 18-22), which is the bump diff. CLAUDE.md:101 says those bump commits are skipped. Lines 21-22 '2026-05-10 (v0.51.0 silently skipped release...)' are history.
  - Defence: The bump commit 0598d838f touches only .cz.toml, CHANGELOG.md and VERSION, all covered by paths-ignore in tier1.yml and tier1-native.yml, so the '2-3 minutes of tier1' is false. Keep the reason for not adding [skip ci] (it would block the tag-triggered release.yml). doc-blocks-main still runs on the CHANGELOG.md push.
- **Claim** (X-comments-history-124, C2-history, 21-22): 'Tag was confirmed... 2026-05-10 (v0.51.0 silently skipped release)'
  - Evidence: dated incident
  - Defence: Dated incident; lines 17-20 give the reason for not skipping CI and stay.
- **Second judge** (remove, net 3, risk low): Keep the [skip ci] trap (it would block tag-triggered release.yml); drop the cost estimate and the dated anecdote.
