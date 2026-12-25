# Bugs: std

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. "First report" is what the reader wrote, "defence" what the agent told to refute it answered, "reproduction" what an independent agent ran.


## decimal.checked_mul(-1, Int128.MIN) returns Some(MIN) instead of None

- id P469-B4, high, reproduced
- `stdlib/decimal.kai:67`

**Impact.** Silent wrong result from the overflow-checked API: -MIN is reported as a successful MIN. It needs a raw value of exactly Int128.MIN, so it is a rare corner. The total `mul` uses the same helper, so it would return the wrapped value without panicking (read, not run). Only the native backend was run.

**Cause.** stdlib/decimal.kai checked_raw_mul checks r / x != y. With x = -1 and y = MIN, r wraps to MIN and MIN / -1 yields MIN == y, so the check passes. The comment above it claims this corner is caught.

**First report.** checked_raw_mul misses the overflow -1 * Int128.MIN.

checked_mul(from_int(-1), m), where m.raw is Int128.MIN (reachable as sub(neg(max), from_int(1))), returns Some with raw MIN instead of None.

Evidence: r = -1 * MIN wraps to MIN, and r / x with x = -1 is negation (core_ops_io.h:67), giving MIN == y, so the check passes.

**Defence (confirmed-by-running).** checked_mul(from_int(-1), MIN) returns Some(MIN), while the swapped order returns None. MIN is reachable through sub(neg(max), from_int(1)).

**Reproduction.**

```
import decimal. let k = decimal.from_int(10000000000000); let max = decimal.add(decimal.mul(decimal.add(decimal.mul(decimal.from_int(1701411834604), k), decimal.from_int(6923173168730)), k), decimal.from_int(3715884105727)); let min = decimal.sub(decimal.neg(max), decimal.from_int(1)). The three literals are Int128.MAX split in base 10^13, and the program printed max=170141183460469231731687303715884105727 and min=-170141183460469231731687303715884105728. Run with `kai run` (native backend). checked_mul(from_int(-1), min): expected None, actual Some -170141183460469231731687303715884105728. Control checked_mul(min, from_int(-1)): None (correct).
```


## toml.encode writes nested inline tables and arrays inside inline tables that toml.decode rejects

- id P472-B1, high, reproduced
- `stdlib/encoding/toml.kai:623`

**Impact.** A valid decoded document, once re-encoded (for example when rewriting a manifest or lockfile), can no longer be read by the same library.

**Cause.** toml_enc_table sends values to toml_enc_scalar, which inlines any TTbl recursively instead of emitting dotted [a.b.c] headers. toml_parse_inline_value refuses '[' and '{'. The encoder comment claims it round-trips the parser's subset.

**First report.** toml.encode writes tables nested two or more levels below a section, and arrays inside a sub-table, as inline tables that toml.decode rejects. A valid document does not survive a round trip.

decode("[a.b.c]\nx = 1\n") then encode gives `[a]\nb = { c = { x = 1 } }`, and decoding that fails with `line 2: key b: unsupported or malformed value`. `[a.b]\nk = [1]` gives `b = { k = [1] }`, rejected the same way.

Evidence: Reproduced with kai 0.210.2 (kai run of a scratch program). toml_enc_table sends values to toml_enc_scalar, which inlines any TTbl. toml_parse_inline_value (lines 547-553) refuses `[` and `{`.

**Defence (confirmed-by-running).** Ran on kai 0.210.2, whose toml.kai is identical to the clone's. decode then encode of [a.b.c] x = 1 and of [a.b] k = [1] gives output that decode_report rejects at line 2. The control [a.b] x = 1 round-trips. No guard exists: toml_enc_table inlines any TTbl and toml_parse_inline_value refuses [ and {. tools/kai-pkg rewrites kai.toml with toml.encode (main.kai:1219), so a manifest with such nesting could be written back unreadable. I did not run kai-pkg itself.

**Reproduction.**

