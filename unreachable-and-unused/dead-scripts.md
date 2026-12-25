# dead: scripts

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `scripts/build-release.sh`

### 263-265  net 3, risk low, dead-code
- **Claim** (P433-14, G1-dead, 263-265): demos/baseline.txt is shipped into share/kaikai/demos (also lines 28 and 74) with no installed reader.
  - Evidence: grep for baseline.txt and share/kaikai/demos outside docs finds only build-release.sh and the repo-only demos gate in Makefile:170/1574; nothing in tools/kai, install.sh or kai-upgrade reads it.
  - Defence: Searched the whole tree: no reader of share/kaikai/demos in tools/kai, install.sh, kai-upgrade or release.yml; the only baseline.txt reader is the repo demos gate. It came with the first release script (c4342aefd) with no stated consumer. The external Homebrew formula could not be inspected. Lines 28 and 74 go with it.
- **Second judge** (remove, net 5, risk low): I found no reader of share/kaikai/demos in the driver, compiler, install.sh or tests; the old 'demos baseline' field in --version is now forbidden by test-kai-cli. The header line and the mkdir entry go too. An out-of-tree formula was not checked.
