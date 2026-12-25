# dup: examples

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `examples/cache/nmodular_planted_object.sh`

### 17-27  net 7, risk low, duplicate-logic
- **Claim** (P280-29, X1-duplicate, 17-27): The native-capability probe and SKIP block is copied across the nmodular_* and stress scripts; a sourced helper would serve all of them.
  - Evidence: Same body in nmodular_opt_level_key.sh:17-27, nmodular_readonly_cache.sh:14-25, nmodular_runtime_cc_identity.sh:15-26, nmodular_shared_test_roots.sh:21-31, nmodular_subdir_import_routing.sh:28-38, nmodular_toolchain_bump.sh:25-35, stress_nmodular_cold_pool.sh:26-36.
  - Copy that stays: examples/cache/nmodular_opt_level_key.sh:17
  - Defence: All probe bodies compared and they match apart from the SKIP name. The README's 'self-contained' is about temporary project and cache dirs, and tools/ scripts already source libs. Needs a new helper file (the keep copy cannot be sourced as it is).
- **Second judge** (remove, net 7, risk low): The probe block is identical across the nmodular scripts apart from the script name. A small sourced helper keeps the SKIP semantics. Do not use tools/native-probe.sh, which is stricter. The helper's name must stay outside the CORE_CACHE_FIXTURES wildcard prefixes.

## `examples/cache/nmodular_readonly_cache.sh`

### 14-25  net 7, risk low, duplicate-logic
- **Claim** (P280-30, X1-duplicate, 14-25): Another copy of the native-capability probe.
  - Evidence: Identical to nmodular_opt_level_key.sh:17-27 apart from the script name in the SKIP message.
  - Copy that stays: examples/cache/nmodular_opt_level_key.sh:17
  - Defence: Same probe; behaves identically. Net of the source and call lines and a share of a new helper.
- **Second judge** (remove, net 7, risk low): Identical probe block, served by the same sourced helper as K2187; net of the helper's share.

## `examples/cache/nmodular_runtime_cc_identity.sh`

### 15-26  net 7, risk low, duplicate-logic
- **Claim** (P280-31, X1-duplicate, 15-26): Another copy of the native-capability probe.
  - Evidence: Identical to nmodular_opt_level_key.sh:17-27 apart from the script name.
  - Copy that stays: examples/cache/nmodular_opt_level_key.sh:17
  - Defence: Same probe apart from the script name; replaceable by a sourced helper.
- **Second judge** (remove, net 7, risk low): Identical probe block, served by the same sourced helper as K2187; net of the helper's share.

## `examples/cache/nmodular_shared_test_roots.sh`

### 21-31  net 7, risk low, duplicate-logic
- **Claim** (P280-32, X1-duplicate, 21-31): Another copy of the native-capability probe.
  - Evidence: Identical to nmodular_opt_level_key.sh:17-27 apart from the script name.
  - Copy that stays: examples/cache/nmodular_opt_level_key.sh:17
  - Defence: Same probe apart from the script name; replaceable by a sourced helper.
- **Second judge** (remove, net 7, risk low): Identical probe block, served by the same sourced helper as K2187; net of the helper's share.

## `examples/cache/nmodular_subdir_import_routing.sh`

### 28-38  net 7, risk low, duplicate-logic
- **Claim** (P280-33, X1-duplicate, 28-38): Another copy of the native-capability probe.
  - Evidence: Identical to nmodular_opt_level_key.sh:17-27 apart from the script name.
  - Copy that stays: examples/cache/nmodular_opt_level_key.sh:17
  - Defence: Same probe apart from the script name; replaceable by a sourced helper.
- **Second judge** (remove, net 7, risk low): Identical probe block, served by the same sourced helper as K2187; net of the helper's share.

## `examples/cache/nmodular_toolchain_bump.sh`

### 25-35  net 7, risk low, duplicate-logic
- **Claim** (P280-34, X1-duplicate, 25-35): Another copy of the native-capability probe.
  - Evidence: Identical to nmodular_opt_level_key.sh:17-27 apart from the script name.
  - Copy that stays: examples/cache/nmodular_opt_level_key.sh:17
  - Defence: Same probe; it runs against the repo's KAIC2 before the private tree is built, so a helper works there too.
- **Second judge** (remove, net 7, risk low): Identical probe block, served by the same sourced helper as K2187; net of the helper's share.

