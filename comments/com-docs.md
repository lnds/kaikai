# com: docs

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `docs/formal/PerceusBinders.lean`

### 228-234  net 2, risk low, history-comment
- **Claim** (P277-5, C2-history, 228-234): Doc comment narrates an earlier draft of the model that invented a tail payer. The fact that the tail is a site, not a payer, can stay.
  - Evidence: 'An earlier draft of this model invented a `tail` payer; the shipped type has none.' The README already records this correction.
  - Defence: The 'earlier draft' sentence is narrative, and docs/formal/README.md already records that correction. Keep the statement that the tail is a site, not a payer.
- **Second judge** (remove, net 2, risk low): The earlier-draft sentence is narrative. The statement that tail is a site, not a payer, stays.

### 377-388  net 8, risk low, bloated-comment
- **Claim** (P277-6, C3-bloat, 377-388): The story of the two non-complementary predicates and its measurements is retold here after the header (49-53) and the section comment (210-219).
  - Evidence: Same is_fresh_alloc / pcs_rhs_is_bare_var / 'leaked 30' narrative at 215-219 and 380-388, and again in docs/formal/README.md.
  - Defence: The same two-predicate story and measurements are in the section comment above (210-219) and in README.md. A short note on what letLeak is should remain.
- **Second judge** (remove, net 8, risk low): The predicate story and measurements are already in the header and section comment. Keep the regression-case synopsis and the single-predicate invariant.
