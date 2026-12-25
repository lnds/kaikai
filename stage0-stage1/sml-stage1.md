# sml: stage1

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `stage1/compiler.kai`

### 2060-2064  net 4, risk low, pointless-wrapper
- **Claim** (P457-19, W1-passthrough, 2060-2064): parse_record_pattern_fields matches r.r only to rebuild the PPat it already has.
  - Evidence: Both arms return PPat{p: r.p, r: r.r}, which is r.
  - Defence: Both arms return the same PPat as r.
- **Second judge** (remove, net 4, risk low): parse_pattern already returns a PPat. Both match arms rebuild the same p and r, so the if-branch can be `parse_pattern(p_advance(p1))`. Stage1 is frozen, but this changes no behaviour.

### 2195-2200  net 4, risk low, impossible-case
- **Claim** (P457-21, A1-speculative, 2195-2200): parse_decl encodes `pub` as a PTy holding a dummy type and then decodes it into a Bool.
  - Evidence: is_pub_r is only used to derive is_pub and p1. A Bool from tk_is(t.kind, TkPub) gives both.
  - Defence: The dummy TyName is never read; is_pub_r only yields is_pub and p1.
- **Second judge** (remove, net 4, risk low): is_pub_r only encodes a Bool through a dummy TyName. `is_pub = tk_is(t.kind, TkPub)` plus a conditional p_advance is equivalent, turning 6 lines into 2.

### 2236-2240  net 4, risk low, pointless-wrapper
- **Claim** (P457-20, W1-passthrough, 2236-2240): parse_fn_decl matches rt.r only to rebuild the same PTy.
  - Evidence: Both arms return PTy{p: rt.p, r: rt.r}.
  - Defence: Both arms return the same PTy as rt.
- **Second judge** (remove, net 4, risk low): parse_type returns PTy and the match rebuilds the same p and r, so ret_r can take parse_type's result directly.

### 7280-7280  net 1, risk low, impossible-case
- **Claim** (P463-3, D1-impossible, 7280-7280): The MHelp arm in compile_source is unreachable.
  - Evidence: compile_source has one caller, run (7340), and run returns on MHelp at 7328 before calling it. The '_' arm keeps the match exhaustive.
  - Defence: grep over stage1 finds one compile_source caller (7340), inside run, which returns on MHelp first. The '_' arm keeps the match exhaustive. It is a one-line gain in a frozen stage.
- **Second judge** (remove, net 1, risk low): The only caller of compile_source is run(), inside the `_` branch after MHelp has already been handled. The `_` arm keeps the match exhaustive.