## `examples/cache/stress_nmodular_cold_pool.sh`

### 26-36  net 7, risk low, duplicate-logic
- **Claim** (P280-35, X1-duplicate, 26-36): Another copy of the native-capability probe.
  - Evidence: Same as nmodular_opt_level_key.sh:17-27, with the edition flag inlined.
  - Copy that stays: examples/cache/nmodular_opt_level_key.sh:17
  - Defence: Same probe with the edition flag inlined, so it behaves identically. The Makefile runs it by path, and a $ROOT-relative source works from there.
- **Second judge** (remove, net 7, risk low): Same probe, with the edition flag written inline, which is equivalent. It can use the same sourced helper.

## `examples/lsp/completion.lsp.py`

### 5-26  net 14, risk low, duplicate-logic
- **Claim** (P304-25, X1-duplicate, 5-26): Duplicated LSP client preamble.
  - Evidence: Same setup and framing as hover_basic.lsp.py.
  - Copy that stays: examples/lsp/hover_basic.lsp.py:27
  - Defence: Same setup and framing as the survivor.
- **Second judge** (remove, net 14, risk low): The send/recv, Popen and binary check are equivalent across the drivers. The cited hover_basic.lsp.py cannot be imported, so a new helper module such as lsp_client.py is needed; the *.lsp.py glob skips it. The figure is net of the helper's share.

## `examples/lsp/diagnostics_push.lsp.py`

### 11-38  net 18, risk low, duplicate-logic
- **Claim** (P304-26, X1-duplicate, 11-38): Duplicated LSP client preamble.
  - Evidence: Same setup and framing as hover_basic.lsp.py.
  - Copy that stays: examples/lsp/hover_basic.lsp.py:27
  - Defence: Same setup and framing as the survivor.
- **Second judge** (remove, net 18, risk low): Same LSP preamble as K2240, using the same new helper module; net of the helper's share.

## `examples/lsp/document_symbols.lsp.py`

### 5-32  net 20, risk low, duplicate-logic
- **Claim** (P304-27, X1-duplicate, 5-32): Duplicated LSP client preamble.
  - Evidence: Same setup and framing as hover_basic.lsp.py.
  - Copy that stays: examples/lsp/hover_basic.lsp.py:27
  - Defence: Same setup and framing as the survivor.
- **Second judge** (remove, net 20, risk low): send/recv, launch and binary check are the same across drivers. The named survivor runs a session at import, so a new examples/lsp/lsp_client.py is needed (about 33 lines, drafted; cost spread over the cluster, with hover_basic converted too). The Makefile glob *.lsp.py will not run it. Keep proc for the final close/wait.

## `examples/lsp/goto_def.lsp.py`

### 9-40  net 19, risk low, duplicate-logic
- **Claim** (P304-28, X1-duplicate, 9-40): Duplicated LSP client preamble.
  - Evidence: Same setup and framing as hover_basic.lsp.py.
  - Copy that stays: examples/lsp/hover_basic.lsp.py:27
  - Defence: Same framing. SRC_FILE reading in the range must stay local, which the net figure roughly allows for.
- **Second judge** (remove, net 19, risk low): Same preamble as the other drivers; move it to the shared lsp_client.py. The SRC_FILE read of hover_basic.kai stays in this driver. Net is after the helper share.

## `examples/lsp/hole_diagnostics.lsp.py`

### 11-32  net 16, risk low, duplicate-logic
- **Claim** (P304-29, X1-duplicate, 11-32): Duplicated LSP client preamble.
  - Evidence: Same setup and framing as hover_basic.lsp.py.
  - Copy that stays: examples/lsp/hover_basic.lsp.py:27
  - Defence: Same setup and framing as the survivor.
- **Second judge** (remove, net 16, risk low): Same client, only written compactly. Same behaviour through the shared helper; proc stays for close/wait. The binary-missing message gains the 'build with make' hint.

## `examples/lsp/kai_env_compiler.lsp.py`

### 26-39  net 11, risk low, duplicate-logic
- **Claim** (P304-30, X1-duplicate, 26-39): Duplicated send/recv framing. Only the Popen command and env differ.
  - Evidence: Bodies match hover_basic.lsp.py lines 30-43.
  - Copy that stays: examples/lsp/hover_basic.lsp.py:30
  - Defence: Same framing. It keeps its own Popen (bin/kai lsp, stripped env), so the helper must accept the process or the command and env.
