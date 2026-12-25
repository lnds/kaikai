# dup: tools

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `tools/audit-prelude-private-records.sh`

### 1-119  net 80, risk medium, duplicate-logic
- **Claim** (X-dups-tools-28, X1-duplicate, 1-119): The record audit is a near-copy of the sum-type audit. One script with a shape argument (heredoc, grep pattern, label) covers both Make targets.
  - Evidence: Probe wrapper, worker mode, orchestrator, discovery loop, xargs fan-out and tally are the same. Only the generated program, the grep at records:98 versus types:103 and the messages differ. Both are invoked from Makefile:919 and 928. The types header also wrongly says record names are skipped and that it is wired in stage2/Makefile.
  - Copy that stays: tools/audit-prelude-private-types.sh:1
  - Defence: The records header argues for siblings so diagnostics stay discoverable per shape; a shape argument with its own label keeps that, and both Make targets survive. Only the Makefile calls the scripts. The xargs worker call must pass the shape, and the records grep pattern must be kept.
- **Claim** (P493-5, C2-history, 1-22): Header carries issue numbers (#648, #643), the lane name tier1-perf and repeated cross-script narration.
  - Evidence: Lines 2, 10, 12-13 and 21 hold tracker ids and lane names. The durable fact (redeclaring a private record name must compile) fits in a few lines.
  - Defence: Issue numbers and the lane name are banned. Keep the shebang, what is checked, the failure it catches (record-table lookup leaking prelude fields), the pointer to the sum-type sibling and the KAI_TEST_JOBS note.
- **Claim** (P493-6, X1-duplicate, 74-119): Worker mode, orchestrator, xargs fan-out and pass/skip/fail summary are a copy of audit-prelude-private-types.sh; only the candidate grep, the probe body and the script name differ.
  - Evidence: records.sh:74-119 matches types.sh:78-126 line for line apart from comments, the grep regex and the message prefix. A shared sourced helper taking the regex and probe function would keep one copy.
  - Copy that stays: tools/audit-prelude-private-types.sh:78
  - Defence: The orchestrator matches types.sh apart from the grep regex, script name and message prefix. I found no reason for duplicated plumbing; the header only argues for separate diagnostics. types.sh is an executable and cannot be sourced, so this needs a new shared helper that keeps the `$self __probe` re-entry, which lowers the net saving.
- **Second judge** (remove, net 75, risk medium): The two scripts differ only in the probe heredoc, candidate grep, FAIL wording and name. One shape argument, passed through to the __probe worker, covers that, and both Make targets and their labels can stay. Keep the Cont skip and the per-shape output.
- **Second judge** (remove, net 95, risk low): Worker mode, xargs fan-out and summary are identical. Only the probe heredoc, candidate grep, label and script path differ, so one shape argument covers it. The merged script must pass the shape to its __probe workers, keep both candidate sets and the Cont skip, and keep both Make target names. The gate should not be able to pass on an unknown shape.
- **Second judge** (remove, net 85, risk low): Setup, worker mode, xargs fan-out and summary are identical. Only the grep pattern, probe heredoc, fail message and label differ. One script taking `types|records` needs about 30 extra lines (the record heredoc and a case) against 119 removed, and passes the shape through to the __probe worker. Both Makefile targets stay and pass the argument. The issue-number headers shrink in the merge.

## `tools/core-homonym-gate.sh`

### 209-215  net 4, risk low, duplicate-logic
- **Claim** (P496-7, X1-duplicate, 209-215): The mode-to-environment case block is written twice. A helper or a single loop over modes would serve both.
  - Evidence: Lines 210-215 repeat the arms of lines 180-184 exactly; only the unknown-mode arm differs.
  - Defence: The two case blocks have identical arms. A helper costs its own lines plus two call sites, so the net is about 4. It must keep the unknown-mode exit 2 in the first loop.
- **Second judge** (remove, net 4, risk low): The same four-row mode-to-env table appears in both loops. A small mode_env function serves both. The unknown-mode exit is already reached in the first loop, so behaviour is unchanged.

## `tools/core-typed-cut-gate.sh`

### 21-26  net 1, risk low, duplicate-logic
- **Claim** (P496-11, X1-duplicate, 21-26): The Eq_Int check after the loop repeats the loop body. Add Eq_Int to the loop list.
  - Evidence: Line 26 runs the same grep, message and fail=1 as lines 22-24.
  - Defence: Line 26 is the loop body applied to Eq_Int: same grep, message and fail=1. Adding Eq_Int to the list behaves the same.
- **Second judge** (remove, net 1, risk low): The Eq_Int line has the same grep pattern, message and fail=1 as the loop body. Adding Eq_Int to the list is equivalent.

## `tools/gen-runtime-bc.sh`

### 287-293  net 4, risk low, duplicate-logic
- **Claim** (P498-1, X1-duplicate, 287-293): The second bitcode is produced by a byte-identical clang invocation; a cp of the first output suffices. The comment's claim that the two keep separate staleness keys is also false, since there is a single STAMP.
  - Evidence: Lines 282-286 and 291-293 differ only in -o. Line 288 says 'Identical flags today'. Lines 60 and 322 define and write one STAMP for both.
  - Defence: The two clang calls differ only in -o and there is a single STAMP, so the 'separate staleness keys' text is false. cp works with the stub clang in test-p2-status.sh. The only remaining reason is possible future flag divergence, which the comment itself calls hypothetical.
- **Second judge** (remove, net 4, risk low): Both clang commands have identical flags and input, and there is a single STAMP, so the 'separate staleness keys' comment is false. cp keeps BC_INLINE as a separate file for its consumers, and the later nm gate still checks both.

## `tools/kai-lsp/main.kai`

### 40-213  net 65, risk medium, duplicate-logic
- **Claim** (P499-2, X1-duplicate, 40-213): A hand-written JSON encoder (json_str, json_escape, hex_byte, json_obj) and substring-based field extractor duplicate stdlib encoding/json.
  - Evidence: stdlib/encoding/json.kai exports json_encode, json_decode, get, as_string and as_int. No import in this file uses it. hex_byte/hex_nibble (93-115) also repeats encoding.hex. The hand decoder is the source of the \u escape bug.
  - Copy that stays: stdlib/encoding/json.kai:90
  - Defence: No reason found to keep a private copy: stdlib/encoding/json.kai predates the LSP (git log) and core tools already import stdlib encodings (kai-pkg uses encoding.toml). This is a rewrite, not a deletion: every decoder uses extract_first_string_field / extract_int_field and every reply uses json_obj, so net savings are below the claimed 120. Not built or tested with encoding.json.
- **Second judge** (remove, net 63, risk medium): Partial removal: only the encoder. json_str can be json.json_encode(JStr(s)), since the stdlib escapes the same bytes and control characters with lowercase \u00XX. This drops json_escape, hex_byte and hex_nibble. Keep the substring extractor and json_obj over pre-encoded fragments: replacing them with a real parser changes behaviour (\u handling, field matching).
- **Second judge** (remove, net 65, risk low): Encoder half only. json_str, json_escape and the hex helpers produce the same bytes as json_encode(JStr(s)), so they can become a one-line wrapper. json_obj takes pre-encoded fragments and stays. The substring extractor is not an equivalent duplicate: stdlib json_decode is strict and decodes \u escapes, and replacing it means rewriting the diagnostics, symbols and dispatch parsing. Leave the extractor out of this change. test-lsp covers the encoder.
- **Second judge** (remove, net 67, risk low): Only the escaping half. json_str can become `json_encode(JStr(s))` with `import encoding.json`, deleting json_escape, its loop and byte table, hex_byte and hex_nibble (lines 46-114). The stdlib escapes the same bytes the same way, lowercase \u00XX and raw UTF-8 included, and no names collide. Keep json_obj and the substring extractors: replacing them with json_decode changes behaviour and means rewriting about 70 call sites, so the claimed 100 lines is not a pure dedup. The test-lsp gate covers it. Not compiled here.

### 214-226  net 12, risk low, duplicate-logic
- **Claim** (P499-4, X1-duplicate, 214-226): string_index_of re-implements stdlib string.index_of.
  - Evidence: string.index_of(s, needle): Option[Int] does the same search. The helpers string_index_of_loop and string_match_at are still used by string_index_of_from.
  - Copy that stays: stdlib/core/string.kai:546
  - Defence: string.string_find (pub, returns Int/-1, resolves with no import, tested) is the same search, closer than index_of. string_index_of_loop and string_match_at must stay for string_index_of_from.
- **Claim** (X-dups-tools-20, X1-duplicate, 214-226): Private string_index_of re-implements stdlib string.index_of (byte offset).
  - Evidence: Callers become `string.index_of(..) ?? (0 - 1)`; the file already uses string.to_lower. string_index_of_loop and string_match_at stay because string_index_of_from uses them.
  - Copy that stays: stdlib/core/string.kai:546
  - Defence: stdlib index_of (byte offset, empty needle gives 0) matches. Scratch build with string.index_of passed all LSP drivers. The public string_find, which returns -1, would avoid the ?? at call sites. The loop and match helpers stay.
- **Second judge** (remove, net 12, risk low): string_find has the same contract (byte offset, -1 on a miss, 0 for an empty needle). Keep string_index_of_loop and string_match_at, which string_index_of_from still uses.

### 312-321  net 10, risk low, duplicate-logic
- **Claim** (X-dups-tools-21, X1-duplicate, 312-321): Private string_ends_with re-implements string.ends_with.
  - Evidence: Single caller at line 300; same byte-suffix semantics.
  - Copy that stays: stdlib/core/string.kai:61
  - Defence: string.ends_with has the same byte-suffix semantics; a longer suffix returned false in a scratch run. LSP drivers passed with it.
- **Claim** (P499-5, X1-duplicate, 312-320): Local string_ends_with re-implements string.ends_with.
  - Evidence: Same signature and behaviour. The only caller is read_headers.
  - Copy that stays: stdlib/core/string.kai:61
  - Defence: string.ends_with resolves unimported and returns the same results, including suffix longer than s (tested). Only caller is read_headers.
- **Second judge** (remove, net 10, risk low): string.ends_with is equivalent. The runtime has_at returns false for a negative offset, which covers a suffix longer than the string.

### 835-868  net 20, risk low, duplicate-logic
- **Claim** (P499-13, X1-duplicate, 835-868): run_holes_json repeats the write-tempfile, sh -c redirect, wait and read sequence of probe_run.
  - Evidence: Lines 836-867 match 481-525 except for the flag, the tags and the fallback value.
  - Copy that stays: tools/kai-lsp/main.kai:496
  - Defence: Same write, sh -c redirect, wait and read sequence as probe_run; only flag, tags, appended probe line and fallback differ, all expressible as parameters.
- **Claim** (X-dups-tools-7, X1-duplicate, 836-867): run_holes_json repeats probe_run's write-temp, spawn kaic2 with stdout redirect, read-output sequence. Extract one runner that takes the flag and temp names and returns Option[String].
  - Evidence: Lines 836-867 differ from 487-524 only in the flag, temp tags and the "[]" fallback. The count is net of the shared runner, charged here. `make test-lsp` covers the server.
  - Copy that stays: tools/kai-lsp/main.kai:487
  - Defence: Same write, spawn, redirect and read sequence as probe_run; only the flag, temp tags and fallback differ. A shared runner returning Option[String] preserves them. Checked by reading; examples/lsp drivers cover holes.
- **Second judge** (remove, net 20, risk low): Same write, sh -c redirect, wait and read sequence as probe_run. A runner taking the flag, content and temp paths and returning Option[String] needs no mode flags; this caller applies `?? "[]"`. The figure includes part of the helper's cost.

### 900-909  net 8, risk low, duplicate-logic
- **Claim** (P499-15, X1-duplicate, 900-909): find_hole_entry is one of four identical earliest-of-two-markers functions.
  - Evidence: find_hole_entry, find_symbol_entry, find_diag_entry (1316-1325) and find_completion_entry (1514-1523) differ only in the marker string. The compact-marker branch is also dead for compiler output, which always emits '": ' with a space.
  - Copy that stays: tools/kai-lsp/main.kai:1305
  - Defence: The four finders differ only in marker. The stage2 emitters (verdicts.kai, driver_lib_query.kai, doc_attr.kai) write '": ' with a space. A marker parameter works even if the compact branch is kept for an older KAILSP_KAIC2.
- **Second judge** (remove, net 9, risk low): The four find_*_entry functions differ only in the JSON key. Give this one a key or marker parameter and delete find_completion_entry, which no other claim counts.

### 996-1030  net 24, risk low, duplicate-logic
- **Claim** (P499-14, X1-duplicate, 996-1030): run_diags_json is a third copy of the same subprocess sequence.
  - Evidence: It differs from run_holes_json only in '--diags-json', the tags and '{}' instead of '[]'.
  - Copy that stays: tools/kai-lsp/main.kai:496
  - Defence: Identical to run_holes_json apart from flag, tags and '{}' versus '[]'. One shared helper covers it.
- **Claim** (X-dups-tools-8, X1-duplicate, 997-1028): run_diags_json is the third copy of the same subprocess runner.
  - Evidence: Identical to run_holes_json except `--diags-json`, the temp tags and the "{}" fallback.
  - Copy that stays: tools/kai-lsp/main.kai:487
  - Defence: Identical to run_holes_json except the --diags-json flag, temp tags and the {} fallback. Checked by reading; diagnostics_push.lsp.py covers it.
- **Second judge** (remove, net 24, risk low): Third copy of the subprocess sequence. It uses the same runner as K3427, with `?? "{}"` as the fallback.

### 1041-1060  net 17, risk low, duplicate-logic
- **Claim** (P499-16, X1-duplicate, 1041-1060): decode_diagnostics_loop repeats decode_holes_loop (and the shape of the symbols and completions loops).
  - Evidence: The bodies differ only in the finder and the per-entry decoder (879-898 vs 1042-1059), which could be passed as function values.
  - Copy that stays: tools/kai-lsp/main.kai:879
  - Defence: Same loop as decode_holes_loop with a different finder and decoder; both can be passed as function values. No test or registry reference to the private function.
- **Claim** (X-dups-tools-12, X1-duplicate, 1041-1060): decode_diagnostics_loop repeats decode_holes_loop. One loop taking the finder key and entry decoder serves both.
  - Evidence: Lines 1042-1058 equal 880-896 except the finder and decoder names.
  - Copy that stays: tools/kai-lsp/main.kai:879
  - Defence: A single loop taking the key and a (String) -> String decoder compiled and passed the diagnostics and hole drivers.
- **Second judge** (remove, net 17, risk low): Identical to decode_holes_loop except for the finder and entry decoder. One loop taking the key and decoder function covers both without flags. The completions loop filters and can stay separate.

### 1065-1089  net 12, risk low, duplicate-logic
- **Claim** (P499-17, X1-duplicate, 1065-1089): Each string field is looked up twice, with and without a space after the colon, in a nested match copied about a dozen times.
  - Evidence: The same pattern is at 547-551, 959-965, 1328-1343, 1525-1548, 1743-1750 and 1765-1769. One lookup helper replaces them.
  - Defence: Repeated two-spacing lookup; one helper replaces it. Both spacings are live for incoming client messages (method, uri, text), so the helper must keep the fallback there.
- **Claim** (X-dups-tools-17, X1-duplicate, 1065-1088): decode_one_diagnostic spells out the compact/pretty two-key string lookup and the default-1 int lookup by hand. Use one `json_field` helper and `?? 1`.
  - Evidence: The severity, message, line and col matches repeat the shape of completion_name (1525-1529). The file already uses `??` at 1528. The count is net of the helper.
  - Copy that stays: tools/kai-lsp/main.kai:1525
  - Defence: Hand-written two-spelling and default lookups; a json_field helper with ?? keeps the same order and defaults. Checked by reading, not compiled.
- **Second judge** (remove, net 12, risk low): The compact/pretty two-key lookup is repeated throughout. A string_field(entry, key) helper that tries the second spelling only on None, plus `?? 1` for the ints, gives the same results. The helper's cost is counted here.

### 1162-1191  net 16, risk low, duplicate-logic
- **Claim** (X-dups-tools-14, X1-duplicate, 1162-1191): handle_definition repeats handle_hover's uri, document, line and character extraction. A `with_position` helper taking a continuation removes it.
  - Evidence: Lines 1168-1189 match 1140-1158 except the probe call and reply. The helper cost is absorbed by rewriting handle_hover.
  - Copy that stays: tools/kai-lsp/main.kai:1134
  - Defence: with_position with an effectful continuation compiled; hover and goto_def drivers passed. Measured before fmt: hover and definition shrink by 39 lines, the helper costs 24.
- **Claim** (P499-18, X1-duplicate, 1162-1188): handle_definition copies handle_hover's uri, document and line/character preamble; handle_completion and handle_signature_help repeat it again.
  - Evidence: 1141-1149, 1169-1177, 1423-1431 and 1597-1605 are the same nested matches ending in reply_null(id).
  - Copy that stays: tools/kai-lsp/main.kai:1134
  - Defence: The uri, document and position preamble is identical in hover, definition, completion and signatureHelp; all fail with reply_null(id). A helper taking a continuation covers it.
- **Second judge** (remove, net 16, risk low): The uri, document, line and character preamble is identical in hover, definition, completion and signature help. One function returning Option[(uri, text, line, char)] replaces it; all failure paths already reply_null. Helper cost is counted here.

### 1231-1240  net 10, risk low, duplicate-logic
- **Claim** (P499-19, X1-duplicate, 1231-1240): Local string_starts_with re-implements string.starts_with.
  - Evidence: Same signature and behaviour. Callers are at 1210 and 1498.
  - Copy that stays: stdlib/core/string.kai:58
  - Defence: string.starts_with resolves unimported and behaves the same (tested). Callers at 1209 and 1498.
- **Claim** (X-dups-tools-22, X1-duplicate, 1231-1240): Private string_starts_with re-implements string.starts_with.
  - Evidence: Callers at 1209 and 1498; same semantics.
  - Copy that stays: stdlib/core/string.kai:58
  - Defence: string.starts_with is equivalent; scratch build passed the goto_def and completion drivers.
- **Second judge** (remove, net 10, risk low): string.starts_with is equivalent, including for a prefix longer than the string. Update the call sites in definition_reply and decode_completions_loop.

### 1283-1303  net 17, risk low, duplicate-logic
- **Claim** (X-dups-tools-13, X1-duplicate, 1283-1303): decode_symbols_loop is the third copy of the entry-decoding loop.
  - Evidence: Lines 1285-1301 equal 880-896 apart from the finder and decoder; the recursive call from decode_one_symbol can use the shared loop.
  - Copy that stays: tools/kai-lsp/main.kai:879
  - Defence: The same shared loop serves symbols, including the recursion through decode_one_symbol. document_symbols driver passed in scratch.
- **Second judge** (remove, net 17, risk low): Same loop as the holes and diagnostics ones, and it takes the same generic loop. The recursion through decode_one_symbol for children still works, because the decoder is passed as a function.

### 1304-1314  net 10, risk low, duplicate-logic
- **Claim** (X-dups-tools-9, X1-duplicate, 1304-1314): find_symbol_entry repeats the earliest-of-two-spellings search. Give find_hole_entry a key parameter and delete this.
  - Evidence: Same body as find_hole_entry; only the key "kind" versus "file" differs. Both are private.
  - Copy that stays: tools/kai-lsp/main.kai:900
  - Defence: A keyed find_entry replaced it in a scratch build of kai-lsp; all 8 examples/lsp drivers passed, as they did for the original.
- **Second judge** (remove, net 10, risk low): Same body as find_hole_entry with the key "kind". It is covered by the parameterised finder from K3428.

### 1315-1325  net 10, risk low, duplicate-logic
- **Claim** (X-dups-tools-10, X1-duplicate, 1315-1325): find_diag_entry is another copy of the same search, keyed on "severity".
  - Evidence: Body matches find_hole_entry apart from the two needle strings.
  - Copy that stays: tools/kai-lsp/main.kai:900
  - Defence: Same search keyed on severity. Keyed finder built and passed the LSP drivers.
- **Second judge** (remove, net 10, risk low): Same body with the key "severity", covered by the parameterised finder.

### 1327-1350  net 17, risk low, duplicate-logic
- **Claim** (X-dups-tools-18, X1-duplicate, 1327-1350): decode_one_symbol repeats the same kind/name/line/col lookups.
  - Evidence: Lines 1327-1350 are four fallback matches that the helper and `??` reduce to four lines.
  - Copy that stays: tools/kai-lsp/main.kai:1525
  - Defence: Four fallback matches with the same shape as completion_name; defaults are preserved by ??. Checked by reading.
- **Second judge** (remove, net 17, risk low): The kind, name, line and col lookups are the same pattern that the string_field helper and `?? 1` replace. The helper is already counted under K3431.

### 1416-1446  net 16, risk low, duplicate-logic
- **Claim** (X-dups-tools-15, X1-duplicate, 1416-1446): handle_completion carries the same position-extraction boilerplate.
  - Evidence: Same nesting of extract_uri, store_get and line/character match as handle_hover; only the innermost call differs.
  - Copy that stays: tools/kai-lsp/main.kai:1134
  - Defence: Same extraction boilerplate. Measured 32 to 11 lines with with_position in scratch (before fmt); completion driver passed.
- **Second judge** (remove, net 16, risk low): Same position preamble as K3432, using the same helper. signature help benefits too.

### 1514-1524  net 11, risk low, duplicate-logic
- **Claim** (X-dups-tools-11, X1-duplicate, 1514-1524): find_completion_entry is identical to find_symbol_entry.
  - Evidence: Lines 1515-1522 and 1305-1312 are the same code, including the needles.
  - Copy that stays: tools/kai-lsp/main.kai:900
  - Defence: Identical to find_symbol_entry including needles. Replaced in the scratch build; completion driver passed.
- **Claim** (X-identical-kai-28, X1-duplicate, 1514-1523): find_completion_entry is find_symbol_entry
  - Evidence: Same file, identical scan for the next kind object.
  - Copy that stays: tools/kai-lsp/main.kai:1304
  - Defence: Same file, identical body.
- **Second judge** (remove, net 11, risk low): find_completion_entry (kai-lsp/main.kai:1514) has the same body as find_symbol_entry (1304): same two markers, same min selection. It has one call site, at 1486, and the file is one module, so no import issue.

### 1532-1548  net 10, risk low, duplicate-logic
- **Claim** (X-dups-tools-19, X1-duplicate, 1532-1548): decode_one_completion repeats the two-key lookup for kind and detail.
  - Evidence: Same nested match as decode_one_symbol's kind lookup.
  - Copy that stays: tools/kai-lsp/main.kai:1525
  - Defence: Same nested two-key lookup for kind and detail. Checked by reading.
- **Second judge** (remove, net 10, risk low): kind, detail and completion_name are the same spaced-then-unspaced key lookup with a different key and default. One field(entry, name) : Option[String] helper with `??` behaves the same, since the lookup is pure. The net counts the helper.

### 1591-1621  net 12, risk low, duplicate-logic
- **Claim** (X-dups-tools-16, X1-duplicate, 1591-1621): handle_signature_help carries the same position-extraction boilerplate.
  - Evidence: km group of 15 identical lines across hover, definition, completion and signature help.
  - Copy that stays: tools/kai-lsp/main.kai:1134
  - Defence: Same boilerplate. Measured 32 to 11 lines with with_position (before fmt); signature_help driver passed.
- **Second judge** (remove, net 12, risk low): hover, definition, signatureHelp and completion have identical uri, store, line and character extraction with the same reply_null fallbacks. A continuation helper passing (uri, text, l, c) covers them without flags. It only pays off if applied to the sibling handlers too; signatureHelp alone would not. The net is this handler's share after the helper.

## `tools/kai-pkg/main.kai`

### 174-204  net 20, risk low, duplicate-logic
- **Claim** (P499-21, X1-duplicate, 174-204): show_array_items, show_inline_pairs and join_keys (365-372) hand-roll join over a mapped list.
  - Evidence: Each is a recursive separator-joining loop. string.join plus list.map gives the same output.
  - Copy that stays: stdlib/core/string.kai:176
  - Defence: Pure recursive join loops; string.join over list.map resolves unimported and gives the same output (tested). Used only by `show`.
- **Second judge** (remove, net 30, risk low): show_array_items, show_inline_pairs and join_keys produce exactly string.join over a mapped list, including the empty and one-element cases. show_value returns a plain String with no effects, so evaluation order does not matter.

### 373-397  net 22, risk low, duplicate-logic
- **Claim** (P499-22, X1-duplicate, 373-397): split_at_char re-implements string.split_once.
  - Evidence: split_once(s, "@") returns Option[(String, String)] around the first occurrence. The callers are parse_dep and cmd_add.
  - Copy that stays: stdlib/core/string.kai:605
  - Defence: string.split_once finds the same first occurrence and its tuple supports .fst/.snd (tested), so callers barely change. It keeps the first-'@' bug B3.
- **Second judge** (remove, net 24, risk low): char_at is byte-indexed and the only separator is ASCII '@', so split_at_char matches string.split_once. The two callers change from Pair to tuple patterns on the same number of lines.

### 404-414  net 7, risk low, duplicate-logic
- **Claim** (P499-23, X1-duplicate, 404-414): read_deps and transitive_deps (1077-1085) extract the [dependencies] table with identical nested matches.
  - Evidence: Both do TTbl, pairs_get 'dependencies', TTbl, deps_from_pairs, with [] in every other arm.
  - Copy that stays: tools/kai-pkg/main.kai:1077
  - Defence: read_deps and transitive_deps have identical nested matches in the same file, so one helper serves both. A B6 fix would then be made once.
- **Second judge** (remove, net 7, risk low): read_deps and transitive_deps have identical nested matches from the manifest value to deps_from_pairs. A deps_of(v) helper keeps the behaviour. This entry carries the whole saving, net of the helper; K3452 is the same change.

### 837-844  net 8, risk low, duplicate-logic
- **Claim** (P499-28, X1-duplicate, 837-844): string_starts_with_str re-implements string.starts_with.
  - Evidence: Same contract. It is used by cache_dir_for, strip_url_prefix and git_url.
  - Copy that stays: stdlib/core/string.kai:58
  - Defence: string.starts_with has the same contract and resolves unimported (tested). Callers are only in this file.
- **Claim** (X-dups-tools-25, X1-duplicate, 837-844): string_starts_with_str re-implements string.starts_with.
  - Evidence: Same prefix test; all callers are private to this file.
  - Copy that stays: stdlib/core/string.kai:58
  - Defence: Same prefix test as string.starts_with. kai-pkg with the swap compiled in scratch.
- **Second judge** (remove, net 9, risk low): string.starts_with is string_has_at(s, prefix, 0), which returns the same result, including for a prefix longer than the string. All calls are in kai-pkg/main.kai.

### 845-866  net 22, risk low, duplicate-logic
- **Claim** (P499-29, X1-duplicate, 845-866): string_trim/string_trim_right re-implement stdlib string.trim_right; the local 'string_trim' only trims the right side.
  - Evidence: core string has trim_right and trim. The callers trim kai.lock content and git output.
  - Copy that stays: stdlib/core/string.kai:161
  - Defence: string.trim_right resolves unimported (tested). It strips a wider whitespace set, which does not matter for the three callers (lock emptiness check, ls-remote output, rev-parse output).
- **Claim** (X-dups-tools-26, X1-duplicate, 845-866): string_trim/string_trim_right re-implement string.trim_right.
  - Evidence: The private version strips only trailing ASCII whitespace; stdlib also strips Unicode whitespace. Callers (479 emptiness test, 710 and 758 on git output) are unaffected.
  - Copy that stays: stdlib/core/string.kai:161
  - Defence: Differs only in also stripping other whitespace, which does not affect the three callers. Scratch kai-pkg with string.trim_right compiled.
- **Second judge** (remove, net 22, risk low): string.trim_right differs only in also stripping \v, \f and Unicode whitespace. The three callers are a lockfile emptiness check and git SHA output, where that difference has no practical effect.

### 867-887  net 20, risk low, duplicate-logic
- **Claim** (X-dups-tools-27, X1-duplicate, 867-887): path_parent re-implements path.dirname.
  - Evidence: They differ only for a path with no slash. The only caller (654) passes dest from cache_dir_for, always "root/slug/sha".
  - Copy that stays: stdlib/path.kai:102
  - Defence: Only the no-slash case differs, and the sole caller passes root/slug/sha from cache_dir_for. Scratch build with import path and path.dirname compiled.
- **Second judge** (remove, net 20, risk low): The only caller passes dest from cache_dir_for (or the same value), which is always root/slug/sha and so contains a slash. On such input path_parent equals path.dirname, including the root-slash case. Needs `import path`, which creates no cycle.

### 1076-1085  net 0, risk low, duplicate-logic
- **Claim** (X-dups-tools-24, X1-duplicate, 1076-1085): transitive_deps repeats read_deps' extraction of the [dependencies] table. A `deps_of(v)` helper serves both.
  - Evidence: Lines 1076-1085 match 404-413 apart from a binding name.
  - Copy that stays: tools/kai-pkg/main.kai:404
  - Defence: Same [dependencies] extraction as read_deps; a deps_of(v) helper keeps each caller's own error handling. Checked by reading.
- **Second judge** (remove, net 0, risk low): Same duplication as K3445: transitive_deps should call the shared deps_of(v). The saving is counted once, under K3445.

## `tools/kai/cli_build.kai`

### 169-170  net 1, risk low, duplicate-logic
- **Claim** (P503-6, X1-duplicate, 169-170): Inline re-implementation of cli_fs.stem, including the `.kai` special case. Lines 355-356 (run_in) and 371-372 (run_wasi) repeat basename plus drop_suffix too, one removable line each.
  - Evidence: cli_fs.kai:86-89 `stem` has the same body, and cli_blocks already uses cli_fs.stem.
  - Copy that stays: tools/kai/cli_fs.kai:86
  - Defence: cli_fs.stem has the same body and cli_build already imports cli_fs. `base` is used only for the stem here. run_in and run_wasi differ only for a file literally named .kai.
- **Second judge** (remove, net 2, risk low): Lines 169-170 are exactly cli_fs.stem, including the `.kai` case, and stem is pub in an already imported module. The run_in and run_wasi sites lack that special case, so they differ for a file named just `.kai`.

## `tools/kai/cli_clean.kai`

### 16-16  net 1, risk low, duplicate-logic
- **Claim** (P503-10, X1-duplicate, 16-16): `has(args, flag)` re-implements `contains`.
  - Evidence: `args |> list.any(a => a == flag)` is stdlib/core/list.kai:188 contains, used as `xs |> contains(x)` elsewhere in tools/kai.
  - Copy that stays: stdlib/core/list.kai:188
  - Defence: Core `contains` is in scope and already used as `xs |> contains(x)` in tools/kai. `has` is private.
- **Second judge** (remove, net 2, risk low): has(args, flag) is list.contains with the same short-circuit equality. It is private, has two uses in this file, and names no extra concept.

## `tools/kai/cli_compile.kai`

### 241-295  net 4, risk low, duplicate-logic
- **Claim** (P504-2, X1-duplicate, 241-295): `whole_program` repeats the Linked/NoLlvm match that `native` writes again for build_modular (lines 291-294). Choose the build call first and match once.
  - Evidence: build_whole and build_modular both return Result[Outcome, Int] (cli_native.kai:279, 169). whole_program has one caller, line 289.
  - Copy that stays: tools/kai/cli_compile.kai:291
  - Defence: whole_program has one caller and repeats the Linked/NoLlvm match; both builders return the same type. Net is about 4 after formatting the merged call.
- **Second judge** (remove, net 4, risk low): whole_program has one caller and repeats the Linked/NoLlvm match written for build_modular. Choosing the build call first and matching once keeps the order: lacks_native, then modular, then build.

### 340-348  net 4, risk low, duplicate-logic
- **Claim** (P504-1, X1-duplicate, 340-348): Both branches of front_check run the same guarded compile and replay; they differ only in Err(rc) versus Err(1).
  - Evidence: Lines 341-343 and 345-347 are identical apart from the error value. One rc/replay and a three-way `if` does the same.
  - Copy that stays: tools/kai/cli_compile.kai:341
  - Defence: The two branches are identical except Err(rc) versus Err(1). The distinct exit status must be preserved with a three-way if.
- **Second judge** (remove, net 4, risk low): Both branches run the same guarded compile and replay and differ only in the Err status. One body with Err(if c backend { rc } else { 1 }) keeps the statuses and diagnostics.

## `tools/kai/cli_err.kai`

### 3-7  net 3, risk low, duplicate-logic
- **Claim** (P504-11, X1-duplicate, 3-7): `die` repeats the body of `fail` with code 2.
  - Evidence: Lines 4-7 and 10-13 differ only in the status; `die(msg)` can be `fail(msg, 2)`.
  - Copy that stays: tools/kai/cli_err.kai:10
  - Defence: die is fail(msg, 2) with the same message format. Keep the public `die` name and its #[doc]; only the body collapses to one line.
- **Second judge** (remove, net 3, risk low): die's body is fail(msg, 2): same message format and same Err. die stays as the named entry point and delegates to fail.

## `tools/kai/cli_io.c`

### 41-56  net 16, risk low, duplicate-logic
- **Claim** (P508-15, X1-duplicate, 41-56): kaicli_copy_exec is a second 'copy a file with its mode' primitive next to kaicli_copy_file, and it writes in place instead of renaming atomically.
  - Evidence: The only user is cli_mutate.kai:378, through cli_io.copy_exec (binding at cli_io.kai:6-7, which would also go). cli_sys.copy_file copies the bytes and the 0777 mode bits, which is enough for a pinned kaic2. pump() stays for stdin_to.
  - Copy that stays: tools/kai/cli_sys.c:131
  - Defence: The only user is cli_mutate.kai:378 (searched the whole tree), with a fresh destination in tmp. cli_sys.copy_file copies the bytes and the 0777 bits, which keeps kaic2 executable. pump stays for stdin_to. The binding in cli_io.kai goes too.
- **Second judge** (remove, net 19, risk low): The only user of copy_exec (cli_mutate.kai:378) copies kaic2 into a fresh scratch path, where cli_sys.copy_file gives the same bytes and mode. Deferred signals use SA_RESTART, so copy_file's lack of an EINTR retry does not matter. Atomic rename and the 0777 mask are harmless here.

## `tools/kai/cli_layout.kai`

### 41-45  net 4, risk low, duplicate-logic
- **Claim** (P505-4, X1-duplicate, 41-45): `nonempty_env` re-implements the empty-is-unset env read of cli_caches.env_or.
  - Evidence: Both uses (lines 69 and 76-77) can be env_or with the fallback as default. cli_caches imports only os.env, so there is no cycle.
  - Copy that stays: tools/kai/cli_caches.kai:6
  - Defence: env_or has the same empty-is-unset semantics. cli_caches imports only os.env, so no cycle. Both call sites convert directly (the KAIKAI_HOME guard works with l.root as the default), and the os.env import in cli_layout goes away.
- **Second judge** (remove, net 4, risk low): nonempty_env applies the same empty-is-unset rule as cli_caches.env_or, and both callers can be written with a default. cli_caches imports only os.env, so there is no cycle. The net counts the new import and the rewritten home().

## `tools/kai/cli_manifest.kai`

### 222-234  net 10, risk low, duplicate-logic
- **Claim** (P505-10, X1-duplicate, 222-234): scan_js repeats scan_fmt: walk to a table header, track whether inside it, return the first value read by a line reader.
  - Evidence: Lines 205-217 and 222-234 differ only in the header ([fmt] or [js]) and the reader (width_value or quoted_value(line, "module")).
  - Copy that stays: tools/kai/cli_manifest.kai:205
  - Defence: Line-by-line the two scanners differ only in the header string and the line reader; both use trim equality for the header. No test or other caller depends on scan_js itself (only js_module, used by cli_build). One parameterised scanner behaves the same.
- **Second judge** (remove, net 12, risk low): scan_fmt and scan_js are the same table walk and differ only in the header string and line reader. A scan_table(ls, header, insec, read) helper covers both without flags, and opens_fmt goes away with it.

## `tools/kai/cli_memo_place.kai`

### 21-27  net 6, risk low, duplicate-logic
- **Claim** (P505-7, X1-duplicate, 21-27): core_cache_dir is the same argv flag-value scanner as cli_memo_key.user_cache_dir with another flag name.
  - Evidence: cli_memo_key.kai:42-47 and these lines differ only in the literal. cli_memo_place already imports cli_memo_key, so one `flag_value(argv, name)` serves both.
  - Copy that stays: tools/kai/cli_memo_key.kai:42
  - Defence: The scanner is identical except for the flag literal. There is even a third copy, cli_compile.flag_value (cli_compile.kai:107). cli_memo_key is already imported by cli_memo_place, so one pub flag_value there serves all of them.
- **Second judge** (remove, net 7, risk low): core_cache_dir and user_cache_dir are the same argv scan with a different flag. A flag_value(argv, name) helper in cli_memo_key, already imported by cli_memo_place, behaves the same; update the user_cache_dir callers.

## `tools/kai/cli_nativedeps.kai`

### 204-205  net 2, risk low, duplicate-logic
- **Claim** (P508-2, X1-duplicate, 204-205): Private unique() is an order-preserving dedup of [String], the same as list.uniq.
  - Evidence: foldl with contains followed by reverse keeps first occurrences. Its callers are at lines 142, 208 and 214.
  - Copy that stays: stdlib/core/list.kai:250
  - Defence: Same order-preserving contains-based dedup as list.uniq, with the same complexity. It is private, and its callers are only in this file (142, 208, 214).
- **Second judge** (remove, net 3, risk low): unique() is an order-preserving first-occurrence dedup on [String], the same result as list.uniq, which other CLI modules already use. It has three call sites in this file.

### 356-364  net 3, risk low, duplicate-logic
- **Claim** (P508-6, X1-duplicate, 356-364): The depth-limited (3 levels) dir_walk filtered by suffix is written twice, in headers_below (.h) and stray_sources_note (.c).
  - Evidence: Lines 226-228 and 362-364 compute the same split("/") depth difference <= 3. A helper taking dir and suffix would serve both.
  - Copy that stays: tools/kai/cli_nativedeps.kai:226
  - Defence: Both use the same is_dir guard, dir_walk, suffix test and depth<=3. Generalizing headers_below to files_below(dir, suffix), with sort moved to the header caller, collapses the whole `stray` expression. No separate new helper is needed.
- **Second judge** (remove, net 3, risk low): Same depth<=3 suffix filter over dir_walk. A helper with the is_dir guard can serve both. Keep the list.sort only in headers_below, because stray_sources_note takes the head of the unsorted walk.

### 388-394  net 6, risk low, duplicate-logic
- **Claim** (P508-7, D1-impossible, 388-394): link_hint dedups the lib entries by value, but its input is already unique by value.
  - Evidence: The only caller passes p.native (cli_plan.kai:195), which is the output of cli_nativereach.in_build (cli_compile.kai:224). in_build always runs cli_nativedeps.dedupe, whose key for kind "lib" has an empty scope, so each lib value appears once.
  - Defence: The only Plan constructor that sets native is cli_compile.kai:227, from cli_nativereach.in_build. Both of its branches run dedupe, whose scope for kind lib is empty, so values are unique. link_hint's only caller passes p.native.
- **Second judge** (remove, net 6, risk low): The only caller passes Plan.native, which always comes from cli_nativereach.in_build and is deduped by dedupe(). For kind 'lib' that key is the value alone, keeping the first occurrence, so the local fold changes nothing.

## `tools/kai/cli_plugin.kai`

### 25-29  net 5, risk low, duplicate-logic
- **Claim** (P508-4, X1-duplicate, 25-29): find_exec is list.find with cli_sys.is_exec as the predicate.
  - Evidence: list.find is effect-polymorphic, and cli_plan.kai already passes an is_exec lambda to find. find_exec's only caller is cli_plugin.find at line 22.
  - Copy that stays: stdlib/core/list.kai:83
  - Defence: Plain list.find with is_exec. Private, with one caller. It must be written as qualified list.find with a lambda, because this module defines its own pub find.
- **Second judge** (remove, net 5, risk low): find_exec is exactly list.find with is_exec, with the same order and short circuit. Call list.find qualified with a lambda, since cli_plugin defines its own pub find.

## `tools/kai/cli_pool.kai`

### 62-66  net 4, risk low, duplicate-logic
- **Claim** (P508-14, X1-duplicate, 62-66): The queued-task arm of await repeats the body of now (make_room, reap(start), append to done).
  - Evidence: Lines 63-65 equal lines 74-76, apart from filtering the key out of todo. The arm can call now() on a pool with the filtered todo.
  - Copy that stays: tools/kai/cli_pool.kai:73
  - Defence: make_room never touches todo, so now(Pool{...p, todo: filtered}, backend, t) produces the same room, Done and pool.
- **Second judge** (remove, net 4, risk low): Neither start nor make_room reads todo. The queued arm can be now(Pool { ...p, todo: <filtered> }, backend, t), which gives the same Done and Pool. Same module.

## `tools/kai/cli_wasm.kai`

### 71-75  net 4, risk low, duplicate-logic
- **Claim** (P511-12, X1-duplicate, 71-75): Private `sha256_of(file)` duplicates the file hashing already provided.
  - Evidence: Same body as cli_guard_memo.toolchain_digest (lines 57-61) and equivalent to cli_hash.digest([cli_hash.Bytes(file)]). cli_hash imports only cli_file_digest and cli_sys, so there is no cycle.
  - Defence: Same sha_new/sha_file/sha_hex sequence as cli_guard_memo.toolchain_digest and cli_hash.digest([Bytes]). cli_wasm imports neither, so one import is added back. No cycle.
- **Second judge** (remove, net 4, risk low): cli_hash.digest([cli_hash.Bytes(file)]) runs the same sha_new, sha_file (result ignored), sha_hex sequence. Importing cli_hash creates no cycle: its import chain never reaches cli_wasm.

## `tools/native-perf/benches/rb_tree.kai`

### 1-124  net 122, risk low, duplicate-logic
- **Claim** (P516-5, X1-duplicate, 1-124): A reformatted copy of the canonical red-black tree, kept only so rbtree_corpus.kai can import it. Point the bench at examples/perceus instead.
  - Evidence: diff shows layout-only differences (braces on one line or several). README and rbtree_corpus.kai:3 say it is copied from examples/perceus. The only importer in benches is rbtree_corpus.kai; run.sh would need a --path or equivalent.
  - Copy that stays: examples/perceus/rb_tree.kai:1
  - Defence: Token-identical to examples/perceus/rb_tree.kai once comments are stripped (924 tokens each); only rbtree_corpus.kai imports it, the bench is not CI-wired, and no reason to pin a separate copy is stated. The proposed method is wrong: 'kai build' rejects --path (ran it). Needs a symlink or a package layout instead; neither was tested.
- **Second judge** (remove, net 123, risk low): Token-identical to examples/perceus/rb_tree.kai once comments and whitespace are stripped. kai build has no --path flag, so replace the copy with a symlink; a scratch build of the bench through a symlinked rb_tree.kai worked. This would be the repo's first symlink.
- **Second judge** (remove, net 117, risk low): The code is identical to examples/perceus/rb_tree.kai once comments, docs and layout are ignored. kai build has no --path option, so run.sh must copy the example next to a copy of rbtree_corpus.kai in its temp dir; net_lines counts that. Update the README line. The bench is not in CI. Building rbtree_corpus.kai by hand in place will no longer work, and a symlink would be fragile on a Windows checkout.
- **Second judge** (remove, net 122, risk low): Ignoring comments and whitespace, the bench copy is identical to examples/perceus/rb_tree.kai. run.sh is manual and no gate reads the copy. `kai build` takes no --path, so replace the file with a relative symlink (the repo has no symlinks today), or have run.sh copy the canonical file into its temp dir next to rbtree_corpus.kai (a few lines). Update the README and header note.

## `tools/pattern-shape-gen.py`

### 796-801  net 2, risk low, duplicate-logic
- **Claim** (P517-12, X1-duplicate, 796-801): The obs_* dependency collection is written twice, here and at lines 749-753. One helper over a list of matches covers both.
  - Evidence: Identical nested loop over arms and binders calling obs_deps.
  - Copy that stays: tools/pattern-shape-gen.py:749
  - Defence: The same nested obs_deps collection appears at lines 749-753. Both are in one module, so a helper has no cycle problem. The net saving after the helper is small.
- **Second judge** (remove, net 3, risk low): Same nested obs_deps loop in the same order. The gain is real only if the helper also returns the obs_fn_body list and both callers use it (incomplete_program passes [m for _, m in matches]).

## `tools/run-mn-determinism.sh`

### 153-159  net 6, risk low, duplicate-logic
- **Claim** (P520-15, X1-duplicate, 153-159): build_arm and the ARMS pair are identical to the ones in run-mn-deadlock-banner.sh.
  - Evidence: run-mn-deadlock-banner.sh:44-52 has the same ARMS=("kai" "single-tu-O2") and the same case body; both already source tools/lib/single-tu.sh.
  - Copy that stays: tools/run-mn-deadlock-banner.sh:46
  - Defence: The build_arm bodies and ARMS values are identical. Both scripts already source tools/lib/single-tu.sh, so build_arm can move there with no cycle, using the caller's $KAI. It cannot be sourced from run-mn-deadlock-banner.sh itself.
- **Claim** (X-dups-tools-38, X1-duplicate, 153-159): build_arm is identical to the one in run-mn-deadlock-banner.sh; it belongs in tools/lib/single-tu.sh, which both source.
  - Evidence: Bodies identical. Both scripts source tools/lib/single-tu.sh (determinism:33, deadlock-banner:27).
  - Copy that stays: tools/run-mn-deadlock-banner.sh:46
  - Defence: Bodies are identical and both scripts already source tools/lib/single-tu.sh. It uses only $KAI and kai_build_single_tu.
- **Second judge** (remove, net 6, risk low): build_arm is byte-identical and both scripts already source tools/lib/single-tu.sh, which can hold it. KAI is set in both callers.

## `tools/symid-pipeline-gate.sh`

### 16-444  net 22, risk low, duplicate-logic
- **Claim** (P523-6, X1-duplicate, 16-444): The `kaic2 --edition $(cat EDITION) --dump-symids --path <fix> --path stdlib` invocation is written out about 15 times, and the growing temp-dir trap list is retyped 7 times. One dump() helper and one temp root would replace them.
  - Evidence: Invocations at lines 16, 56, 85, 113, 123, 143, 161, 172, 190, 204, 223, 236, 254, 268, 286. Traps at 141, 170, 267, 284, 319, 352, 438; the last one has already drifted (see P523-B4).
  - Defence: The repeated invocations differ only in extra flags, paths and stderr handling, all passable through a dump() "$@" helper. The traps are cumulative retypes and the last one has drifted. Nothing else sources this file. Net saving is nearer 20 than 30.
- **Claim** (P523-7, C2-history, 78-82): The comment narrates the fixed bug in the past tense (performs reached KIR with no identity). Keep the present-tense invariant: each homonymous perform decodes to its own module's Log. Lines 218-220 have the same kind of narration about the unbox pass.
  - Evidence: Lines 79-81 say `so its performs reached KIR with no identity and the two were told apart by the spelling alone`; lines 219-220 say `direct` took the homonym's boxed class.
  - Defence: Past-tense narration. Keep the invariant and the trap (a contested effect is spelled Log__<home> before the resolver, a name the symbol table does not hold) in present tense.
- **Claim** (P523-2, T1-cant-fail, 380-383): The textual check that monomorph does not mint a spec callee from its mangled name greps for a variable called `mangled` that does not exist. A regression written with any other name passes.
  - Evidence: grep -nw mangled over stage2/compiler/monomorph*.kai finds only comments, and there is no EVar( or EModCall( construction there; the only EModCall hits are pattern arms.
  - Defence: The grep was added in 5c05b0ff3 to guard the removed EVar(mangled)/EModCall(host, mangled) fallback. Commit 4df46929c (#2682) then removed bare_spec_callee and spec_ref_kind, and `mangled` and EVar now appear in monomorph only in comments. EName, EModCall and mk_name construction is caught by the mints check in symid-census/gate.py, which has no monomorph ledger entry. Lines 207-216 check spec ids behaviourally.
- **Second judge** (remove, net 22, risk low): A dump() helper (callers keep their own stderr redirects) and one temp root remove the repetition; the single trap also fixes later traps that drop directories. The mangled-name grep can go, because the SPECFIX need '^perceus main pick__mono__Int/0#[0-9]+ ...' in the same gate fails on a missing id. The history comments can be reworded.

## `tools/test-stage1-imports.sh`

### 7-36  net 17, risk low, duplicate-logic
- **Claim** (P529-26, X1-duplicate, 7-36): Same kaic1 compile, cc, diff-golden script as test-stage1-homonyms.sh, differing only in directory and messages.
  - Evidence: Lines 7-36 match homonyms 6-35 and shadow-capture 6-35. One parametrised script covers all three.
  - Copy that stays: tools/test-stage1-homonyms.sh:6
  - Defence: Same kaic1, cc and diff steps as homonyms; only directory and messages differ. A shared script needs a name argument plus Makefile lines 307-319 updates, and should keep a per-fixture failure hint. Both are shell scripts, so no import problem.
- **Second judge** (remove, net 17, risk low): Same compile, cc and golden-diff sequence as the homonyms script. A shared shell function taking the name and the three failure messages keeps diagnostics and Make targets. The helper cost is split with K3506.

## `tools/test-stage1-shadow-capture.sh`

### 6-35  net 17, risk low, duplicate-logic
- **Claim** (P529-27, X1-duplicate, 6-35): Third copy of the kaic1 fixture runner; the only difference is 2>&1 on the program run.
  - Evidence: Body is identical apart from DIR and FAIL message text.
  - Copy that stays: tools/test-stage1-homonyms.sh:6
  - Defence: Identical body apart from DIR, messages and 2>&1 on the program run. The shared runner must keep 2>&1, or a runtime panic would no longer be part of the diffed output.
- **Second judge** (remove, net 17, risk low): Third copy of the same runner; only 2>&1 on the program run and the messages differ. Use the same shared function as K3505, with the 2>&1 choice settled for this script.
