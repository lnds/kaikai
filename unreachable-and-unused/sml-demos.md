# sml: demos

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `demos/9d9l/Makefile`

### 7-9  net 3, risk low, legacy
- **Claim** (P274-10, K1-unset-knob, 7-9): PRELUDES is always empty, and its comment narrates the retired --prelude flag.
  - Evidence: PRELUDES := is the only definition in this file, and nothing overrides it. It is expanded once at line 38.
  - Defence: git grep for PRELUDES shows only the empty definition and one expansion, with no override in scripts or CI. Line 10 (STDLIB) is live and must stay; line 38 is edited in place.
- **Claim** (X-knobs-6, K1-unset-knob, 7-9): PRELUDES is an always-empty variable left from the retired --prelude flag, with a history comment above it. The expansion at line 38 goes too.
  - Evidence: The only definition is `PRELUDES :=` at line 9 and the only use is line 38. Nothing overrides it, and the comment narrates the retirement of --prelude.
  - Defence: PRELUDES is defined empty and used only at line 38; nothing in the tree overrides it. The two comment lines narrate the retired --prelude flag, and the automatic loading of core modules carries no trap for this Makefile. Edit line 38 too.
- **Second judge** (remove, net 3, risk low): PRELUDES is empty, expanded once at line 38, and no caller passes it on a make command line. Drop the variable, its retired-flag comment and the expansion.

## `demos/blackjack/main.kai`

### 91-92  net 1, risk low, unused-option
- **Claim** (P274-27, A1-speculative, 91-92): dealer_min is threaded into deal and discarded.
  - Evidence: `let _ = dealer_min`; the only caller passes 17 (line 101). Dropping the parameter also edits the signature and call.
  - Defence: dealer_min is discarded by `let _` and has a single caller. Nothing else imports the demo.
- **Second judge** (remove, net 1, risk low): dealer_min is only bound to _ and deal has one caller. Output is unchanged; the signature and call are edited in place.

## `demos/vs/Makefile`

### 7-9  net 3, risk low, legacy
- **Claim** (P277-22, K1-unset-knob, 7-9): PRELUDES is an always-empty variable left after --prelude was retired, with a history comment.
  - Evidence: 'PRELUDES :=' is used only at line 38 and nothing sets it. The demos Makefile target passes only DEMOS=$@.
  - Defence: PRELUDES is used only at line 38 and no caller, CI file or script sets it; --prelude is retired.
- **Claim** (X-knobs-7, K1-unset-knob, 7-9): Same always-empty PRELUDES variable and retired-flag comment as in demos/9d9l. The expansion at line 38 goes too.
  - Evidence: The only definition is `PRELUDES :=` at line 9 and the only use is line 38. Nothing overrides it.
  - Defence: Same as demos/9d9l: an always-empty variable with no override anywhere, plus a history comment. Edit the expansion at line 38 too.
- **Second judge** (remove, net 3, risk low): Same empty PRELUDES plus retired-flag comment, expanded only at line 38, with no override anywhere.