- **Second judge** (remove, net 13, risk low): send/recv are identical; only cmd and env differ, so the helper takes (cmd, env). This driver must keep passing its own scrubbed env and 'bin/kai lsp', with no default KAILSP_KAIC2, since that is what it tests.

## `examples/lsp/signature_help.lsp.py`

### 5-27  net 16, risk low, duplicate-logic
- **Claim** (P304-31, X1-duplicate, 5-27): Duplicated LSP client preamble.
  - Evidence: Same setup and framing as hover_basic.lsp.py.
  - Copy that stays: examples/lsp/hover_basic.lsp.py:27
  - Defence: Same setup and framing as the survivor.
- **Second judge** (remove, net 16, risk low): Same preamble as the other drivers; replaced by the shared helper. Net is after the helper share.

## `examples/stdlib/http_redirect_follow_basic.kai`

### 35-38  net 4, risk low, duplicate-logic
- **Claim** (P421-5, X1-duplicate, 35-38): count_3xx re-implements list_length.
  - Evidence: The body is the recursive length of [Int]; list_length is used in other fixtures of this directory (fs_dir_list_nonexistent.kai:11).
  - Copy that stays: stdlib list_length
  - Defence: count_3xx is a plain list length; list_length is already used by sibling fixtures with no import. One caller (line 44), same result.
- **Second judge** (remove, net 4, risk low): count_3xx is list_length. Rewritten with list_length, the fixture matched its golden on native and C with kai 0.210.2 (same as repo VERSION). The fixture tests redirect policy, not the counting.

## `examples/stdlib/lambda_param_from_earlier_arg.kai`

### 19-21  net 3, risk low, duplicate-logic
- **Claim** (P421-36, T4-redundant-test, 19-21): total_piped has the same body as total.
  - Evidence: Line 15 and lines 20-21 are both `xs |> reduce(Some(0), (acc, x) => (acc || (n => Some(n + x))))`; only the argument in main differs (empty list).
  - Copy that stays: examples/stdlib/lambda_param_from_earlier_arg.kai:15
  - Defence: git log shows total was xs.reduce and total_piped was already piped; the pipe sweep 432c4f0d5 made them identical. The empty-list argument only changes the run-time value. Also edit main and the golden.
- **Second judge** (remove, net 3, risk low): total_piped is textually the same body as total. Call total([]) in its place; the golden stays unchanged.

## `examples/stdlib/list_pipeline.kai`

### 13-24  net 12, risk low, duplicate-logic
- **Claim** (P421-33, X1-duplicate, 13-24): Hand-written range_loop/range_to with a comment saying the stdlib has no range yet; range literals exist.
  - Evidence: list_windows_uniq_scale.kai:39 uses `[1..5000]`; stdlib/seq.kai:64 also exports range.
  - Copy that stays: range literal [1..n]
  - Defence: Range literals work in sibling fixtures. The lane-1130 trap this file caught came from the placeholder '_' pipe stages, which stay with [1..5]; range_loop plays no part in it.
- **Second judge** (remove, net 12, risk low): [1..5] replaces range_loop/range_to; output matched the golden on native and C. The comment 'stdlib has no range yet' is outdated, and the fixture's subject is the list.map/filter/foldl pipeline.

## `examples/stdlib/random_secure_basic.kai`

### 20-31  net 12, risk low, duplicate-logic
- **Claim** (P424-22, X1-duplicate, 20-31): Hand-written `ints_eq` duplicates list equality, justified by a prelude chain that no longer exists.
  - Evidence: poly_eq_containers uses `eq` on [Int] under the same runner; line 68 can be `bs1 != bs2`.
  - Copy that stays: examples/stdlib/poly_eq_containers.kai:13
  - Defence: Built a scratch copy without ints_eq using `bs1 != bs2` with installed kai: output matches the golden. It is only a local helper. The file is also in the securerandom ASan gate and wasm baselines; no change in what they test.
- **Second judge** (remove, net 12, risk low): eq(bs1, bs2) replaces ints_eq; output matched the golden on native and C, and poly_eq_containers.kai already uses eq on [Int]. The SecureRandom coverage, including the asan variant, is unchanged.
