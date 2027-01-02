# JSON `#[derive(Json)]` — typed struct binding

**Status:** accepted and shipped. `#[derive(Json)]` generates the typed
binding between a record type and the JSON DOM — the Go-struct-tags side
of JSON, which kaikai previously lacked.

## What exists today

`stdlib/encoding/json.kai` is the **dynamic DOM** — Go's
`map[string]interface{}` side (`JsonValue` itself is declared in
`encoding/json_bind.kai`):

```text
pub type JsonValue = JNull | JBool(Bool) | JNum(Int) | JReal(Real)
                   | JStr(String) | JArr([JsonValue]) | JObj([Pair[String, JsonValue]])
pub fn json_decode(s: String) : Option[JsonValue]
pub fn json_encode(v: JsonValue) : String
# navigators: get(v, key), at(v, i) → JsonValue; as_string / as_int / as_real / as_bool → Option
```

`#[derive(Json)]` is the **typed** side over that same tree. Binding a
`JsonValue` to a domain type used to be a hand-written walk:

```kaikai
import encoding.json
import encoding.json_bind.{JsonValue}

type Person = { name: String, age: Int, active: Bool }

fn person_of(v: JsonValue) : Option[Person] = {
  let name   = (json.get(v, "name") || (x) => json.as_string(x))!     # one such line per field
  let age    = (json.get(v, "age") || (x) => json.as_int(x))!
  let active = (json.get(v, "active") || (x) => json.as_bool(x))!
  Some(Person { name: name, age: age, active: active })
}

fn main() : Unit / Stdout = match json.json_decode("{\"name\":\"ana\",\"age\":3,\"active\":true}") {
  Some(v) -> match person_of(v) {
    Some(p) -> Stdout.print(p.name)
    None    -> Stdout.print("missing or invalid field")   # but which one?
  }
  None -> Stdout.print("bad json")
}
```

That walk is what the derive now generates:

```kaikai
import encoding.json.{json_decode, json_encode}
import encoding.json_bind

#[derive(Json)]
type Person = { name: String, age: Int, active: Bool }

fn main() : Unit / Stdout = {
  let src = "{\"name\":\"ana\",\"age\":3,\"active\":true}"
  match json_decode(src) {
    None -> Stdout.print("bad json")
    Some(doc) -> match person_of_json(doc, "") {     # Result[Person, JsonError]
      Ok(p)  -> Stdout.print(json_encode(to_json(p)))
      Err(e) -> Stdout.print(json_error_show(e))
    }
  }
}
```

`JsonValue` and `JsonError` live in `stdlib/encoding/json_bind.kai`
alongside the runtime the derive lowers onto; only `protocol Json` sits
in `stdlib/protocols.kai`, where the compiler pins its protocol id. A
program that derives `Json` imports `encoding.json_bind`.

The types deliberately stay out of the auto-loaded core: the C emitter
eager-seeds every user nullary constructor as an immortal singleton in
each binary's `main` (the direct-tag enum slot store needs it — a slot
read can precede any construction), so `JNull` in the core would offset
the RC trace baseline of every program that never touches JSON. A
protocol may name types it does not declare, so the core still compiles.
`encoding/json.kai` imports `json_bind`, so one `import encoding.json`
brings the DOM, the codec, and the derive runtime into scope together.

## Shape

```kaikai-fragment
import encoding.json_bind

protocol Json {
  to_json(self: Self) : JsonValue
  of_json(v: JsonValue, path: String) : Result[Self, JsonError]
}
```

`of_json` takes the path of the node it is decoding so a nested failure
can name its position. Single dispatch selects on the first argument,
which for a decode is the DOM node, so the derive also emits a
`<lower(T)>_of_json(v, path)` shim as the user-facing entry point — the
same trick BinSerialize and Layout use for `from_bytes`.

A derived decode does not grow `path` with depth. A nested record is
decoded under a one-byte placeholder (`json_path_child`), and only a
failure swaps that placeholder for the field's path (`json_nested_result`),
so a success builds no path and a document nested `d` levels deep decodes
in memory linear in `d`. The failing path text is the one a fully threaded
path would give. An `of_json` that only appends to `path` is unaffected;
one that prints or branches on it sees the placeholder.

## The four binding policies

Binding JSON to a type forces four choices that are not mechanical.
These are decided once, in the derive, and are not per-type
configurable.

### 1. Field naming — verbatim

The kaikai field name goes to the wire exactly as written. There is no
automatic `snake_case` → `camelCase` conversion: a silent renaming rule
is a rule the reader of the type declaration cannot see, and the wire
format is not the place for a convention the compiler invents. What the
type says is what the document says.

A per-field `#[json(rename = "...")]` attribute overrides the wire name
when a document's names cannot be spelled as kaikai identifiers or are
fixed by an external spec; see *Field overrides* below.

### 2. Null and missing — `Option` accepts both, everything else is required

An `Option[t]` field accepts an explicit JSON `null` **and** a missing
key, both decoding to `None`. Any other field is required: a missing key
is a deserialization error, not a zero value. This is the serde/Go
model — `Option` is genuinely optional and everything else is not, so
the type declaration alone tells the reader which fields a document must
carry.

A field whose key is present but carries the wrong shape is an error
even under `Option`: `null` means absent, `7` does not mean absent.

### 3. Failure shape — `Result[t, JsonError]`, located

Decoding returns `Result[t, JsonError]`, where `JsonError` carries the
JSON path to the offending node:

```kaikai-fragment
pub type JsonError = { path: String, expected: String, found: String }
```

A failure three levels into a document reports `address.boxes[2].zip:
expected String, got Number` rather than one flat message about the
whole payload. That location is the point: a plain `String` error is
much less useful for nested documents, which is exactly where a typed
binding earns its keep. A record decode checks that its node is an
object *before* reading keys, so a wrong node reports as itself
(`address: expected Object, got Array`) rather than as every field
going missing at once.

