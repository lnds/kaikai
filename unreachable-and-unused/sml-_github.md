# sml: .github

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `.github/workflows/release.yml`

### 61-62  net 2, risk low, unused-option
- **Claim** (X-gates-ci-7, K1-unset-knob, 61-62): The build job declares an output `version` that no job reads.
  - Evidence: release.yml has no `needs.build.outputs` reference. The other `outputs.version` uses are step outputs (steps.meta, and steps.tag in update-tap).
  - Defence: No needs.build.outputs reference in release.yml. The workflow is not reusable (no workflow_call), so nothing outside can read it.
- **Second judge** (remove, net 2, risk low): No needs.build.outputs reference in release.yml (only needs.build.result), and there is no workflow_call. The version reads inside the job use steps.meta directly.
