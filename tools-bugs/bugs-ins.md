# Bugs: ins

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. "First report" is what the reader wrote, "defence" what the agent told to refute it answered, "reproduction" what an independent agent ran.


## Re-running install.sh deletes the whole prefix, including binaries and completions from `kai install`

- id P433-B1, high, reproduced
- `install.sh:228`

**Impact.** Data loss: every package installed with `kai install` (binary, completions, ledger) is silently removed by re-running the documented curl|sh installer. Any other content in a custom KAIKAI_HOME is removed too.

**Cause.** `rm -rf "$PREFIX"` (line 228) with no stash and restore, although tools/kai/plugins/kai-upgrade deliberately preserves the ledger binaries and completions.

**First report.** Re-running the installer deletes the whole prefix, including user packages installed by `kai install`.

`kai install <pkg>` puts a binary in ~/.kaikai/bin, completions in ~/.kaikai/share and a ledger in .kai-installed. Running the curl|sh installer again does rm -rf "$PREFIX" and all of them are lost. KAIKAI_HOME pointed at a shared directory would be wiped too.

Evidence: tools/kai/cli_install.kai:77 installs into home/bin; tools/kai/plugins/kai-upgrade:297-330 deliberately stashes and restores the ledger binaries and completions, while install.sh:227-231 does not.

**Defence (confirmed-by-reading).** install.sh:228 does rm -rf "$PREFIX" with no stash. In an installed prefix, cli_layout.home is the prefix itself, so kai install writes bin/, share/ and .kai-installed there. kai-upgrade preserves them and install.sh does not. No guard found.

**Reproduction.**

```
Real install.sh run offline with env -i, HOME and KAIKAI_HOME in a temp folder, KAIKAI_DIST_BASE=file://... serving a stub v9.9.9 tarball. Prefix seeded with bin/userpkg, share/fish/vendor_completions.d/userpkg.fish and .kai-installed. Expected: user packages survive, as with `kai upgrade`. Actual: exit 0 and the only file left is ./bin/kai.
```


## kai upgrade deletes user binaries when stashing them fails

- id P511-B7, high, reproduced
- `tools/kai/plugins/kai-upgrade:316`

**Impact.** Permanent loss of user-installed binaries with a success message. The trigger is narrow: an unreadable file was used here; with a full disk the space would have to run out exactly at the stash step, since download and unpack into the same tmp abort first. The completions stash has the same pattern (confirmed by reading only).

**Cause.** tools/kai/plugins/kai-upgrade cmd_upgrade: `cp -p ... 2>/dev/null || :` (and the completions tar pipeline `|| :`) followed by an unconditional `rm -rf "$prefix/$d"`; the restore cp also swallows errors and the EXIT trap removes the stash.

**First report.** Failures while stashing user binaries and completions are swallowed before bin/ and share/ are wiped.

With a full TMPDIR the cp into the stash fails, `rm -rf "$prefix/$d"` still runs, and the user's installed binaries are lost with no message.

Evidence: Line 316 `cp -p ... 2>/dev/null || :` (and lines 308-310) followed by the unconditional rm -rf at line 323.

**Defence (confirmed-by-reading).** The stash cp ends in `2>/dev/null || :` and rm -rf follows unconditionally; a scratch snippet of that logic under set -eu lost the file. The window is narrow: the download and unpack into the same TMPDIR must succeed first and only the stash cp fail.

**Reproduction.**