```
`kai run` doing toml.decode_report, then toml.encode, then decode_report again. "[a.b.c]\nx = 1\n" encodes to `[a]\nb = { c = { x = 1 } }`, and re-decoding fails with line 2 key b: unsupported or malformed value, or a repeated key. "[a.b]\nk = [1]\n" encodes to `[a]\nb = { k = [1] }` and fails the same way. Expected: both re-decode. Control "[a.b]\nx = 1\n" re-decodes OK.
```


## net.http matches Content-Length, Transfer-Encoding and Location case-sensitively

- id P475-B1, high, reproduced
- `stdlib/net/http.kai:315`

**Impact.** Conforming peers that send lowercase header names get corrupted or truncated bodies and broken redirects, with no error for the body cases.

**Cause.** header_lookup compares h.name == name exactly. Its doc says it is case-sensitive, so the defect is the library using it on peer-supplied headers for framing and redirects, although HTTP field names are case-insensitive.

**First report.** header_lookup is case-sensitive and is used for framing (Content-Length, Transfer-Encoding) and for Location.

A response with `transfer-encoding: chunked` is returned still chunked. A request with `content-length: 10` makes http_request_ready return immediately with a partial or unframed body. A `location:` header makes follow return 'redirect missing Location header'.

Evidence: Lines 315-323, 334-337, 592-595 and 724 compare `h.name == name` exactly. HTTP header names are case-insensitive.

**Defence (confirmed-by-running).** A lowercase transfer-encoding: chunked response came back still chunked, and a request with lowercase content-length was accepted with a 2-byte body of 10. header_lookup is documented as case-sensitive, but using it for framing and Location is still wrong for HTTP.

**Reproduction.**

```
(1) http.parse_response of "HTTP/1.1 200 OK\r\ntransfer-encoding: chunked\r\n\r\n5\r\nhello\r\n0\r\n\r\n": expected body hello, actual the raw chunked text. (2) Response with `content-length: 5` and body helloEXTRA: expected hello, actual helloEXTRA. Canonical-case controls give hello. (3) Server using http.read_request; a peer sends `POST / HTTP/1.1\r\ncontent-length: 10\r\n\r\nabc`, then `defghij` 1 s later: expected body abcdefghij, actual Ok body=[abc]. With `Content-Length` it gives abcdefghij. (4) http.follow against a 302 with `location: /ok`: actual Err "redirect missing Location header at status 302".
```


## http client reads until peer close and ignores Content-Length, so it blocks on keep-alive servers

- id P475-B2, high, reproduced
- `stdlib/net/http.kai:408`

**Impact.** Against a server that keeps HTTP/1.1 connections open, each request stalls for the server's idle timeout, or indefinitely if it never closes. The Cancel effect cannot interrupt the blocking read.

**Cause.** http_recv_all_loop stops only on Err or an empty chunk, and no Connection: close is sent. The serialize_request doc admits draining to close, but the Response doc and module header say bodies are read by Content-Length, or until close only when it is absent. Chunk termination is likewise not used to stop reading (from reading the code; not run).

**First report.** The client always reads until peer close, ignoring Content-Length and chunk termination, and never sends Connection: close.

http.get against an HTTP/1.1 keep-alive server that sends Content-Length: 5 and keeps the socket open blocks until the server's idle timeout, or forever.

Evidence: http_recv_all_loop stops only on Err or an empty chunk (408-416). serialize_request documents that Connection: close is not emitted (228-230). The doc at 61-63 claims the body is read by Content-Length when set.

**Defence (confirmed-by-reading).** http_recv_all_loop stops only on Err or an empty chunk, uses recv_bytes with no timeout, and no Connection: close is sent. A keep-alive server that holds the socket open stalls the client. The Response doc claims Content-Length framing for the read. No server run.

**Reproduction.**

```
Local 127.0.0.1 Python server replies `HTTP/1.1 200 OK\r\nContent-Length: 5\r\n\r\nhello`. /close closes at once; /keep holds the socket 8 s. A kaikai program calls http.get on both, with output timestamped by the parent. Actual: close returns at 0.2 s, keep returns `200 hello` only at 8.2 s, when the server closed. Expected: keep returns right after the 5 bytes.
```


## decimal_big.parse accepts extra signs inside the digit fields

- id P469-B3, medium, reproduced
- `stdlib/decimal_big.kai:236`

