# sml: docs

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `docs/formal/PerceusBinders.lean`

### 323-326  net 4, risk low, impossible-case
- **Claim** (P277-4, D1-impossible, 323-326): letSelfCallNeedsTail is implied by letNotTcoHandoff, which is conjoined with it in letReachable.
  - Evidence: letNotTcoHandoff = !c.tailSelfCall (333); letSelfCallNeedsTail = !c.tailSelfCall || c.inTail (325-326). Both are used only in letReachable (336-338).
  - Defence: !tailSelfCall implies !tailSelfCall || inTail, and both are conjoined only in letReachable (also edit line 337). The one argument for keeping it is that it would matter if the goto ledger were modelled and letNotTcoHandoff dropped.
- **Second judge** (remove, net 4, risk low): (!tailSelfCall || inTail) && !tailSelfCall reduces to !tailSelfCall. The only use is in letReachable and no proof unfolds the def, so the native_decide counts are unchanged.