```
Copy tools/kai/plugins/kai-upgrade to a scratch folder. Fake prefix with VERSION=0.1.0, bin/mytool (chmod 000 to make cp fail) and .kai-installed listing `mytool`; fake release v9.9.9 (tarball plus latest.json) served by file://. Run `KAIKAI_HOME=<prefix> KAIKAI_DIST_BASE=file://<dist> TMPDIR=<scratch> sh kai-upgrade`. Expected: abort before wiping bin/. Actual: '==> upgraded to kaikai 9.9.9', rc=0, no warning, and bin/ contains only kai; mytool is gone.
```


## kai upgrade: the INT/TERM trap deletes the staging dir and does not exit, so an interrupted swap destroys the install and reports success

- id P511-B8, high, reproduced
- `tools/kai/plugins/kai-upgrade:226`

**Impact.** A TERM delivered only to the shell during the swap leaves kai uninstalled, loses binaries added by `kai install`, and exits 0. The window is narrow (widened here with the shim).

**Cause.** `trap 'rm -rf "$tmp"' EXIT INT TERM` has no exit for INT/TERM, so the script resumes with $top and both stashes deleted. Adding exit alone would stop the false success but not the loss, because the EXIT trap still deletes the stash after bin has been removed.

**First report.** The INT/TERM trap removes $tmp but does not exit.

A TERM delivered during the install swap runs the trap, deletes the stash and unpacked release, and the shell then continues the script.

Evidence: `trap 'rm -rf "$tmp"' EXIT INT TERM`: a POSIX signal trap without exit resumes execution.

**Defence (confirmed-by-running).** A scratch sh snippet with the same trap under set -eu: after TERM the script resumed with $tmp deleted and exited 0. In the swap loop, $top is then gone and the stash restore finds nothing, so user binaries in an already wiped bin/ are lost. The real upgrader was not run.

**Reproduction.**

```
Harness in a scratch folder: line 226 of tools/kai/plugins/kai-upgrade plus the block from '# Swap contents in place' to '"$prefix/bin/kai" --version', over a fake prefix (bin/kai, bin/mytool listed in .kai-installed) and a fake unpacked release. An rm shim sleeps 2s after removing prefix/bin. Run `PATH=shim:$PATH sh swap.sh & p=$!; sleep 0.8; kill -TERM $p; wait $p`.
Expected: abort with non-zero status and the user's binaries preserved.
Actual: 'cd: .../unpack/top: No such file or directory', then '==> upgraded to kaikai 9', rc=0; prefix/bin no longer exists and mytool is lost. A minimal trap-only script also continues after TERM under /bin/sh and dash, with rc=0.
```


## Release tarballs ship without any license file, and the failed copy is masked

- id P433-B2, medium, reproduced
- `scripts/build-release.sh:286`

**Impact.** Release tarballs carry neither the MIT nor the Apache-2.0 text, which both licenses ask to accompany distributions. The header (line 33) and layout promise a LICENSE, and README links to files that are not in the tarball.

**Cause.** The script copies a file named LICENSE that does not exist since the repo is dual licensed, and `2>/dev/null || true` hides the error. No other line in the script or in release.yml copies the license files.

**First report.** Release tarballs ship without any license file, and the failure is masked.

`cp LICENSE "$STAGE/LICENSE" 2>/dev/null || true` fails silently on every release because the repo has no LICENSE, only LICENSE-APACHE and LICENSE-MIT.

Evidence: git ls-files 'LICENSE*' returns LICENSE-APACHE and LICENSE-MIT only; the header at line 33 lists LICENSE in the layout.

**Defence (confirmed-by-reading).** The repo has only LICENSE-APACHE and LICENSE-MIT, so cp LICENSE fails and is swallowed by '|| true'. No other step in release.yml or the script adds a license to the stage.

**Reproduction.**

```
scripts/build-release.sh:286 is `cp LICENSE "$STAGE/LICENSE" 2>/dev/null || true`. Run from the repo root with STAGE set to an empty scratch dir. Expected: license text lands in the stage. Actual: rc=0 and the stage is empty. Without the redirect and `|| true` it prints `cp: LICENSE: No such file or directory`, rc=1. The repo has only LICENSE-APACHE and LICENSE-MIT. The installed 0.210.2 tree (~/.kaikai) has README.md and no license file.
```


## fish users get a POSIX PATH line in ~/.profile and are told PATH was configured

- id P433-B4, medium, reproduced
- `install.sh:257`

**Impact.** In a new fish session `kai` is not on PATH although the installer reported it was added.

**Cause.** add_to_path's case has no fish arm and falls into `*` (~/.profile), while add_completion_path does handle fish.

**First report.** fish users get no working PATH entry but are told it was added.

With SHELL=/usr/bin/fish, add_to_path falls into '*' and appends `export PATH=...` to ~/.profile, which fish does not read, then prints 'added ... to PATH'. `kai` is not found in a new terminal.

Evidence: The case at 257-263 has no fish arm, while add_completion_path (305-307) does handle fish.

**Defence (confirmed-by-running).** Ran the extracted add_to_path with SHELL=/usr/bin/fish: it appended 'export PATH=...' to ~/.profile and reported PATH added. fish does not read that file, and there is no fish arm.

**Reproduction.**

```
Same sandboxed run with SHELL=/usr/bin/fish. Output: 'added <prefix>/bin to PATH in <home>/.profile'. ~/.profile contains `export PATH="<prefix>/bin:$PATH"`; conf.d/kaikai.fish holds only the fish_complete_path line. (fish itself is not installed here; fish does not read ~/.profile.)
```


## [low, confirmed once] install.sh:271

Reinstalling into a different KAIKAI_HOME leaves PATH pointing at the old prefix.

Install once to ~/.kaikai, then run with KAIKAI_HOME=/opt/kk: the marker is already in the profile, so it prints 'PATH already configured' and /opt/kk/bin is never added.

Evidence: Lines 271-273 test only for the marker comment, not for the line with $BIN_DIR.

Defence (confirmed-by-running): Ran add_to_path twice with a different BIN_DIR: the second run printed 'PATH already configured' and the profile kept only the old prefix.
