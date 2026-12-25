# dead: stdlib

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `stdlib/crypto/hash.kai`

### 159-159  net 1, risk low, dead-code
- **Claim** (P466-19, G1-dead, 159-159): sha_add64_3 is never called.
  - Evidence: `git grep -nw sha_add64_3` returns only its definition. It is private; SHA-512 uses add64, add64_4 and add64_5.
  - Defence: Whole-tree `git grep -nw sha_add64_3` returns only the definition. It is private, and nothing builds the name from strings.
- **Claim** (X-named-once-65, G1-dead, 159-159): The private sha_add64_3 wrapper is never called. The comment above should stop mentioning a three-operand wrapper.
  - Evidence: A private fn whose name occurs once in the tree.
  - Defence: Private stdlib fn with a single occurrence, so not public API. The comment above needs 'Three-' dropped.
- **Second judge** (remove, net 2, risk low): sha_add64_3 is private and has no caller. Removing it and its blank line saves 2; the 'Three-' wording in the comment above needs an edit.

## `stdlib/string_builder.kai`

### 30-30  net 1, risk low, dead-code
- **Claim** (P478-22, G1-dead, 30-30): `import core.list` appears unused.
  - Evidence: No `list.` call in the module; it uses only array builtins, string_concat_all and list literals. Not compile-checked, so confirm the core import is not needed implicitly.
  - Defence: No list. use in the module, and core.list is auto-loaded. A copy of the module with the import removed compiled and ran new, append and build.
- **Second judge** (remove, net 1, risk low): No core.list symbol is used (length is defined locally, the rest are builtins). A copy without the import compiled and ran with the installed kai, as a user module rather than as stdlib.