**Impact.** Malformed input is accepted. "1.+5" silently becomes 1.05 because the '+' counts toward the scale. Valid input is not affected.

**Cause.** db_digits (stdlib/decimal_big.kai) delegates to bigint.from_string, which accepts a leading '+' or '-', and rejects only negative values. So '+' and '-0' pass, although its comment says an embedded sign is malformed.

**First report.** decimal_big.parse accepts extra signs inside the digit fields.

parse("1.+5") returns Some with value 1.05 (scale 2). parse("++5") returns Some(5) and parse("1.-0") returns Some(1.00).

Evidence: db_digits uses bigint.from_string, which accepts a leading '+' or '-' (stdlib/math/bigint.kai:335-339), and rejects only negative results. The header promises [+-]?digits[.digits]?.

**Defence (confirmed-by-running).** parse gives '1.+5' -> Some 1.05, '++5' -> Some 5 and '1.-0' -> Some 1.00. The comment at decimal_big.kai:229-230 says an embedded sign is malformed, so this breaks the stated contract.

**Reproduction.**

```
`kai run` calling decimal_big.parse and printing to_string. Actual: "1.+5" => Some 1.05; "++5" => Some 5; "-+5" => Some -5; "1.-0" => Some 1.00. Expected None for all four under the documented grammar [+-]?digits[.digits]?. Controls: "1.5" => Some 1.5; "+-5", "--5" and "1.-5" => None.
```


## json_encode emits invalid JSON (inf, -inf, nan) for non-finite reals

- id P469-B5, medium, reproduced
- `stdlib/encoding/json.kai:162`

**Impact.** The encoder silently produces a document that its own decoder and other RFC 8259 parsers reject. It only happens with non-finite values.

**Cause.** json_real_text (stdlib/encoding/json.kai) returns real_to_string's text unchanged when it contains 'n', which covers inf and nan. The module header says a JReal decodes back as a JReal.

**First report.** json_encode emits invalid JSON for non-finite reals.

json_encode(JReal(x)) with x infinite or NaN produces 'inf' or 'nan', which json_decode itself rejects.

Evidence: json_real_text returns the runtime text unchanged when it contains 'n' (line 164). kai_real_text writes non-finite values with %g. The header at lines 17-18 says a JReal decodes back as a JReal.

**Defence (confirmed-by-running).** json_encode(JReal(+inf)) prints 'inf' and JReal(inf - inf) prints 'nan'. Neither is valid JSON, and json_real_text has no guard.

**Reproduction.**

```
import encoding.json and encoding.json_bind.{JReal}. let inf = 1.0e308 * 10.0; print json.json_encode(JReal(x)) and feed it to json.json_decode, for x in inf, 0.0 - inf, inf - inf. Actual: `inf`, `-inf`, `nan`, each with json_decode = None. Expected valid JSON text (or an explicit failure). Control 1.5 decodes.
```


## URL #fragment is sent on the HTTP request line

- id P475-B4, medium, reproduced
- `stdlib/net/http.kai:151`

**Impact.** Invalid request target (RFC 7230 excludes fragments). Strict servers may answer 400 or 404, and fragment contents leak to the server.

**Cause.** http_build_url keeps everything after the authority as the path and the serializer writes u.path unchanged. tests/stdlib/http_wire_test.kai pins the fragment in parse_url's path, so that part is deliberate. No test seen pins it in serialized output (only the parse_url tests were inspected), so the fix belongs in the serializer.

**First report.** parse_url leaves the #fragment in the path, and the serializer puts it on the request line.

http.get("http://h/p#frag") sends `GET /p#frag HTTP/1.1`.

Evidence: http_authority_end/http_build_url keep everything after the authority as the path, and http_serialize_for writes u.path. tests/stdlib/http_wire_test.kai:25 and :258 pin the fragment inside the path.

**Defence (confirmed-by-running).** parse_url gives path /p#frag and http_serialize_for writes u.path to the request line (read). The test pins this as 'keeps the path verbatim', but a fragment must not go on the wire.

**Reproduction.**

