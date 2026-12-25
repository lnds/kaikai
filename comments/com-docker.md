# com: docker

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `docker/mn-debug.Dockerfile`

### 44-45  net 1, risk low, false-comment
- **Claim** (P277-29, C4-false-comment, 44-45): Comment says perf_event_paranoid is set defensively here, but no instruction sets it; only ENV CC=cc follows.
  - Evidence: Line 46 is `ENV CC=cc`. tools/mn-debug.sh lines 19-21 say the sysctl cannot be passed under Docker Desktop.
  - Defence: No instruction sets perf_event_paranoid. The requirement is already explained accurately in tools/mn-debug.sh.
- **Second judge** (remove, net 1, risk low): Nothing sets the sysctl here. Keep one line: rr needs a low perf_event_paranoid on the host.
