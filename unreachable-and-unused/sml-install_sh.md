# sml: install.sh

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `install.sh`

### 265-269  net 5, risk low, impossible-case
- **Claim** (P433-4, D1-impossible, 265-269): The 'could not determine a shell profile' branch is unreachable (the comment at line 250 and the profile="" at 255 go with it).
  - Evidence: Every arm of the case at 257-263, including '*', assigns a non-empty profile.
  - Defence: Every case arm, including '*', assigns a non-empty string, so [ -z "$profile" ] can never be true. The profile="" line and the comment sentence at line 250 can go too. No test extracts add_to_path.
- **Claim** (X-gates-ci-14, D1-impossible, 265-269): The 'Could not determine a shell profile' branch cannot run.
  - Evidence: Every arm of the case at lines 257-263 (zsh, bash with both outcomes, `*`) assigns a non-empty `profile`.
  - Defence: Every case arm assigns a non-empty profile. I ran add_to_path with SHELL set to fish, zsh, bash and empty, and the branch never ran. The header comment sentence about printing the line when no profile is found should go with it.
- **Second judge** (remove, net 7, risk low): Every arm of the case assigns a non-empty profile path, so `-z "$profile"` cannot be true. No test matches the message. Count includes the profile="" line and the comment sentence about this fallback.