```
http.serialize_request(http.Request { method: "GET", url: "http://h/p#frag", headers: [], body: "" }). Expected first line `GET /p HTTP/1.1`, actual `GET /p#frag HTTP/1.1`. An http.get of /p#frag against a local server also delivered b'/p#frag' as the request target.
```


## display_width/char_width return 1 for East Asian Wide emoji in the BMP (U+2705, U+26A1, U+2B50)

- id P478-B2, medium, reproduced
- `stdlib/text.kai:146`

**Impact.** Wrong column counts from a published stdlib API, so tables and TUI layout misalign. The module doc promises width 2 for East Asian Wide and common emoji. The result is correct only when FE0F follows.

**Cause.** stdlib/text.kai is_wide has no ranges for the Wide codepoints in the 2300-2BFF blocks. is_text_pictograph treats those whole blocks as narrow by default. The tests pin only U+2764, which really is narrow.

**First report.** East Asian Wide emoji in the 2300-2BFF blocks are measured as width 1.

display_width("✅") returns 1 (U+2705); terminals draw 2 columns. The same applies to U+26A1 and U+2B50.

Evidence: is_wide has no range below 0x2E80 apart from Hangul Jamo, so these fall to 1 unless followed by FE0F. The module doc claims most emoji are 2 wide.

**Defence (confirmed-by-running).** display_width of U+2705, U+26A1 and U+2B50 each returns 1; all are East Asian Wide and drawn in 2 columns.

**Reproduction.**

```
w.kai:
import text
fn main() : Unit / Stdout {
  Stdout.print("#{text.display_width("\u{2705}")} #{text.display_width("\u{26A1}")} #{text.display_width("\u{2B50}")} #{text.display_width("\u{1F389}")}")
}
`kai run w.kai` -> expected `2 2 2 2`, actual `1 1 1 2`. Python unicodedata.east_asian_width gives 'W' for all three.
```


## decimal.parse panics on out-of-range input instead of returning None

- id P469-B1, medium, reproduced
- `stdlib/decimal.kai:366`

**Impact.** Untrusted text passed to a function that returns Option can abort the program.

**Cause.** dec_combine (stdlib/decimal.kai) calls pow10(scale) without bounding the scale and uses raw_or_panic on the multiply and add.

**First report.** decimal.parse panics on out-of-range input instead of returning None.

parse("170141183460469231731687303715884105727.5") panics with 'decimal.parse: Int128 overflow'. parse of "0." followed by 39 zeros panics in pow10 (scale above 38).

Evidence: dec_combine uses pow10(scale) and raw_or_panic (lines 370-372). The doc at lines 320-324 says None on malformed input, and the comment at 392-393 says an out-of-range literal is malformed.

**Defence (confirmed-by-running).** With installed kai 0.210.2, whose stdlib copy of this file is identical to the clone: parsing MAX followed by '.5' panics 'decimal.parse: Int128 overflow', and '0.' plus 39 zeros panics in pow10. The doc promises None on malformed input, and a parser panicking on untrusted text has no guard.

**Reproduction.**

```
import decimal
fn main() : Int / Stdout = {
  match decimal.parse("170141183460469231731687303715884105727.5") {
    Some(_) -> Stdout.print("Some")
    None -> Stdout.print("None")
  }
  0
}
Expected: None. Actual: "panic: decimal.parse: Int128 overflow", exit 1. With the input "0.000000000000000000000000000000000000000" (39 fraction zeros): "panic: decimal.pow10: scale exceeds Int128 range (max 38)", exit 1.
```


## checked_add and cmp panic while aligning scales (checked_sub and eq share the path)

- id P469-B2, medium, reproduced
- `stdlib/decimal.kai:186`

**Impact.** The checked API aborts in the case it exists to report, and comparing two valid decimals can crash.

**Cause.** checked_add, checked_sub, eq and cmp call dec_align, which calls dec_rescale, which uses raw_or_panic on the widening multiply.

**First report.** checked_add and checked_sub can panic while aligning scales, and eq and cmp can panic on valid decimals.

checked_add(from_int(10), Decimal { raw: 1, scale: 38 }) panics with 'decimal.rescale: Int128 overflow' instead of returning None. cmp of the same two values panics too.

Evidence: checked_add, checked_sub, eq and cmp call dec_align, which calls dec_rescale, which uses raw_or_panic (line 132). 10 * 10^38 exceeds Int128.

**Defence (confirmed-by-running).** checked_add(from_int(10), {raw: 1, scale: 38}) and cmp of the same values both panic 'decimal.rescale: Int128 overflow'. checked_sub and eq were confirmed by reading only; they go through the same dec_align.

**Reproduction.**

```
import decimal
fn main() : Int / Stdout = {
  let a = decimal.from_int(10)
  match decimal.parse("0.00000000000000000000000000000000000001") {
    None -> Stdout.print("None")
    Some(b) -> {
      match decimal.checked_add(a, b) {
        Some(_) -> Stdout.print("Some")
        None -> Stdout.print("None")
      }
    }
  }
  0
}
Expected: None. Actual: "panic: decimal.rescale: Int128 overflow", exit 1. Adding Stdout.print("cmp=#{decimal.cmp(a, b)}") before the match panics the same way; expected 1. checked_sub and eq were not run; they are confirmed by reading.
```


## [low, confirmed once] stdlib/os/process.kai:184

Published documentation of os.process.exit contradicts the runtime: it says buffered stdout is not flushed, but the stage2 default handler flushes it. docs/info/syntax.md:209-210 repeats the claim.

A program does Stdout.print("x") and then Process.exit(3) with stdout redirected to a file. The docs say the output is dropped; the file contains 'x'.

Evidence: stage2/runtime/signal_process.h:610-615 calls kai_flush_stdout() before _exit(c). examples/runtime/issue_1588_process_exit_status.out.expected is 'x' and the gate diffs it. Found by reading the code; not run.

Defence (confirmed-by-running): Tried to refute it. A program doing Stdout.print("x") then process.exit(3), stdout redirected to a file, run with installed kai 0.210.2 (native), exited 3 and the file contained 'x'. The installed runtime has the same TTY-only line-buffering line, and the clone's signal_process.h:614 flushes before _exit. The docs in stdlib/os/process.kai:183-185 and docs/info/syntax.md:208-210 are wrong. Documentation-only defect.


## [low, confirmed once] stdlib/math/real.kai:63

real.round (and round_to through the same helper) adds 0.5 and then truncates. The addition itself rounds, so the result is wrong just below .5 and for odd integers above 2^52.

real.round(0.49999999999999994) returns 1.0 instead of 0.0. real.round(4503599627370497.0) returns 4503599627370498.0, although the input is already an integer.

Evidence: Reproduced with kai 0.210.2: to_fixed of those two results printed 1.0 and 4503599627370498.0. round_real is `trunc_real(x + 0.5)` / `trunc_real(x - 0.5)` (lines 61-66).

Defence (confirmed-by-running): Ran on kai 0.210.2 with an identical real.kai: round(0.49999999999999994) gives 1.000 and round(4503599627370497.0) gives 4503599627370498.000. The documented rule is half-away-from-zero, and no caveat covers this. round_to uses the same round_real (by reading; round_to not run).


## [low, confirmed once] stdlib/encoding/base64.kai:86

decode accepts stray padding.

base64.decode("====") returns Some([]) and decode("QQ=====") returns Some([65]) instead of None.

Evidence: b64_data_end strips every trailing '=' with no bound or length check, while the module doc (lines 10-11) says decode returns None on any invalid character, including stray padding.

Defence (confirmed-by-running): decode('====') returns Some of length 0 and decode('QQ=====') returns Some of length 1. The module doc says stray padding yields None.


## [low, confirmed once] stdlib/net/http.kai:130

parse_url does not handle userinfo and accepts it as part of the host.

parse_url("http://user@example.com/") returns Ok with host "user@example.com". With user:pass@host it fails with 'invalid port'.

Evidence: http_build_url splits the authority only at the first ':' and never looks for '@'.

Defence (confirmed-by-running): user@example.com is returned as the host; u:p@example.com fails with invalid port 'p@example.com'.


## [low, confirmed once] stdlib/path.kai:102

dirname does not strip trailing slashes, against its own doc.

path.dirname("a//b") returns "a/" (expected "a"). Reproduced on kai 0.210.2.

Evidence: Line 109 slices up to the last slash only. The doc at line 98 says 'with trailing slashes stripped'.

Defence (confirmed-by-running): dirname("a//b") returns "a/", against the doc's 'trailing slashes stripped'. No test covers a repeated slash.


## [low, confirmed once] stdlib/path.kai:127

ext treats the basename ".." as having extension ".".

path.strip_ext("..") returns ".", which turns the parent directory into the current one. Reproduced on kai 0.210.2.

Evidence: path_last_dot returns 1 for "..", which passes the `i <= 0` guard at line 133.

Defence (confirmed-by-running): strip_ext("..") returns ".".


## [low, confirmed once] stdlib/net/url.kai:177

Leading zeros in a port are lost, so the documented parse/print round trip does not hold.

url.to_string(url.parse("http://h:0080/x")) gives "http://h:80/x". Reproduced on kai 0.210.2.

Evidence: The port is stored as Option[Int]. The module doc (lines 5-9) and to_string doc (406-409) promise round trip with the empty port as the only exception.

Defence (confirmed-by-running): to_string(parse("http://h:0080/x")) prints http://h:80/x, while the module doc names the empty port as the only round-trip exception.


## [low, confirmed once] stdlib/net/http.kai:512

The parse_request doc says an absent Content-Length means an empty body, but the code returns everything after the blank line.

parse_request("POST /p HTTP/1.1\r\n\r\nabcdef") yields body "abcdef", where the doc promises "".

Evidence: http_frame_body returns `body` when http_content_length is None. tests/stdlib/http_wire_test.kai:162 pins "POST|/p||abcdef". Either the doc or the framing is wrong.

Defence (confirmed-by-running): parse_request("POST /p HTTP/1.1\r\n\r\nabcdef") returned body abcdef, while the doc says an absent header means an empty body. http_wire_test.kai pins the code's behaviour, so the doc is the likelier side to fix.


## [low, confirmed once] stdlib/text.kai:33

char_width and display_width do not give control characters width 0, despite the docs and comment saying so.

char_width(10) or char_width(0x1B) returns 1; display_width("a\tb") returns 3.

Evidence: is_zero_width tests only `cp == 0` among controls; there is no 1..31 or 127..159 range. Lines 8-9, 27-30 and 115 claim controls are width 0.

Defence (confirmed-by-running): char_width(10)=1, char_width(27)=1, display_width("a\tb")=3, while the docs say controls are width 0.


## [low, confirmed once] stdlib/regexp/syntax.kai:543

\s does not match form feed, although the module claims an RE2-compatible subset.

regexp.compile("\\s") does not match the string "\f"; RE2's \s is [\t\n\f\r ].

Evidence: rx_space_ranges is [CR('\t','\n'), CR('\r','\r'), CR(' ',' ')], which leaves out U+000C.

Defence (confirmed-by-running): regexp.compile("\\s") does not match "\u{0C}"; RE2's \s includes form feed.


## [low, confirmed once] stdlib/text/format_spec.kai:84

Negative zero loses its sign, contrary to the documented printf equivalence.

fixed(-0.0, 2) yields "0.00"; printf("%.2f", -0.0) yields "-0.00".

Evidence: The sign is added only when `x < 0.0`, which is false for -0.0.

Defence (confirmed-by-running): With n = -1.0 * 0.0, real_to_string gives -0 but format_spec.fixed(n, 2) gives 0.00; shell printf '%.2f' -0.0 gives -0.00.


## [low, confirmed once] stdlib/time.kai:119

duration_to_nanos wraps on large durations instead of saturating as documented.

duration_to_nanos(hours(3_000_000)) (1.08e19 ns) wraps negative, so sleep receives a negative value and duration_lt orders it below zero.

Evidence: `d.secs * 1_000_000_000 + d.nanos` with wrapping 64-bit Int; there is no range check.

Defence (confirmed-by-running): duration_to_nanos(hours(3000000)) = -7646744073709551616. Needs a span above about 292 years, so it is an edge case, but it contradicts the doc.
