# sml: examples

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `examples/imports/double_import_prelude_toml.kai`

### 1-24  net 24, risk low, legacy
- **Claim** (P301-8, T4-redundant-test, 1-24): The scenario named here (toml preloaded by --prelude, then imported again) can no longer happen. What is left is a plain `import encoding.toml`, already covered by the stdlib toml fixtures. Remove it with its golden and its entry in test-import-prelude-dedup.
  - Evidence: The header says bin/kai loads encoding/toml.kai with --prelude. stage2/Makefile:3270-3276 says the flag was retired and only core modules auto-load. core_module_files() (modules_paths.kai:78) has no encoding/toml. examples/stdlib/toml_float_values.kai imports the module too.
  - Defence: core_module_files() has no encoding/toml, --prelude is retired (stage2/Makefile comment), and no prelude or toml preload was found in tools/kai or the core modules. What remains is a single import. encoding.toml is already imported by examples/stdlib/toml_float_values.kai, tests/stdlib/toml_test.kai and tools/kai-pkg. Also drop the golden, the root Makefile loop entry and comment mention, and the reference to this file in the json header.
- **Second judge** (remove, net 25, risk low): encoding.toml is not in core_module_files(), so nothing preloads it and the dedup scenario cannot occur. Importing and decoding toml is covered by stdlib/toml_float_values (test-stdlib), and the `kai run` path by test-import-stdlib. Delete the golden and the name in the test-import-prelude-dedup loop.

## `examples/stdlib/http_body_roundtrip.kai`

### 5-44  net 5, risk low, unused-option
- **Claim** (P421-10, A1-speculative, 5-44): ROUNDS is a constant 1 driving a recursive rounds() loop; one call to round() does the same.
  - Evidence: ROUNDS is declared at line 5 and used only at line 44; rounds() has one caller (line 54).
  - Defence: git log -S shows ROUNDS was 1 from the creating commit ef0908c00. No script or Makefile overrides it (grepped ROUNDS and the file name); the only other reference to the file is the wasm parity baseline.
- **Second judge** (remove, net 5, risk low): ROUNDS has been 1 since the file was added and nothing overrides it. rounds() can be replaced by one `if round(l, body) { 0 } else { 1 }`, which keeps the same exit status and output.