### 4. Unknown fields — ignored

Keys the type does not declare are skipped, not rejected. This is
tolerant to schema evolution: a producer may add a field without
breaking every existing reader, which is serde-without-`deny_unknown_fields`
and Go's `encoding/json` default. Strict rejection is the rarer need and
would be an opt-in, not the default.

## Field overrides — `#[json(rename/default/skip)]`

Three per-field attributes layer on top of the four base policies without
changing them. They are compiler-checked structured attributes, not Go's
reflection-read magic strings: a `#[jsom(...)]` typo, an unknown key, or a
`#[json]` on a shape it cannot serve is a compile error, so an override
that silently misses the wire is impossible.

```kaikai
import encoding.json.{json_encode}
import encoding.json_bind

#[derive(Json)]
type Config = {
  #[json(rename = "user-name")] host: String,
  #[json(default = 30)]         retries: Int,
  #[json(skip)] #[json(default = [])] cache: [Int],
}

fn main() : Unit / Stdout = {
  let c = Config { host: "h", retries: 5, cache: [1, 2, 3] }
  Stdout.print(json_encode(to_json(c)))       # {"user-name":"h","retries":5}
}
```

- **`rename = "wire"`** — the field encodes and decodes under `"wire"`
  instead of its kaikai identifier. This is what binds a document whose
  keys are not spellable as kaikai identifiers, or whose casing an
  external spec fixes. Verbatim naming stays the default when no rename
  is given.
- **`default = <expr>`** — a missing key takes `<expr>` instead of
  erroring. This is the sole opt-out from the required-field policy: only
  a field carrying `default` may be absent without error; every other
  non-`Option` field still errors when its key is missing. The
  expression is inlined into the generated decoder, so the typer checks
  it like any other code.
- **`skip`** — the field is never written to the wire, and on decode has
  no value to read back, so it *requires* either a `default` or an
  `Option` type; a bare `skip` on a required field is a compile error at
  the derive, since decode cannot invent a value.

Each `#[json(...)]` carries one override; a field needing two (a skipped
field with a default) writes two attributes. `kai fmt` round-trips them.

## Sum types — adjacently tagged

`#[derive(Json)]` binds a sum type under a fixed **adjacently-tagged**
envelope:

```json
{"tag": "<VariantName>", "value": <payload>}
```

A variant whose payloads are all named encodes them as an object keyed by
name: `Rect(w: Real, h: Real)` → `"value": {"w": 3.0, "h": 4.0}`, and a
failure is located at `root.value.w`. Unnamed payloads mirror the arity:

- a nullary variant → `"value": null`;
- a single-payload variant `Circle(Real)` → `"value": 1.5`;
- a multi-payload variant `Rect(Real, Real)` → `"value": [w, h]`, the
  payload tuple as a JSON array.

Decode reads `tag`, routes to the variant, and decodes `value` against
that variant's payload shape. An unknown tag is a located `JsonError`
naming the accepted variants (`root.tag: expected one of …`); a
payload of the wrong shape locates at `root.value` (or `root.value[i]`
for a multi-payload element). The payload itself still follows the four
record policies above — verbatim field naming, `Option` = null-or-
missing, structured located failures, unknown fields ignored — so a
record nested in a variant and a sum nested in a record compose in both
directions.

The choice is **fixed, not selectable per type**, coherent with the
record policies. Adjacent tagging is the one convention that works
uniformly across every kaikai variant shape: internal tagging breaks on
`Circle(Real)` (the payload is not an object), external tagging and
untagged both degrade error reporting. `#[derive(Xml)]` is the same
shape and follows this resolution.

## Why derive and not a kind

JSON is derive-only and **never a kind**. Naming and null policy are
choices *about* a type rather than properties *of* one — unlike
`Layout`, where byte order genuinely must live in the type system
because two records with the same fields and different endianness are
different types. Two records with the same fields and different JSON
key-casing are the same type with different serializers. That
distinction is what keeps `Json` out of the kind system.

## Scope

- **In:** `#[derive(Json)]` over records and sum types, generating
  `to_json` and `of_json`; fields/payloads of type `String`, `Int`,
  `Real`, `Bool`, `[t]`, `Option[t]`, and nested records/sums that
  themselves derive `Json`; the `#[json(rename/default/skip)]` field
  overrides; the adjacently-tagged sum envelope.
- **Out:** per-type selectable tagging (the envelope is fixed);
  streaming decode; schema validation beyond structural shape.

## Rejections the derive reports

A field or variant payload with no JSON denotation is reported at the
derive site naming the field/variant, rather than surfacing later as a
missing `to_json` at the first call site:

- `Option[Option[t]]` — one JSON `null` cannot denote two absences;
- a generic head (`Result[Int, String]`) — the emitted decode calls a
  monomorphic shim a parameterised type has none of;
- any other type with no denotation in the DOM.

## References

- `stdlib/protocols.kai` §Json — the protocol.
- `stdlib/encoding/json_bind.kai` — `JsonValue`, `JsonError`, and the
  runtime the derive lowers onto.
- `stdlib/encoding/json.kai` — the dynamic DOM this builds on.
- `stage2/compiler/json_derive.kai` — the impl builder.
- `stage2/compiler/json_shape.kai` — field-shape classification and the
  `JsonField` reduction that carries the wire name, default, and skip.
- `examples/stdlib/json_derive_*.kai` — round-trip, sum round-trip
  (`json_derive_sum_roundtrip`), absence, error-path, and override
  (`json_derive_overrides`, `json_derive_jsom_typo`,
  `json_derive_skip_no_default`) fixtures.
