# tst: docs

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `docs/formal/FiberWorker.tla`

### 521-521  net 1, risk low, test-cannot-fail
- **Claim** (P277-7, T4-redundant-test, 521-521): Invariant StackOnOneWorker is implied by NoFiberOnTwoWorkers and cannot be violated on its own.
  - Evidence: It counts {w : running[w] = G /\ ctx \in Segs}, a subset of the set Runs(G) bounds to 1 at line 493. The cfg files check both. Removal also needs the name dropped from the cfgs and README.
  - Defence: G is in Fibers when WithGen, and otherwise never runs, so NoFiberOnTwoWorkers implies it. All 8 cfgs that list it also list NoFiberOnTwoWorkers. Removal also needs those cfg lines and README line 306.
- **Second judge** (remove, net 9, risk low): The set {w : running[w]=G /\ ctx in Segs} is a subset of the one Runs(G) counts, and G is in Fibers when WithGen, so NoFiberOnTwoWorkers implies it. Also drop the line in the 8 .cfg files and the README mention.

## `docs/formal/PerceusBinders.lean`

### 408-411  net 4, risk low, test-cannot-fail
- **Claim** (P277-2, T1-cant-fail, 408-411): never_both_payers filters for more than one release, but every branch of letReleases returns a list of at most one element, whatever letPayer decides.
  - Evidence: letReleases (287-292): each match arm is [x] or []. No change to the payer rule can turn the theorem red. A second release is already covered by let_binders_sound (soundFor true requires length 1).
  - Defence: Every letReleases arm returns at most one element, so no change to letPayer can fail it. A second element added to an arm would already break let_binders_sound. docs/formal/README.md around line 214 names the theorem and would need the same edit.
- **Second judge** (remove, net 6, risk low): letReleases returns at most one site in every branch. let_binders_sound over the same space (4,4) requires exactly one, so it fails under any change that would break this theorem. README line 214 names never_both_payers and needs an edit.
