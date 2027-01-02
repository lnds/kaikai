# stdlib roadmap

Per-module rollout plan for `stdlib/`, organised by what unblocks
what. The catalog and effect bindings live in
`docs/stdlib-layout.md` (Doc *Layout*) and `docs/effects-stdlib.md`
(Doc B). This doc sits on top of both: Layout pins the *shape* of
each module, this one pins the *order*.

Pinned 2026-05-02 after the post-Tongariki gap audit. Open Q2 of
Layout (observability — log/trace/metrics) was resolved on the
same date as **option (b)**: a minimal `log` lives in stdlib over
a dedicated `Log` effect; structured `ahu.log` / `ahu.trace`
sit on top.

**Refreshed 2026-05-08** (issue #367 — doc reconciliation). The
*Current inventory* table below is the corrected snapshot; most of
Tier S1 and S2 shipped between 2026-05-02 and 2026-05-04 and the
old "not started" markers no longer reflect reality. The Tier
plan sections that follow describe the design intent of each lane
at the time it was queued — read those alongside the inventory
above to see which acceptance bars have been met.

**Re-verified 2026-05-16** (issue #604 docs honesty audit). The
inventory below was spot-checked against `stdlib/` and closing
PR numbers; no new drift caught. New rows added this cycle:
`collections/map` round-out + qualified migration + pipes (#613),
`core/string` drop_prefix/drop_suffix (#632), `net/http` automatic
redirect following (#357). `net/http` server-side `#[unstable]`
helpers (#605) shipped under the existing "What's still open" row
and have been moved into the inventory.

## Why now

Tongariki (m1–m13 + m14 partial) closed at 0.37.0. The language
is feature-complete enough that the next wave of value comes from
the libraries on top, not from new compiler features. Two
products depend directly on stdlib reaching parity:

- **`ahu`** — OTP-style application layer (supervisors, registry,
  GenServer-analog). Needs `fs`, `os`, `time` (full Clock
  handler), and structured logging primitives to express its
  default behaviours.
- **`manutara`** — web framework (Phoenix-LiveView style). Needs
  `net.http` client (for outbound calls in templates / fetchers)
  and indirectly drives the eventual server-side `net.http.server`
  module that lives **inside manutara**, not stdlib.

Both products are post-MVP. Stdlib gaps are what gates them.

## Current inventory

What ships in `stdlib/` today:

```text
core/         char.kai char_unicode.kai io.kai kinds.kai list.kai option.kai
              result.kai runtime.kai string.kai tuple.kai
collections/  convert.kai hashmap.kai hashset.kai map.kai queue.kai set.kai
              stack.kai vec.kai
math/         bigint.kai (+ bigint_* helpers) bits.kai complex.kai int.kai
              linalg.kai numeric.kai real.kai
crypto/       hash.kai kdf.kai legacy.kai mac.kai
encoding/     base64.kai hex.kai json.kai json_bind.kai json_lex.kai toml.kai
              toml_lex.kai toml_tree.kai utf8.kai
fs/           dir.kai file.kai path.kai
net/          dns.kai http.kai tcp.kai udp.kai unix.kai url.kai
os/           args.kai env.kai process.kai
date/         rfc3339.kai
effects/      concurrent.kai os.kai
regexp/       engine.kai syntax.kai
text/         format_spec.kai
web/          dom.kai fetch.kai run.kai storage.kai timer.kai wait.kai
top-level:    actor.kai array.kai bin.kai date.kai decimal.kai decimal_big.kai
              effects.kai ffi.kai gen.kai log.kai loop.kai money.kai path.kai
              protocols.kai random.kai random_secure.kai rational.kai
              reader.kai regexp.kai seq.kai spawn.kai stream.kai
              string_builder.kai text.kai time.kai trace.kai uuid.kai writer.kai
```

What landed since the previous snapshot (2026-05-02 → 2026-05-08):

| Module                                  | Status                                                                                                                         |
|-----------------------------------------|--------------------------------------------------------------------------------------------------------------------------------|
| `fs/file`                               | shipped via PR #132 (3 public fns: `file.read`, `file.write`, `file.append`, now returning `Result` and never panicking on I/O failure, #3196); minimum-viable extras shipped via #345 (`exists`, `delete`, `rename`; the bare core names are gone, `kai migrate` rewrites old call sites to `file.*`); module-qualified surface `file.exists` / `file.delete` / `file.rename` shipped via #423 (closes the gap where `import fs.file` did not expose the #345 ops); `read_range(path, offset, length)` (positioned read of a byte range, #3562) shipped; `read_bytes`/`write_bytes` over `Array[Byte]` shipped; `metadata` (`FileMetadata { size, modified, is_dir, is_file, is_symlink, mode }` over `stat(2)`, following symlinks) shipped via PR #3162; chunked streaming ops `open_read`/`read_chunk`/`open_write`/`write_chunk`/`close_file` + `FileHandle` shipped via PR #804 (issue #771 Phase 1, R1-pool default handlers); lazy line surface shipped via issue #801 (`stdlib/stream.kai` — push carrier, pipe-canonical combinators, `read_lines`/`write_lines`, `ReadFault` recovery; supersedes #771 Phase 2 bracket surface); `create_new` (exclusive creation with a given mode), `set_mode` and `FileMetadata.mode` shipped; typed capabilities on `FileHandle` shipped via PR #1452 (closes #1251) (`Perm`/`Semilattice`: `open_read` → `FileHandle<read>`, `open_write` → `FileHandle<read + write>` over an `O_RDWR` fd, per-op capability requirements, `file_handle(fd)` minting for handlers/tests) |
| `fs/dir`                                | shipped via #344: public fns `dir.list_dir`, `dir.create_dir`, `dir.remove_dir`, `dir.remove_all`, `dir.walk` over `kai_core_dir_*` primitives; rides `File`; v1 walk does not follow symlinks |
| `os/env`                                | shipped via PR #131 (partial) + PR #143 (close, closes #127); 4 public fns                                                     |
| `os/args`                               | shipped via PR #131 + PR #143; 2 public fns (`args_argv`, `args_program_name`)                                                 |
| `os/process` (runtime + effect)         | shipped via PR #142 (closes the runtime side of #126); popen-shaped stdio pipes (`start_piped`/`write_stdin`/`close_stdin`/`read_stdout` ops, pclose-shaped `wait`) shipped via #1591; `pipe_stderr` flag + `read_stderr` op shipped via #2089; `start_group`/`kill_group` ops shipped via #2316; `uid` op (`geteuid`) shipped via #2789 |
| `os/process` (Kai wrapper)              | shipped (closes #346): `process.start`, `process.wait`, `process.kill`, `process.exit`; pipe surface (`start_piped`, `pipe_to`, `pipe_from`, `write_stdin`, `close_stdin`, `read_stdout`, `read_all`) shipped via #1591; stderr capture (`pipe_errs`, `read_stderr`) shipped via #2089; process groups (`start_in_group`, `kill_group`) shipped via #2316; `process.uid` shipped via #2789 |
| `time` Clock default handler            | shipped via PR #134 — `kai_default_clock_wall_now`, `kai_default_clock_monotonic_now`, `kai_default_clock_sleep_ns` are wired  |
| `web/dom`, `web/timer`, `web/fetch`, `web/storage`, `web/run` | shipped via #3136: the browser stdlib as ordinary effects over `extern "js"`; events delivered as values through a host queue, `next_event` parks the fiber until the page posts |
| `crypto/hash`, `crypto/mac`             | shipped via PR #146 (S2 #5): 626 LOC pure-Kai SHA-256/SHA-512 + 83 LOC HMAC; `String` and `Array[Byte]` digest forms via PR #3616 (closes #3609) |
| `crypto/kdf`                            | shipped: PBKDF2-HMAC-SHA-256 and scrypt as `extern "kai"` builtins over `stage2/runtime/kdf.h`, and `constant_time_eq` |
| `crypto/legacy`                         | shipped via PR #3153: pure-Kai SHA-1 (RFC 3174) and MD5 (RFC 1321) for interoperability; broken for security                   |
| `random_secure`                         | shipped via PR #144 (closes #140): 44 LOC, 2 public fns over `getrandom(2)` / `arc4random_buf`                                 |
| `log` (stdlib minimal)                  | shipped via PR #145 (S2 #7, closes #141): 52 LOC, 4 public fns (`log_debug/info/warn/error`) over a default `Log` handler      |
| `concurrent/nursery`                    | shipped — `pub fn nursery[t, e]` lives in `stdlib/spawn.kai:95` (top-level, not a `concurrent/` subdir)                        |
| `actor` spawn with explicit policy      | shipped (closes #763): `spawn_actor_policy(policy, body)` in `stdlib/actor.kai` — spawned actor's mailbox honours an explicit `MailboxPolicy` (bounded back-pressure / drop policies); new runtime primitive `kai_mailbox_alloc_bounded_unowned` (owner-reassign protocol, no parent `mailbox`-slot clobber); fixtures `examples/effects/issue_763_spawn_actor_policy_{block_sender,drop_oldest}.kai` |
| `math/real` libm bindings               | shipped via PR #359 (closes #343): sqrt, trig, exp/log, pow, atan2 over libm; `fmod` follow-up via #364 enables `Real % Real`  |
| `encoding/json` Real numbers            | shipped (closes #361): decoder accepts decimals + scientific notation; new `JReal(Real)` variant alongside `JNum(Int)`         |
| `#[derive(Json)]` typed struct binding  | shipped via PR #1489 (closes #1280): `#[derive(Json)]` emits `impl Json for T` (`to_json` / `of_json`) plus a `<lower(t)>_of_json` shim, over records of `String`/`Int`/`Real`/`Bool`/`[t]`/`Option[t]`/nested-record fields. Four binding policies fixed in the derive: field names go to the wire verbatim (no case conversion); `Option[t]` accepts an explicit `null` and a missing key alike, every other field is required; failures are `Result[t, JsonError]` carrying the JSON path to the offending node (`address.boxes[2].zip`); unknown keys are ignored. `protocol Json` in `stdlib/protocols.kai`; `JsonValue` / `JsonError` / runtime in `stdlib/encoding/json_bind.kai` (kept out of the auto-loaded core so `JNull` is not eager-seeded into every binary); impl builder in `stage2/compiler/json_derive.kai`. Sum types derive under a fixed adjacently-tagged envelope `{"tag": "<Variant>", "value": <payload>}` (closes #1488): nullary → `value: null`, single-payload → the lone encoding, multi-payload → a JSON array; decode routes on `tag` and decodes `value` against the variant's payload, an unknown tag is a located `JsonError` naming the accepted variants. `Option[Option[t]]` and generic payloads/fields are rejected at the derive with a located diagnostic. Per-field `#[json(rename = "wire")]` / `#[json(default = <expr>)]` / `#[json(skip)]` overrides layer on top (closes #1487): `rename` sets the wire name, `default` supplies a value for an absent key without weakening the required-field policy, `skip` drops a field from the wire and requires a `default` or `Option` to reconstruct it on decode; a `#[jsom]` typo is a compile error. Fixtures `examples/stdlib/json_derive_{roundtrip,sum_roundtrip,absence,error_path,overrides,jsom_typo,skip_no_default,multi_combinator}.kai` + `examples/negative/derive/derive_json_{sum_type,unbindable_field}.kai` + `examples/multi-module/issue-{1852-cross-module-derive-json,1870-derive-json-contested-field}/` |
| `encoding/toml` floats + located decode errors | shipped via PR #2068 (closes #2056): `TReal(Real)` joins `TomlValue`; the decoder reads signed floats with a fractional part, an exponent, or both (`0.8`, `-0.01`, `+2.5`, `1e6`, `5e+22`, `6.626e-34`), requiring a digit on each side of the `.` and after the exponent marker — `inf`, `nan` and `_` digit separators stay out of the subset. The encoder appends `.0` when `real_to_string` prints an integral value with no `.` or exponent, so a float round-trips as a float. `decode_report` returns `Result[TomlValue, TomlError]` with the 1-based line and bare key the parse stopped on (`error_message` renders `line 5: key threshold: unsupported or malformed value, or a repeated key`); `decode` keeps its `Option` shape. Fixtures `examples/stdlib/toml_{float_values,decode_report}.kai` |
| `encoding/toml` dotted and quoted table headers | closes #2772: a header is a dotted key path of bare or quoted segments and nests (`[native.sqlite]`, `[native."db.pg"]`, sub-tables of `[[array]]` elements); a table defined twice, a key set twice, or a header over a non-table value rejects the document. Tests in `tests/stdlib/toml_structure_test.kai` |
| `encoding/toml` contract tests + split | shipped via PR #3150: `tests/stdlib/toml_test.kai` pins the public surface (mutation sweep: no surviving non-equivalent mutant); the codec splits into `toml.kai` (surface), `toml_lex.kai` (scanners, encoder text forms) and `toml_tree.kai` (table builder). Fixes: the most negative integer decodes, a repeated key in an inline table rejects, `encode` keeps an empty array and quotes keys outside the bare charset |
| `regexp` contract tests + split | shipped via PR #3147: `tests/stdlib/regexp_test.kai` pins every public function (mutation sweep: no surviving non-equivalent mutant); the engine splits into `regexp` (API + Pike VM), `regexp.syntax` (AST + parser) and `regexp.engine` (NFA builder), and the debug functions move with their types (`syntax.parse_pattern`, `syntax.ast_show`, `engine.compile_nfa`, `engine.nfa_show`). Behaviour: matching is by codepoint, captures are leftmost-first (Perl/RE2), `split` cuts at empty matches, and repeat counts above 1000, patterns over 1,000,000 nodes after repeats and inverted class ranges are compile errors. |
| `encoding/json` contract tests + driver refactor | shipped via PR #3148: `tests/stdlib/json_test.kai` pins decode, encode and the `json_bind` readers (mutation sweep: no surviving non-equivalent mutant); the decoder driver steps return the next state (worst cognitive complexity 83 → 14). Fixes: leading zeros and raw control characters yield `None`, the most negative integer decodes, a `JReal` always encodes with a fraction so it decodes back as `JReal`, and a missing tuple element is located by its index. |
| `net/http` contract tests + quality floor | shipped via PR #3149: wire-level and loopback contract tests (`tests/stdlib/http_wire_test.kai`, `http_loopback_test.kai`), mutation sweep with zero unexplained survivors, parsing flattened into shared helpers. Fixes: invalid or out-of-range ports are errors, empty header names reject, query-only URLs keep their host, `chunked` matches case-insensitively, and a truncated `read_request` body is an error. |
| `encoding/utf8` + `json_decode_report` | shipped via PR #3154: `encoding.utf8` validates and decodes `[Byte]` (`decode` returns `Err(offset)`, `decode_lossy` substitutes maximal ill-formed subparts); `json_decode_report` returns `Result[JsonValue, JsonParseError]` with byte offset, line, column and reason, sharing one parser with `json_decode`. Tests: `tests/stdlib/utf8_test.kai`, `tests/stdlib/json_report_test.kai`. |
| `encoding/json` absence-aware drilling | shipped: `json.get` and `json.at` return `Option[JsonValue]` (breaking: they returned `JNull` on a miss); a missing key is `None`, a present `null` is `Some(JNull)`; chain with `||` into the `as_*` extractors. Fixture `tests/stdlib/json_test.kai` |
| `encoding/json` pretty encoder             | shipped (closes #3521): `json_encode_pretty(v, indent)` shares the compact walker; output matches Python `json.dumps(v, indent=n, ensure_ascii=False)`; `\b` / `\f` escape short. Fixture `examples/stdlib/json_pretty.kai` |
| `encoding/json` surrogate-pair UTF-8    | shipped (closes #362): decoder folds `\uD8xx\uDCxx` pairs into 4-byte UTF-8 sequences; BMP `\uXXXX` emits 1–3 UTF-8 bytes; encoder emits raw UTF-8 verbatim per RFC 8259 §8.1; lone or invalid surrogates yield `None` |
| `core/tuple` helpers                    | shipped (closes #348): `tuple.swap`, `tuple.map_fst`, `tuple.map_snd`, `tuple.map_pair`, `tuple.first`/`second`/`third`. `fst`/`snd` projections stay field-access only — adding bare `pub fn fst`/`snd` poisons every existing `record.fst` access whose receiver type isn't yet pinned by inference (see module header) |
| `core/list` surface expansion           | shipped (closes #340): `last`, `init`, `partition`, `split_at`, `span`, `chunk`, `windows`, `intersperse`, `enumerate`, `zip3`, `scan`, `group_by`, `find_map`. `group_by` uses Erlang/Elixir consecutive-key semantics; its key type is still `Int` for v1 (it carries no `: Eq` bound), unlike `uniq` which is now `[t : Eq]` (see the aggregate-generalisation row) |
| `core/list` + `math` aggregate generalisation | shipped (closes #891, on #890's free-fn protocol bounds): `sum`/`product` → `[t : Numeric]`, `max`/`min`/`sort` → `[t : Ord]`, `uniq` → `[t : Eq]`. `max`/`min` keep the `Option[t]` wrapper. `Numeric` (`stdlib/math/numeric.kai`) carries `zero`/`one` (impls for Int/Real/Decimal); a ring is `Numeric + Add + Mul`, so `sum` folds `Add.add` from `zero()` and `product` folds `Mul.mul` from `one()`. Fixtures `examples/stdlib/aggregate_{overload_arity,numeric_ring,ord_eq,uniq_wrapper_eq,qualified_call}.kai`. Surfaced four compiler bugs, three fixed upstream (#894 op-name collision, #899 bound-blind shadowing, #900 interpolation collision) and the fourth — qualified-call monomorphisation (`EModCall` callees were never rewritten to their `__mono__` spec, so `list.sum(...)` ran the un-instantiated generic and panicked on the nullary `zero()`) — fixed in this lane (`fix(monomorph)`). Selfhost byte-identical on C + native |
| `core/string` surface expansion         | shipped partially against #338: `split`, `replace`, `pad_left`, `pad_right`, `lines`, `chars`, `is_blank`. `split(s, "")` panics; `lines("")` returns `[]` (Python/Rust convention). Five proposed helpers (`index_of`, `to_upper`/`to_lower`, `is_empty`, `reverse`) deferred to #396 — each collides on bare name with an existing core export, and `--include-prelude-tests` does not honor the typer's first-arg-type narrowing across modules (resolver fix → surface, mirroring #335 → #336) |
| `core/string` prefix/suffix family      | shipped (closes #632): `string.drop_prefix(s, prefix) : Option[String]` and `string.drop_suffix(s, suffix) : Option[String]` complete the `starts_with`/`ends_with` pair. `Some(rest)` when the affix is present, `None` otherwise — same shape as `to_int`, `log2`, `div_mod`; mirrors Rust's `str::strip_prefix`. Fuses membership check with slice so URL routers and CLI parsers stop hand-rolling the `if starts_with { slice(...) }` boilerplate the issue body called out |
| `core/string` one-sided trim + `from_chars` | shipped via PR #1629 (closes #1589): `string.trim_left` / `string.trim_right` remove whitespace (same set as `trim`) from one end only, reusing the `trim` scan loops — the primitive indentation-significant formats need; `string.from_chars : [Char] -> String` UTF-8 encodes each codepoint, the inverse of `chars` (encoder built on `int_to_byte_string`, no new runtime prim). Same lane fixed `to_upper`/`to_lower` multibyte corruption — the char rebuild went through `Show[Char]` interpolation, emitting raw low bytes for non-ASCII. Fixtures `examples/string/{trim_sided,from_chars_roundtrip,case_fold_multibyte}.kai` |
| `core/char` Unicode whitespace | shipped via PR #3546 (closes #3512): `char.is_whitespace` covers the Unicode `White_Space` set (matches Rust `char::is_whitespace`, Go `unicode.IsSpace`); `string.trim`, `trim_left`, `trim_right` and `is_blank` switch to it (breaking: they accepted only space, tab, `\n`, `\r`). `char.is_space` stays ASCII. Fixture `examples/unicode_whitespace/whitespace_set.kai` |
| `core/string` byte type + `from_bytes` | shipped via PR #1979 (closes #1978): `string.bytes(s)` returns `[Byte]` instead of `[Char]`, so the byte view no longer wears the codepoint type — `from_chars(bytes(s))` was well-typed and silently double-encoded every non-ASCII byte (`café` → `cafÃ©`). Reads octets through `string_byte_at_int`, no new runtime prim. `string.from_bytes : [Byte] -> String` is the inverse of `bytes`, as `from_chars` is of `chars`; the two round-trips no longer typecheck across each other. **Breaking** — callers consuming the elements as `Char` convert with `byte_to_int`. The huffman demo moved its symbol alphabet to `Byte` and dropped its ASCII lookup table, gaining correct non-ASCII round-trips. `http`/`random_secure` keep `[Int]` deliberately. Fixtures `examples/string/from_bytes_roundtrip.kai` + `examples/negative/type_invariants/from_chars_rejects_bytes.kai` |
| `core/string` index unit + boundary primitives | shipped via PR #1985 (closes #1982): `string.slice(s, from, len)` now indexes **Unicode codepoints** instead of bytes — it used to cut a multibyte sequence in half and return ill-formed UTF-8 with no error (`slice("café", 2, 2)` gave `f\xef\xbf\xbd`). Out-of-range indices clamp. `string.byte_slice(s, from, len) : Option[String]` keeps the byte-indexed cut and returns `None` when either end falls inside a codepoint or outside the buffer — `Option` rather than Rust's panic, consistent with `to_int` / `drop_prefix` / `drop_suffix`, none of which panics on bad input. `is_char_boundary` / `floor_char_boundary` / `ceil_char_boundary` are the truncate-to-N-bytes-without-splitting primitives Rust stabilised in 1.91. Coherence of the search/slice pair: rather than move `index_of` off byte offsets, both halves ship — `index_of` (bytes) pairs with `byte_slice`, `char_index_of` (codepoints) pairs with `slice`; the byte offset stays available for `char_indices` and the boundary primitives, and neither pair can feed the other's index unit by accident. **Breaking** — a caller slicing ASCII is unaffected (one codepoint is one byte); a caller feeding `index_of` into `slice` moves to `byte_slice` or `char_index_of`. Migrated: `stdlib/stream.kai` (cut at a `\n` offset) and `demos/9d9l/{weather,vectores}` (byte-level by construction). Fixtures `examples/string/{slice_codepoints,byte_slice_boundary}.kai` |
| `core/string` byte-offset `slice` + `char_slice` | shipped (closes #3195): `string.slice(s, from, len)` counts bytes like `length`, `index_of` and `char_at`, so a search offset always slices correctly (`slice("añb=c", 0, index_of("añb=c", "=") ?? 0)` is `añb`); it panics when an end falls inside a multibyte character. The codepoint cut is `string.char_slice`, with the `char_` prefix of `char_index_of` / `char_count`. **Breaking** — `slice` changes meaning on non-ASCII text; callers that counted codepoints move to `char_slice`. Fixtures `examples/string_offsets/*.kai`, `examples/string/char_slice_codepoints.kai` |
| `core/string` integers in a radix       | shipped (refs #2823): `to_int_radix(s, radix) : Option[Int]` parses radix 2..36, digits in either case, an optional `+`/`-`, `None` on a radix out of range, an invalid digit or overflow; `int_to_string_radix(n, radix) : Option[String]` is the lowercase inverse with a leading `-` for negatives. `to_int` stays base 10. Both are builtins core declares with `extern "kai"`, so a program that does not call them compiles no code for them. A leading space is rejected, unlike `to_int`, whose `strtoll` skips it. **Breaking** — `encoding.hex` drops `to_int` / `from_int` and keeps only byte `encode` / `decode`; a hex integer goes through the core pair with radix 16. Fixture `examples/string/int_radix.kai` |
| `core/string` byte primitives | shipped via PR #3554 (closes #3553, #3552, #3550): `starts_with` / `ends_with` compare in place (`string_has_at`, one `memcmp`, no slice); `string.to_byte_array(s) : Array[Byte]` is one allocation; `string.bytes` builds its `[Byte]` natively in one pass; `utf8.is_valid_string(s) : Bool` validates the string buffer in place with the acceptance rules of `utf8.is_valid`. Fixture `examples/stdlib/string_byte_prims.kai` |
| `core/string` search family             | shipped via PR #3152: `string.contains(s, needle) : Bool`, `string.count(s, needle) : Int` (non-overlapping), `string.last_index_of(s, needle) : Option[Int]` (byte offset, pairs with `byte_slice`), `string.char_last_index_of(s, needle) : Option[Int]` (codepoint index, pairs with `slice`), `string.split_once(s, sep) : Option[(String, String)]`. Empty needle follows `index_of(s, "") == Some(0)`: `last_index_of` is `Some(length(s))`, `char_last_index_of` is `Some(char_count(s))`, `count` is `char_count(s) + 1`, `split_once` is `Some(("", s))`. Tests in `tests/stdlib/string_test.kai` |
| `array` bridge module                   | shipped (closes #366): top-level `stdlib/array.kai` with `array.from`, `array.to_list`, `array.copy` (sentinel-free since #1015 L1 — `from`/`copy` seed from the input, empty routes through the `array_empty` prim). `random.shuffle` flipped from O(n²) selection-sampling to O(n) in-place Fisher-Yates over a locally-built `Array[t]`; observable row stays `[t] -> [t] / Random` (masking pass drops the inner `Mutable`) |
| `decimal` div-by-zero hardening         | shipped (closes #363): `dec_div` returns `Option[Decimal]` (`None` on zero divisor) instead of silent `dec_zero`. **Breaking** — direct callers must `match` the result. |
| `decimal` `Show`                        | shipped (#3846): `Decimal`, and money carried by it, interpolate as `decimal.to_string`. |
| `collections/hashmap` mutable hash table | shipped (closes #374; #375 HashSet built on it): `stdlib/collections/hashmap.kai` — a **mutable** open-addressing hash table behind the `Mutable` effect. `HashMap[k, v]` is a linearly probed `Vec[Int]` index over dense key, value and hash `Vec`s, each in a `Ref` and written in place; the index doubles past a load of 3/4. 12 pub fns with short module-relative names (`hashmap.put`/`get`/`empty`/…, same convention as `map`/`set` — no `hashmap_*` aliases), but **signatures diverge from the issue's PURE shapes** — `put`/`remove` mutate in place and return `Unit`, every op carries `/ Mutable`. **Carrier redesign mid-lane:** the issue body specified a pure HAMT; it was implemented, benchmarked ~1.6–2.3× SLOWER than the AVL `Map` (a persistent trie pays alloc + rebuild per `put` and a list-indexed walk per `get` level), and replaced with the mutable table on the user's call. Iteration order unspecified but deterministic per operation sequence. Keys need `impl Hash` + `==` (primitives, and user sum types and records with `#[derive(Eq, Hash)]`). `m[key]` read sugar dispatches to `hashmap.get` (returns `Option[v]` / `Mutable`) via the typer's `synth_index` — the same one-arm mechanism `Map` uses; selfhost stays byte-identical (additive arm). No HashDoS mitigation in v1. Tests `tests/stdlib/hashmap_test.kai` (100K round-trip, iteration stability, in-place mutation) and fixture `examples/stdlib/hashmap_collision.kai` (every key on one probe run via a constant-hash sum-type key). Selfhost byte-identical (additive). |
| `collections/hashset` mutable hash set | shipped (PR #757, closes #375): `stdlib/collections/hashset.kai` — a **mutable** hash set, a thin wrapper over the sibling `HashMap[t, Unit]` (each member is a key whose stored value is the single `Unit` value `()`). `HashSet[t] = { inner: HashMap[t, Unit] }`; every op delegates to `collections.hashmap`, inheriting its performance, mutation model, and effect discipline wholesale — the O(1)-average set, sibling to `HashMap` exactly as the pure `Set` (AVL-backed since #936) is the sibling of the AVL `Map`. 12 pub fns with short module-relative names (`hashset.add`/`remove`/`contains`/`union`/…, same convention as `hashmap`/`set` — no `hashset_*` aliases): `empty`, `size`, `is_empty`, `contains`, `add`, `remove`, `to_list`, `from`, `union`, `intersection`, `difference`, `is_subset`. **Mutating, not persistent** — `add`/`remove` mutate in place and return `Unit`, every op carries `/ Mutable`; the set-algebra ops (`union`/`intersection`/`difference`) build and return a FRESH set, leaving both arguments untouched. **The issue #375 body is STALE:** it assumed a *persistent* HashMap and a `Hashable` protocol, neither of which shipped — HashMap landed mutable (the pure HAMT benchmarked ~2× slower than the AVL `Map`) and the hashing protocol is `Hash`, not `Hashable`. This module mirrors the as-shipped mutable HashMap accordingly (do not restore the issue's persistent signatures). Elements need `impl Hash` + `==`, as `HashMap` keys do. Iteration order unspecified. Tests `tests/stdlib/hashset_test.kai` (Int + String round-trip, 100K resize, in-place mutation, `from` dedup, union/intersection/difference/is_subset on small Int sets with known results, args-unchanged checks). Selfhost byte-identical (additive — pure stdlib, no compiler change); C + LLVM parity verified. |
| `collections/map` round-out + qualified migration + pipes | shipped (closes #613): `stdlib/collections/map.kai` rounds out the public surface with `update`, `fold`, `merge`, `filter`, `transform_values`; migrates the 11 flat-prefix exports (`map_put`, `map_get`, …) to qualified canonical form (`map.put`, `map.get`, …) per the m14 audit's Option E. Flat-prefix aliases retained as one-liners for the tongariki edition, scheduled to drop at the Orongo boundary. Adds `map`/`flat_map`/`filter` pair-shaped exports so `Map[k, v]` participates in the `|`/`||`/`|?` pipe convention introduced by #594. Selfhost byte-identical (only stage2 reference is the `"map_get"` callee string synthesised by the indexing-sugar lowering, kept resolvable through the alias). |
| collections pipe-participation coherence | shipped (PR #876): closes the asymmetry where `Map`/`Stream`/`[t]`/`Option`/`Result` rode the `|`/`||`/`|?` pipes but `Set`, `Stack`, `Queue`, `HashSet`, `HashMap` did not. All five now export the canonical `map`/`flat_map`/`filter`. Element shapes: `Set`/`Stack`/`Queue`/`HashSet` are element-shaped (`a`/`t`); `HashMap` is pair-shaped (`Pair[k, v]`), mirroring `Map`. `Set.map`/`HashSet.map` collapse output collisions; `Map.map`/`HashMap.map` collapse duplicate output keys (last wins). The mutable `HashSet`/`HashMap` combinators carry `/ Mutable` (they read the table). `flat_map` is written with its own row-threading loop rather than delegating to the pure `list.flat_map`, so `f`'s effect row survives. Fixtures: `examples/pipes/collections/{set,stack,queue,hashset,hashmap,map}_pipes.kai`, wired into the new `test-pipes-collections` tier (compiled with `--edition hanga-roa` to engage non-List head dispatch). Selfhost byte-identical (additive — pure stdlib, no compiler change). |
| `net/url` RFC 3986 module | shipped via PR #3155: `stdlib/net/url.kai` (`Url`, `parse`, `to_string`, `resolve`, `percent_encode`, `percent_decode`, `query_pairs`, `query_string`), contract tests in `tests/stdlib/url_test.kai` (RFC 3986 §5.4 vectors). `net.http` keeps its own lenient `parse_url`. |
| `net/http` automatic redirect following  | shipped (closes #357): `stdlib/net/http.kai` gains `RedirectPolicy` (3 fields: `max_redirects`, `follow_3xx`, `rewrite_post_to_get_on_303`; the no-op `preserve_method_307_308` was removed in PR #3155), `default_redirect_policy`, `http_follow`, plus 4 convenience wrappers (`http_get_follow`, `http_post_follow`, `http_put_follow`, `http_delete_follow`). RFC 9110 §15.4 method-rewrite rules baked in; bare `http_request` and the existing `http_get`/`http_post`/`http_put`/`http_delete` keep their single-call semantics (no breaking change). Cross-origin redirects strip Authorization, Proxy-Authorization, Cookie and Cookie2 case-insensitively; same-origin hops preserve them, and stripped credentials never return on later hops. Host overrides are removed on every hop. Cookie persistence remains deferred. Selfhost byte-identical. |
| m14 follow-up — 21 modules qualified-call surface | shipped (closes #614): pins the canonical user-facing surface for the 21 stdlib modules outside `stdlib/core/*` (`fs/file`, `spawn`, `log`, `math/int`, `math/real`, `decimal`, `money`, `fx`, `array`, `collections/{set,queue,stack}`, `path`, `encoding/{base64,hex,toml}`, `uuid`, `regexp`, `random_secure`, `net/http`, `protocols`). Each module exposes its qualified form (`file.read`, `spawn.spawn`, `int.min`, `decimal.zero`, `queue.push`, `regexp.compile`, …) via the qualified-call resolver's prefix fallback (`me_lookup_export` in stage2/compiler.kai) plus, for `regexp`, a second prefix table (`module_legacy_prefix_alt`) so both `regexp.match` (→ `regex_match`) and `regexp.parse_pattern` (→ `rx_parse_pattern`) resolve. `queue` / `stack` / `random_secure` join the existing `char` / `regexp` / `decimal` entries in `module_legacy_prefix`. Definitions stay flat-prefix; lane retro `docs/lane-experience-issue-614-m14-followup.md` documents the departure from issue #614's stated Option E (kaikai has no top-level pub fn overloading; renames collide with sibling modules and shadow user-defined fns). Where bare canonical names are safe (no shadow, no top-level clash), the lane added both forms — `file.read/write/append`, `spawn.spawn/await/select/cancel/yield/set_trap_exit`, `log.debug/info/warn/error`, `real.trunc/floor/ceil/round_half_even`, `decimal.from_int/from_parts`. Selfhost byte-identical. **Superseded 2026-05-17:** the canonical-only migration renamed all definitions to bare canonical names and removed the legacy-prefix fallback entirely (#769) — current mechanism in `docs/stdlib-layout.md` §Qualified surface. |
| TTY detection (`effects.kai`)            | shipped (closes #1590): `is_tty() : Bool` op on `Stdout` / `Stderr` / `Stdin`, bridging to `isatty(3)` on fd 1/2/0 via default handlers `kai_default_{stdout,stderr,stdin}_is_tty` (stage2/runtime.h + LLVM forwarders in runtime_llvm.c). The ANSI-colour gate; pairs with the `NO_COLOR` user override already served by `Env.get`. Fixture `examples/effects/isatty_pipe_false.kai` (false under pipe on all three fds, both backends); the true half runs under a pseudo-TTY in `test-issue-1590-isatty` where util-linux `script` is available (Linux CI) |
| `net/udp` datagram UDP                   | shipped (closes #354): `NetUdp` effect (`stdlib/net/udp.kai`) — `bind`/`send`/`recv`/`close` over POSIX `SOCK_DGRAM` — plus companion types `UdpSocket` / `SocketAddr` and the `stdlib/net/udp.kai` module (`local_port`, `bind`, `send`, `recv`, `close`, `addr`). Runtime default handlers `kai_default_netudp_*` in `stage0/runtime.h` + `stage2/runtime.h`, LLVM forwarders in `runtime_llvm.c`. v1: IPv4 only, blocking (no reactor — m8.x lifts NetTcp + NetUdp together), `[Byte]`→`[Int]`, `recv` returns `Pair[SocketAddr, [Int]]`. No `with_udp` (the default handler is the install path; a kaikai-bodied installer needs `$extern_handler` outside `default {}`, which is Stage C of #533). The `Net = NetTcp + NetUdp + NetDns` alias still waits on `net/dns` (#352). Selfhost byte-identical (C + LLVM). |
| `net/tcp` buffer ops                   | shipped: `NetTcp.send_bytes` / `recv_bytes` / `recv_bytes_timeout` move `Array[Byte]` with one allocation per read, beside the unchanged `[Int]` ops; `net/http` request and response bodies ride them. Handlers `kai_default_nettcp_{send_bytes,recv_bytes,recv_bytes_timeout}` in `stage2/runtime/net_handlers.h`, native forwarders in `runtime_llvm.c`. |
| `net/unix` Unix-domain sockets          | shipped via PR #2197 (closes #2186): `NetUnix` effect in `stdlib/net/unix.kai` — `listen(path, mode)` / `connect(path)` / `accept` / `send` / `recv` / `recv_timeout` / `peer_uid` / `close` / `close_listener`, plus `listen` and `OWNER_ONLY` (`0600`). The socket file is created already carrying `mode` (bound in a private `0700` directory, then `link(2)`ed into place — no umask, no follow-up `chmod`); `peer_uid` reads `SO_PEERCRED` (Linux) / `LOCAL_PEERCRED` (macOS); `listen` replaces a stale socket and refuses a live one or a non-socket; `close_listener` unlinks only the node it created. Runtime handlers `kai_default_netunix_{listen,connect,peer_uid,close_listener}` in `stage2/runtime.h` + native forwarders in `runtime_llvm.c`; the fd-level ops reuse the `NetTcp` handlers, so they park the fiber. No compiler change. PR #3617 (closes #3610) adds `send_bytes` / `recv_bytes` / `recv_bytes_timeout` over `Array[Byte]`, bound to the same `NetTcp` handlers. |

| `date` civil calendar (top-level)        | shipped via PR #770 (closes #767): `stdlib/date.kai` — pure proleptic-Gregorian `Date { year, month, day }`, timezone-naive. Validating `make` returns `Option[Date]`; `from_epoch_days`/`to_epoch_days` use Hinnant's era-based civil algorithms (epoch day 0 = 1970-01-01; negative days reach pre-1970, exact over the full proleptic range); `is_leap_year`, `days_in_month`, `day_of_week` (ISO 1 = Mon … 7 = Sun), `day_of_year`; `add_days`/`diff_days`/`add_months` (end-of-month clamping, deliberately non-reversible); `eq`/`cmp`/`lt`; ISO-8601 `to_string` + strict `parse` (`YYYY-MM-DD`, years 0000–9999); bridge `from_walltime(t)` (UTC interpretation, documented not configurable) and `today() / Clock` — the only effectful fn. v1 excludes tzdata/DST, civil time-of-day, locales, ISO week dates, non-Gregorian calendars. Fixtures `examples/stdlib/date_{basic,iso,epoch}.kai` with `.out.expected` goldens (incl. negative epoch days, 1900/2000/2024 leap rules, clamping matrix, parse-rejection matrix, ±800k-day round-trip sweep) |
| `fs` metadata, cwd and temp dir; RFC 3339 | shipped via PR #3162: `fs.file.metadata(path) : Result[FileMetadata, String]` (`file_metadata` core builtin), `fs.dir.current()` (`getcwd`), `fs.dir.temp_dir()` (`$TMPDIR`, else `/tmp`); `rfc3339.format` / `rfc3339.parse` (`import date.rfc3339`) over `WallTime` (UTC `Z`, `±hh:mm` offsets, 1–9 fractional digits, errors name the byte offset). `fs.file.symlink_metadata` (lstat) and `is_symlink` in `FileMetadata`, `fs.dir.list_entries` (kind from `d_type`, lstat only for `DT_UNKNOWN`) and the pruning `fs.dir.walk_with` (returns `[Result[DirEntry, String]]`, reports each unreadable directory as an `Err`, never follows links, reports file symlinks by their own path) shipped via #3511. `fs.file.canonicalize` (`realpath(3)`) and the lexical `path.normalize` (`import fs.path`) shipped via #3530. Every fs `Err` is now `<path>: <strerror> (os error <errno>)`, including `file.read`, `open_read`, `open_write`, `read_bytes`, `write_bytes` and `dir.list_entries`, shipped via #3535. They live in `date/rfc3339`, not `time`, because `date` imports `time` and the calendar is `date`'s. |
| `string_builder` (top-level)             | shipped (closes #902): `stdlib/string_builder.kai` — an amortised text accumulator over a growable `Array[String]` of fragments. `append` / `append_char` ride `Mutable` (direct `array_set` into the builder's array); `build` joins the fragments in one pass (`string_concat_all`, single allocation) and is **pure** — reads never demand `Mutable`, so a caller that creates/appends/builds locally has `Mutable` masked at its boundary. O(total) build vs the O(n²) of a left-fold of `++`. 7 pub fns: `new`, `with_capacity`, `append`, `append_char`, `build`, `len`, `is_empty`. No runtime or compiler change (the bytes→string prim turned out unnecessary — `string_concat_all` already does the one-pass join). Fixtures `examples/effects/string_builder_{build_correct,masks_mutable,append_requires_mutable}.kai`. Surfaced a masking-pass soundness hole (#903) — an Array-only record forwarded to a `/ Mutable` callee drops `Mutable` despite observable mutation; out of lane, not relied on by this module |
| `decimal_big` + `rational` (top-level)   | shipped (closes #514 — numeric lane D): `stdlib/decimal_big.kai` is `Decimal` with a `BigInt` carrier (`{ raw: BigInt, scale: Int }`) — no ~38-digit Int128 ceiling, `add`/`sub`/`mul` total, `div` at an explicit truncating target scale. `stdlib/rational.kai` is exact `{ num: BigInt, den: BigInt }` kept canonical (positive denominator, sign in numerator, reduced by Euclidean `gcd` at every construction); `add`/`sub`/`mul`/`div`/`recip` stay reduced. `Show`/`Eq`/`Ord` for both (`*_proto`). Reuses lane B's BigInt API; pure stdlib, no runtime or compiler change. Fixtures `examples/numeric/{decimal_big_demo,rational_demo}.kai` (C + native parity). Closes the #514 numeric chain (A: fixed-width primitives, B: BigInt, C: Decimal-Int128, D: this) |

| `math/linalg` shape-indexed linear algebra | shipped (closes #1271): `stdlib/math/linalg.kai` — `Vec[Real]<n>` ops and `Matrix[t]<m, n>` over the `Dim` kind (`Int` value habitants, first-order equality on the HM core). Positional multi-habitant `<m, n>` slots, list-literal formation with compile-time length checking, shape rules in operation signatures (`of`, `rows`, `cols`, `at`, `dot`, `matmul`, `matvec`, `transpose`). The index is erased at runtime; the fixed-width inline representation for `Vec[t]<n>` (no heap, no bounds check on static access) is the codegen follow-up. Fixtures `examples/sugars/kinds_dim_*.kai` |
| fusion terminal combinators (`core/list` + `protocols`) | shipped (closes #1143): `list.map_sum` / `list.map_product` (`[a, b : Numeric]`, pure stage — a row variable on the stage parameter defeats monomorph's grounding of `b` and traps the ring's `zero()`/`one()`), `protocols.range_map_sum` / `range_map_product` / `range_step_map_sum` / `range_step_map_product` (ring loops over range heads), `protocols.range_length` / `range_step_length` (counting targets for the `length` terminal). Emitted by the pipe-fusion terminal rewrite for pure `xs \| stage \|> sum` / `product` / `length` chains; also callable directly. |
| name coherence (collections + core) | shipped (closes #1181): one canonical name per concept. Length splits by shape — `length` on the indexable/ordered types (`list`, `string`, `vec`, `string_builder`), `size` on the cardinality-of-ADT types (`map`, `set`, `hashmap`, `hashset`, `queue`, `stack`); `list.count(p)` (count-if) and `stream.count` (lazy drain) are distinct ops, untouched. Left fold is `foldl` everywhere (`stream.fold` / `map.fold` → `foldl`); `string_builder.len` → `length`. The old spellings stay as deprecated one-liner aliases through the tongariki edition and `kai migrate` rewrites call sites (rules in `compiler/migrate_rules.kai`), scheduled to drop at the Orongo pin. `reduce` (list-builtin sibling of `map`/`filter`/`each`) is a distinct layer and stays. |
| `ffi` userdata for exported fns | shipped: `stdlib/ffi.kai` — `Userdata[t]` (an `extern "C" opaque`, `void *` to C), `retain_userdata[t](v) : Userdata[t] / Ffi` parks a private copy of a value, `take_userdata[t](u) : t / Ffi` reads a fresh copy, `release_userdata[t](u) / Ffi` frees it; a take or release of a released handle traps. The three are `extern "kai"` builtins, so `ffi` joins the core modules and `seq` in the set that may declare them. Fixtures `examples/ffi/export_userdata.kai`, `examples/ffi_userdata/`; gates `test-ffi-export`, `test-ffi-export-native`, `test-ffi-userdata-traps`, `test-ffi-userdata-traps-native`. |
| `ffi` borrowed buffers | shipped (#3602): `stdlib/ffi.kai` — `CBuffer` (an `extern "C" opaque`) and `copy_bytes(b, len) : Vec[Byte] / Ffi`, which traps on a negative length or a `NULL` buffer. Fixtures `examples/ffi_memory/`; gates `test-ffi-memory`, `test-ffi-memory-native`. |
| `seq` lazy sequences | shipped via PR #2726: `stdlib/seq.kai` — `Seq[t]`, a pure lazy list over a runtime cell (`KAI_SEQ`) that is evaluated at most once and overwritten in place when shared; `SeqStep[t] = SeqEnd \| SeqCons(t, Seq[t])`; `defer` / `force` declared with `extern "kai"`, `delay`; sources `from` / `from_step` / `range`; pipe-canonical `map` / `flat_map` / `filter` with pure-only functions, `take` / `take_while` / `drop`; sinks `nth` (panics past the end), `to_list`, `each`, `foldl`. A `Seq` is rejected at a fiber boundary. A `const` whose type holds a `Seq` is evaluated once per fiber and kept until the fiber ends, so it may be defined through itself (PR #2731; fixtures `examples/perceus/seq_const_*.kai`). The `lazy [...]` literal and the list patterns on a `Seq` (PR #2727; fixtures `examples/stdlib/seq_lazy_*.kai`), over `Int` and `Char` ranges (PR #2745). A `filter` stage is a runtime cell: stacked stages nobody else holds merge into one, read in a loop (PR #2756; fixture `examples/perceus/seq_filter_stages.kai`). A chain of stages deeper than a fiber's stack is read over further stack segments (PR #2758, PR #2764; fixture `examples/perceus/seq_deep_in_fiber.kai`). Fixtures `examples/perceus/seq_*.kai`, `examples/negative/effects/seq_*.kai`, `stage2/tests/seq_cell_test.c`; gates `test-seq`, `test-seq-native`, `test-seq-asan`. Closes #2680. |
| `gen` pull generators | shipped via PR #2627: `stdlib/gen.kai` — `Yield[t]` effect, `Gen[t, e] = Done \| Next(t, Cont[Unit, Gen[t, e], e])`, `generate` (a handle that keeps `resume`; the producer runs on a stack segment), pipe-canonical `map` / `flat_map` / `filter`, `zip_with`, `take_until`, `each_indexed`, `reduce : Option[t]`. Built only from what a user module can write: the same program written from scratch is the *Build your own generator* walkthrough in `kai info effects`. Effectful producers and stages (row `e`, served by the handlers where the generator is stepped) via PR #2633; a dropped `Gen` discontinues its producer, running its `finally` where dropped. Fixtures `examples/segments/{build_your_own_generator,gen_pipeline,gen_finally_on_drop,gen_file_lines_logged,gen_resume_current_handler,gen_notes_become_elements}.kai` |
| canonical `each` on the strict collections | shipped via PR #2835: `gen`, `collections/{vec,map,set,hashmap,hashset,stack,queue}` export `each(xs, f: (a) -> Unit / e) : Unit / e`, joining `seq` and `stream`. It visits the elements in the order the type's `map` does (`Map`/`HashMap` elements are `Pair[k, v]`) and lets `f`'s effects flow out; the mutable `HashMap`/`HashSet` carry `/ Mutable + e`. Each is a direct walk of the carrier, except `Set`, whose insertion order exists only as a sort of the sequence numbers. Fixture `examples/stdlib/collections_each.kai` |
| `core/list` sort in a `Vec`, `vec.sort` / `vec.sort_by` | shipped (PR #3880): `list.sort` / `list.sort_by` copy the list once into a `Vec`, run a stable bottom-up merge sort with one scratch buffer and rebuild the list; `vec.sort` / `vec.sort_by` sort in place when the vec is uniquely owned. Tests `tests/stdlib/list_test.kai`, `tests/stdlib/vec_sort_test.kai`, fixture `examples/perceus/sort_flat_buffer.kai`. |
| `Map` / `Set` / `HashMap` on flat storage | shipped (PR #3901): `Map` (and `Set` over it) is a persistent B+ tree with `Vec` nodes written in place when uniquely owned; `HashMap` is open addressing over dense `Vec`s. Tests `tests/stdlib/map_tree_test.kai`, `tests/stdlib/hashmap_test.kai`, fixtures `examples/perceus/map_unique_in_place.kai`, `examples/perceus/hashmap_unique_in_place.kai`. |

What's still open (planned-but-not-shipped):

| Module                          | Issue   | Notes                                                                                            |
|---------------------------------|---------|--------------------------------------------------------------------------------------------------|
| `net/http` server-side primitives | #605  | minimal `#[unstable]` helpers (`http_parse_request`, `http_serialize_response`, `http_status_reason`, `http_read_request`) shipped in `stdlib/net/http.kai`. A full server framework (router, middleware, graceful shutdown) remains a `manutara` concern. |

(`net/udp` shipped via #354 and `net/dns` via #352 — both moved out of
this open list into *Current inventory*. The `Net` alias follow-up is
the only net-surface item left.)

## Tier plan

Three tiers, ordered by impact on the next two product layers
(`ahu`, `manutara`) and parallelism with the **Hanga Roa**
milestone (m11 diagnostics + lsp + reuse-in-place — see
`docs/roadmap.md` §`Hanga Roa`; REPL removed permanently per
#406 and `docs/decisions/repl-removal-2026-05-09.md`).

### Tier S1 — blocks `ahu` / `manutara`, runs parallel with Hanga Roa start

Four modules. Each is an independent code path; they can land in
parallel with each other and with Hanga Roa's compiler-side work.

1. **`fs/`** — file + directory operations on top of `File`.
   - Surface: `fs.file.read`, `fs.file.write`,
     `fs.file.append`, `fs.file.exists`, `fs.file.delete`,
     `fs.file.rename`, `fs.file.metadata`; `fs.dir.list_dir`,
     `fs.dir.create_dir`, `fs.dir.remove_dir`, `fs.dir.walk`;
     `fs.path.*` (re-export of existing `path.kai` helpers).
   - Why now: ahu's default supervisor logs to disk; manutara
     serves static files; both need `fs.file` immediately.
   - Dependency: `File` effect already declared in `effects.kai`.
   - Acceptance: `examples/stdlib/fs_basic.kai` round-trips a
     write → read → delete cycle under tier1.

2. **`os/`** — env / process / args on top of `Env` + `Process`.
   - Surface: `os.env.get/set/unset/all`,
     `os.args.argv/program_name`,
     `os.process.start/wait/wait_or_kill/start_piped/pipe_to/pipe_from/signal/kill`,
     top-level `os.exit(code)`.
   - Why now: ahu's config loader pulls from env vars (OTP
     analogue of `:application.get_env/2`); manutara reads
     `PORT`, `DATABASE_URL`, etc. on startup.
   - Dependency: `Env` and `Process` effects already in
     `effects-stdlib.md` (Doc B); confirm runtime ops exist in
     `stage0/runtime.h`.
   - Acceptance: `examples/stdlib/os_basic.kai` reads `$HOME`,
     spawns `/bin/echo hello`, asserts on stdout.

3. **`net.http`** (client only) — HTTP/1.1 over existing
   `NetTcp`.
   - Surface: `net.http.get/post/put/delete/request`, request
     builder (headers, body, timeout via `Cancel`), response
     decoder (status, headers, body bytes / text).
   - Out of scope: server-side HTTP — that lives **inside
     manutara**, not stdlib. Decision pinned in Layout §`net`.
   - Why now: any non-trivial ahu/manutara service makes
     outbound HTTP calls (auth providers, webhooks, downstream
     APIs).
   - Dependency: `NetTcp` shipped (v1 limitations: IPv4 only,
     blocking ops). `net.dns` shipped (issue #352) — `net.http`
     still uses `NetTcp.connect`'s implicit `getaddrinfo` path;
     splitting resolve→connect onto `NetDns` is the #352 follow-up.
   - Acceptance: `examples/stdlib/http_client_basic.kai`
     issues a GET against an in-test localhost server (spawned
     via `nc -l` or a small kaikai listener) and asserts on the
     response body.

4. **`time` Clock default handler** — bridges `Clock` ops to
   the OS.
   - Surface: no new public API. Implements the *default
     handler* behind the existing `time.now / monotonic / sleep
     / deadline_in` wrappers, so calling them no longer needs
     a user-installed handler.
   - Mechanism: `clock_gettime(CLOCK_REALTIME)` for
     `wall_now`, `clock_gettime(CLOCK_MONOTONIC)` for
     `monotonic_now`, `nanosleep` for `sleep_ns` (cooperative
     once m8.x ships; spin-yield until then).
   - Why now: ahu timers, manutara request deadlines, and any
     `Cancel`-aware loop need `Clock` to "just work" without
     ceremony.
   - Dependency: `Ffi` capability for the syscalls; runtime
     side already has the C wrappers (verify
     `kai_default_clock_*` in `stage0/runtime.h`).
   - Acceptance: `examples/stdlib/time_clock_default.kai` calls
     `time.now()` and `time.sleep(millis(10))` without
     installing a handler; asserts elapsed monotonic ≥ 10 ms.

### Tier S2 — parallel with Hanga Roa middle/end

Three modules. Independent code paths; not on `ahu`/`manutara`'s
critical path but needed for production-quality services.

5. **`crypto/hash` + `crypto/mac`** — sha256, sha512, blake3,
   hmac_sha256, hmac_sha512.
   - Why: auth tokens, session signing, content addressing.
   - Acceptance: `examples/stdlib/crypto_hash_basic.kai`
     covers a known SHA-256 test vector and an HMAC vector
     from RFC 4231.

6. **`random_secure`** — separate `SecureRandom` effect, NOT
   unified with `Random` (deliberate — see Layout §`random`).
   - Why: token generation, password reset URLs.
   - Mechanism: `getrandom(2)` on Linux, `arc4random_buf` on
     macOS, both via `Ffi`.

7. **`log` (stdlib minimal)** — Q2 (b) lands here.
   - Surface: `log.debug/info/warn/error(msg: String)`. Single
     `Log` effect with a default handler that writes to stderr
     prefixed with level + timestamp. No structured fields, no
     redaction, no rotation — that surface is `ahu.log`'s job.
   - Why: any script that wants better than `eprintln` should
     be able to grab `log.info("…")` without pulling in ahu.
   - Acceptance: `examples/stdlib/log_basic.kai` emits four
     levels, golden checks the stderr format.

### Tier S3 — post-Orongo

Defer until after the Orongo edition is cut. Each is significant
design surface on its own.

- ~~`net/udp` — `NetUdp` effect; `bind`, `send`, `recv`.~~
  **Shipped early via #354** — pulled forward out of S3 because the
  `Net` alias was undefinable until UDP landed (see *Current
  inventory*). v1 is blocking + IPv4-only; the reactor + IPv6 are the
  remaining S3-era follow-ups.
- ~~`net/dns`~~ — shipped pre-1.0 (issue #352): `NetDns` effect
  (`resolve` / `resolve_first` / `with_dns`). The libc
  `getaddrinfo` shim inside `net.http` still stands; migrating
  `net.http` to split resolve→connect onto `NetDns` is the
  remaining #352 follow-up.
- `net/http2`, `net/http3` — over the same `NetTcp` (and
  `NetUdp` for QUIC). API shaped in S1 to avoid H1-specific
  types leaking into the public surface.
- `crypto/blake3`, `crypto/aead` — symmetric ciphers (XChaCha20-Poly1305
  is the preferred default), key management.
- `database/sql` — Go-style abstract interface, drivers
  external. Big design surface; reassess after ahu lands.
- `concurrent/parallel` — bounded data-parallel `map`/`reduce`
  over a `Spawn`-based worker pool. Distinct from `concurrent.nursery`
  (which is *structured*, not *parallel*).

## Sequencing relative to Hanga Roa

```
                  Hanga Roa milestone
                  ┌──────────────────────────────────┐
  ──── 0.37.0 ───►│ m11 │ kai lsp ✓ │ reuse-IP ✓   │──► Orongo
                  └──────────────────────────────────┘
                          │              │
        Tier S1 ──────────┘              │
        (fs, os, net.http,               │
         Clock handler)                  │
                                         │
        Tier S2 ─────────────────────────┘
        (crypto/hash+mac, random_secure, log)

        Tier S3 ───────────────────────────────────► (post-Orongo)
        (net/udp, net/dns, http2/3, crypto/aead, sql, parallel)
```

`kai lsp` ✓ shipped v0.75.0 → v0.79.0 (issue #447). REPL is not
on the diagram: removed permanently per #406. `reuse-in-place` ✓
shipped (issue #210 closed 2026-05-06; #118 + #209 extended to
linearly-unique spines).

S1 starts immediately (parallel lanes spawned 2026-05-02). S2
opens once S1 is in CI. S3 stays gated behind Orongo — no agent
should pick up an S3 item without an explicit go.

## Discipline reminders for stdlib lanes

The standard kaikai lane discipline applies (see CLAUDE.md
"Testing discipline"), with three stdlib-specific notes:

- **Effect already declared, helpers added.** Most S1 / S2
  modules wrap an effect that *already exists* in
  `effects.kai`. Don't redeclare it; import and add the public
  wrappers + a default handler.
- **Tests under `tests/stdlib/`.** Every new module ships a
  `<module>_test.kai` whose `test` blocks exercise the public
  surface; `make test-stdlib-values` (part of `make tier1`)
  finds the file by its name. Add a golden program under
  `examples/stdlib/` only for the cases of
  `docs/testing-tiers.md` §*Stdlib tests*. The tests must FAIL
  before the module lands.
- **Selfhost contract.** New stdlib modules must not break
  selfhost on either C or LLVM backends. If selfhost goes
  red, the fix shape is wrong.

## Where pending stdlib work lives

GitHub Issues, labelled `stdlib`. The retired tracking docs
(`m5x-followup.md`, `unboxing-phase2-followup.md`, etc.) are
gone per PR #99; this roadmap is the *single* place that lists
the planned modules and their order. Anything else is either
already built (see Layout) or open as an issue.
