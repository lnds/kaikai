# Bugs: fmt

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. "First report" is what the reader wrote, "defence" what the agent told to refute it answered, "reproduction" what an independent agent ran.


## kai fmt double-encodes non-ASCII text in regex sigils and changes what they match

- id P76-B1, high, reproduced
- `stage2/compiler/fmt_shape.kai:768`

**Impact.** Running the formatter silently changes program behavior for any non-ASCII regex literal. refine_entail.kai line 145 also calls decode_regex_str_span, so it is probably affected (read only, not run).

**Cause.** decode_regex_loop (stage2/compiler/fmt_shape.kai, around line 764) reads single bytes with char_at_or_zero and re-encodes each one as a Char with "#{c}".

**First report.** decode_regex_loop reads bytes (char_at_or_zero returns one byte as a Char) and re-encodes each with "#{c}", so non-ASCII text in a regex sigil is double-encoded. `kai fmt` rewrites the user's source.

A file containing `let re = ~r/é+/` is rewritten by `kai fmt` to `let re = ~r/Ã©+/` (exit 0), which changes the pattern.

Evidence: Reproduced with installed kai 0.210.2 on a scratch file under audit/tmp/p76 (r.kai). util.kai:90-93 is int_to_char(string_byte_at_int(...)). decode_regex_str_span is also called by refine_entail.kai, which is probably affected too (not tested).

**Defence (confirmed-by-running).** With installed kai 0.210.2 in audit/tmp/def76, `kai fmt` rewrote the bytes c3 a9 in `~r/é+/` to c3 83 c2 a9, exit 0. char_at_or_zero (util.kai) returns one byte as a Char and "#{c}" re-encodes it. The effect through refine_entail.kai was not tested.

**Reproduction.**

```
rx.kai:
import regexp

fn main() : Unit / Stdout {
  let re = ~r/é+/
  Stdout.print("#{regexp.matches("é", re)}")
}
kai run rx.kai prints true. kai fmt rx.kai rewrites line 4 to 'let re = ~r/Ã©+/'. kai run rx.kai then prints false. Expected: the source pattern is unchanged and the output stays true.
```


## kai fmt drops parentheses in unit expressions and changes their dimensions

- id P76-B2, high, reproduced
- `stage2/compiler/fmt_shape.kai:652`

**Impact.** The formatter rewrites source to a different meaning with exit 0. It can break the build, or silently change units where no other annotation contradicts them.

**Cause.** fmt_unit_expr_str (stage2/compiler/fmt_shape.kai, lines 646-665) concatenates '/', '1/' and '^' without parenthesising a compound denominator or power base.

**First report.** fmt_unit_expr_str never parenthesises a compound denominator or power base, so `kai fmt` changes the dimensions of units.

`unit q = kg/(m*s)` is rewritten to `unit q = kg/m*s`, `unit r = (m/s)^2` to `unit r = m/s^2`, and the literal `2.0<kg/(m*s)>` to `2.0<kg/m*s>` while the signature's `Real<kg/(m*s)>` keeps its parentheses.

Evidence: Reproduced with installed kai 0.210.2 (audit/tmp/p76/v.kai, exit 0). The parser accepts parenthesised unit groups (parse_lexical.kai:453), but lines 652-665 concatenate "/", "^" and "1/" with no grouping.

**Defence (confirmed-by-running).** A program that passed `kai check` failed it after `kai fmt` (audit/tmp/def76/v2.kai): kg/(m*s) became kg/m*s and (m/s)^2 became m/s^2 in literals and in the unit declaration, giving two type mismatches. fmt exited 0.

**Reproduction.**

```
ud.kai: unit m / unit s / unit kg / unit q = kg/(m*s) / fn f(x: Real<q>) : Real<kg/(m*s)> = x / fn main() : Unit / Stdout = Stdout.print("#{f(2.0<q>)}"), one declaration per line. kai run prints '2 kg/m/s'. kai fmt ud.kai rewrites the declaration to 'unit q = kg/m*s'. kai run then fails: 'type mismatch in return type of f ... expected: Real<kg/m/s> found: Real<kg/m s>'. Also 'unit r = (m/s)^2' becomes 'unit r = m/s^2', and the literal 2.0<kg/(m*s)> becomes 2.0<kg/m*s>. Expected: fmt preserves the grouping.
```


## kai migrate drops Result flips inside handle when the file also has a respelling

- id P151-B1, high, reproduced
- `stage2/compiler/migrate.kai:736`

**Impact.** A semantic change of the edition bump is silently lost with a success exit, and can be written in place.

**Cause.** expr_flip_count (stage2/compiler/migrate.kai:736-757) has no EHandle arm, although the rewrite walk descends into EHandle. With flips == 0, run_migrate_ok (driver_modes.kai) prints the as-written source instead of the rewritten AST.

**First report.** expr_flip_count has no EHandle arm, so Result annotations flipped inside a handle expression are not counted. When a constant is also respelled, the zero count makes run_migrate_ok print the unflipped source, silently dropping the flip.

A file with 'const maxN : Int = 3' and 'handle { let r : Result[String, Int] = Ok(1) ... } with Ping {...}', run with kai migrate --from tongariki: output renames MAXN but keeps Result[String, Int] and reports '0 automatic rewrite(s)'. Under the Ok-first order that annotation now means the reverse.

Evidence: Reproduced on installed kai 0.210.2 (matches VERSION). Without the constant the output is flipped but still reports 0 rewrites. driver_modes.kai run_migrate_ok prints the written source when count_renames + flips == 0.

**Defence (confirmed-by-running).** With kai 0.210.2, const plus Result[String, Int] inside handle prints the type unflipped with '0 automatic rewrite(s)'. Without the const the type is flipped but still counted as 0. Also seen, and separate: a const used inside a handler clause (resume(maxN)) is not respelled while its declaration becomes MAXN, even with no Result annotation.

**Reproduction.**

```
a.kai: effect Ping {
  ping() : Unit
}

const maxN : Int = 3

fn main() : Unit = {
  handle {
    let r : Result[String, Int] = Ok(1)
    Ping.ping()
  } with Ping {
    ping(resume) -> resume(())
  }
}
`kai migrate --from tongariki a.kai` (also with --write). Expected: MAXN and Result[Int, String]. Actual: exit 0, '0 automatic rewrite(s) applied', MAXN renamed but Result[String, Int] kept; --write saves that to the file. Controls: without the const the output has Result[Int, String] (still reports 0); const plus the same let outside handle flips and reports 1.
```


## kai mutate ignores failures to write the mutant or restore the original

- id P505-B9, high, reproduced
- `tools/kai/cli_mutate.kai:202`

**Impact.** False survivors (wrong results), and mutated source can be left in the user's tree with a success exit and no warning.

**Cause.** tools/kai/cli_mutate.kai: every cli_fs.copy result (mutant write and restore in judge, pristine copy and final restore in mutate_module) is bound to `_`, although cli_fs.copy returns false on failure.

**First report.** Copy failures when writing the mutant or restoring the original are ignored.

With a read-only module the mutant is never applied, the oracle passes on the original and every mutant is reported SURVIVED. A failed restore (lines 205, 290) leaves mutated source on disk silently.

Evidence: All cli_fs.copy results at lines 202, 205, 288 and 290 are bound to `_`; cli_fs.copy returns false on failure.

**Defence (confirmed-by-running).** With a chmod 444 module and an oracle that greps for the original text, all 4 mutants were reported SURVIVED, so the mutant was never written. The unchecked restore is confirmed by reading.

**Reproduction.**

```
Package m: kai.toml `name = "m"`; main.kai with `pub fn add(a: Int, b: Int) : Int = a + b`, a main printing "#{add(1, 2)}", and `test "add" { assert add(2, 3) == 5 }`.
(a) Control, writable, `kai mutate --module main.kai`: '2 mutants: 1 killed, 1 did not compile, 0 survived', rc=0. Then `chmod 444 main.kai; kai mutate --module main.kai`. Expected: an error that the mutant cannot be written. Actual: both mutants SURVIVED with diffs, '0 killed, 0 did not compile, 2 survived', rc=1; the file is unchanged, so no mutant was ever applied.
(b) Failed restore, forced by the oracle: `chmod 644 main.kai; kai mutate --module main.kai --limit 1 --oracle 'chmod 444 main.kai; false'`. Expected: an error that the original could not be restored. Actual: 'killed', '1 mutants: 1 killed', rc=0, no message, and main.kai still holds `pub fn add(a: Int, b: Int) : Int = 0`.
```


## Doc signatures drop units of measure and refinement predicates

- id P40-B1, medium, reproduced
- `stage2/compiler/doc_attr.kai:274`

**Impact.** The published API signature omits part of the contract (dimensions and preconditions). Documentation output only.

**Cause.** doc_te (stage2/compiler/doc_attr.kai) renders TyDim and TyRefine as the base type only, although its #[doc] says it renders the type as its declaration spells it.

**First report.** Doc signatures silently drop units of measure and refinement predicates.

pub fn speed(d: Real<m>, t: Real<s>) : Real<m/s> gives sig '(d: Real, t: Real) -> Real' in --doc-json; pub fn half(n: Int where n > 0) gives '(n: Int) -> Int'.

Evidence: Reproduced with installed kaic2 0.210.2 --doc-json. The clone's source has the same arms (274-275: TyDim and TyRefine render only the base), while the doc string at 262 says it renders the type 'as its declaration spells it'.

**Defence (confirmed-by-running).** Installed kai 0.210.2 'kai doc v.speed' prints 'speed(d: Real) -> Real' for Real<m>, and v.half prints 'half(n: Int) -> Int' for 'n: Int where n > 0'. The clone's TyDim and TyRefine arms render only the base, and no guard restores them.

**Reproduction.**

```
In a package (kai.toml with name pk), units.kai:
#[doc("mod")]

#[doc("s")]
pub unit m

#[doc("sec")]
pub unit s

#[doc("speed")]
pub fn speed(d: Real<m>, t: Real<s>) : Real<m/s> = d / t

#[doc("half")]
pub fn half(n: Int where n > 0) : Int = n / 2
`kai doc units.speed` expected `speed(d: Real<m>, t: Real<s>) -> Real<m/s>`, actual `speed(d: Real, t: Real) -> Real`. `kai doc units.half` expected the `where n > 0` predicate, actual `half(n: Int) -> Int`.
```


## kai migrate aborts on a file whose effect has a default block

- id P151-B3, medium, reproduced
- `stage2/compiler/driver_dump.kai:221`

**Impact.** migrate is unusable for any file of this shape. No data loss because no file is written.

**Cause.** The desugared __dflt_ function reaches the formatter. It is inferred, not traced, that this comes from cx.opened.own_decls passed to run_migrate in stage2/compiler/driver_dump.kai.

**First report.** kai migrate aborts on any file containing an effect with a default block: the desugared __dflt_ function reaches the formatter and the rewritten source does not reparse.

'effect Ping { ping() : Int  default { ping(resume) -> resume(1) } }' plus a main: kai migrate prints 'row variable must be the last item in the row' at 'fn __dflt_Ping...' and 'internal error — rewritten source does not parse'.

Evidence: Reproduced with kai 0.210.2; kai fmt handles the same file. That the decls passed at this call site (cx.opened.own_decls) are the source of __dflt_Ping is inferred from the output, not traced.

**Defence (confirmed-by-running).** An effect with a default block makes kai migrate abort with the __dflt_Ping row-variable error and 'rewritten source does not parse', with and without --from tongariki. kai check accepts the file. No guard found; the source of the synthesized decl was not traced.

**Reproduction.**

```
mig.kai:
effect Ping {
  ping() : Int
  default {
    ping(resume) -> resume(1)
  }
}
fn main() : Int / Ping + Console {
  Stdout.print(int_to_string(Ping.ping()))
  0
}
`kai run mig.kai` prints 1. `kai migrate mig.kai` expected the migrated source with 0 rewrites; actual rc=1, "error: row variable must be the last item in the row" at `fn __dflt_Ping[...]`, then "migrate: internal error — rewritten source does not parse; aborting (no file written)". Controls: `kai fmt` on a copy exits 0, and `kai migrate` on an effect without a default succeeds.
```


## kai fmt moves comments out of effect, protocol and impl bodies

- id P73-B1, medium, reproduced
- `stage2/compiler/fmt.kai:929`

**Impact.** The formatter rewrites the file with comments detached from what they document, including doc-like comments on ops. The comments are relocated, not lost, and the code is unchanged.

**Cause.** fmt_effect_ops, fmt_proto_ops and fmt_impl_methods (stage2/compiler/fmt.kai, around lines 932, 1006 and 428) print items without draining pending comments (no fmt_drain_before or trailing drain).

**First report.** `kai fmt` does not drain comments between effect ops, protocol ops or impl methods (fmt_effect_ops, fmt_proto_ops at 1006, fmt_impl_methods at 428), so comments are moved and the file is rewritten that way.

`effect E {\n  # about a\n  a() : Unit\n  # about b\n  b() : Unit\n}` comes out as `effect E {\n  a() : Unit\n  b() : Unit\n}` followed by `# about a` and `# about b` outside the block. A trailing `a() : Unit # trailing a` ends up as `}  # trailing a`. Protocol op comments move below the protocol; comments above impl methods move inside the method body.

Evidence: Reproduced with installed kai 0.210.2 (same as the repo VERSION) on scratch files. The three loops call only the item printer and fmt_newline, with no fmt_drain_before or trailing drain.

**Defence (confirmed-by-running).** kai 0.210.2 on scratch files: effect op comments moved below the block, a trailing op comment moved onto the closing brace, protocol op comments moved after the protocol, and impl method comments moved inside method bodies. All exit 0 and rewrite the file. No guard or documented limitation found in docs/info.

**Reproduction.**

```
Input: effect E { '# about a' / 'a() : Unit # trailing a' / '# about b' / 'b() : Unit' }; protocol P { '# about op' / 'op(x: Self) : String' }; impl P for T { '# about impl method' / 'fn op(x: T) : String = "t"' }, each on its own line. Command: kai fmt c.kai (rc=0). Expected: comments stay next to their items. Actual: the effect block has only the two ops, and '# about a', '# trailing a', '# about b' follow after the closing brace; '# about op' follows protocol P; the impl method becomes 'fn op(x: T) : String =' / '# about impl method' / '"t"'.
```


## mutate: the return-value mutant of a fn with requires/ensures replaces the function header instead of the body

- id P160-B2, medium, reproduced
- `stage2/compiler/mutate.kai:181`

**Impact.** The return operator never tests a function that has a contract: the mutant is always unparseable and is counted as 'did not compile'. It is not counted as killed, so the score is not inflated, but the coverage hole is silent and --apply fails.

**Cause.** The body of a contracted fn is an ESurface(SfContract) node positioned at the `fn` token. mut_has_value (stage2/compiler/mutate.kai:171-177) accepts it, and mut_leftmost (mutate.kai, `_ -> MPos(e.line, e.col)`) has no arm that descends to the wrapped body.

**First report.** For a fn with `requires` or `ensures`, the return-value mutant is anchored at the `fn` keyword rather than the body, so the splice deletes the function header.

`fn contracted(a: Int) : Bool\n  requires a > 0\n= a > 5`: `--list --json` gives a return site whose original is `fn contracted(a: Int) : Bool\n  requires a > 0` with replacement `false`. `--apply` then fails with 'produced source that does not parse'.

Evidence: Reproduced with the installed kai 0.210.2 (site id 5, start line 10 col 1). The body is ESurface(SfContract) positioned at the fn token. mut_has_value (171-177) accepts it, and mut_leftmost falls through to MPos(e.line, e.col) (line 340).

**Defence (confirmed-by-running).** For the fn with `requires`, --list --json reports a return site whose original is the function header. `mutate --apply 5` failed with 'site 5 produced source that does not parse', and the source file was unchanged. This contradicts the docs statement that the mutant always parses. The damage is limited: the site is unusable, nothing is corrupted.

**Reproduction.**

```
mr.kai:
'''
fn contracted(a: Int) : Bool
  requires a > 0
= a > 5

fn main() : Unit / Stdout = Stdout.print(if contracted(7) { "y" } else { "n" })

test "c" { assert contracted(7) }
'''
`kai mutate mr.kai --list --json`
Expected: the return site covers the body `a > 5`, as in the no-contract control (start 2:3, original "a > 5"). Actual: id 0, start line 1 col 1, original "fn contracted(a: Int) : Bool\n  requires a > 0", replacement "false". An ensures-only fn does the same.
`kai mutate --apply 0 --module mr.kai` prints `error: expected fn, type, ... --> mr.kai:1:1 | false` and `mutate: site 0 produced source that does not parse`, rc=1.
A full run (`kai mutate w.kai --operator return`) on a contracted fn reports `1 mutants: 0 killed, 1 did not compile, 0 survived`.
```


## kai migrate leaves uppercase type parameters unrespelled in a tuple impl header

- id P151-B2, medium, reproduced
- `stage2/compiler/migrate_sites.kai:190`

**Impact.** The migration reports success but produces source that does not compile. The failure is loud.

**Cause.** header_located (stage2/compiler/migrate_sites.kai) returns [] for TySurface, which is how a tuple type appears in the header, so only the binders and method annotations are respelled.

**First report.** header_located returns [] for TySurface, so uppercase type parameters used in a tuple impl header are not respelled, while their binders are.

'impl[T : Sh, U : Sh] Sh for (T, U)' migrates to 'impl[t : Sh, u : Sh] Sh for (T, U)', exit 0. The output fails kai check with 'unknown type `T`' and 'unknown type `U`'.

Evidence: Reproduced with kai 0.210.2: migrate then kai check on the output.

**Defence (confirmed-by-running).** Migrating impl[T : Sh, U : Sh] Sh for (T, U) respells the binders and method signature but leaves (T, U) in the header, exit 0. kai check on the output then reports unknown type T and U.

**Reproduction.**

```
a.kai: protocol Sh {
  sh(x: Self) : String
}

impl Sh for Int {
  fn sh(x: Int) : String = "i"
}

impl[T : Sh, U : Sh] Sh for (T, U) {
  fn sh(p: (T, U)) : String = "p"
}

fn main() : Unit / Stdout = print(sh((1, 2)))
`kai migrate --from tongariki a.kai > a.out.kai; kai check a.out.kai`. Expected: `for (t, u)` and a clean check. Actual: exit 0, output `impl[t : Sh, u : Sh] Sh for (T, U)`, check fails with 'unknown type `T`' and 'unknown type `U`'. Control: `impl[T : Sh] Sh for Box[T]` migrates to Box[t] and checks.
```


## kai mutate finds no sites inside surface forms

- id P160-B1, medium, reproduced
- `stage2/compiler/mutate.kai:530`

**Impact.** Untested code in these forms is never mutated, so the survivor report silently understates gaps. mutate is a diagnostic, not a gate.

**Cause.** mut_children has `ESurface(_) -> []` (stage2/compiler/mutate.kai:530) even though surface_children in ast_build.kai exposes the children. Mutation runs on the parsed, undesugared tree, so the comment's desugaring rationale does not hold, and docs/info/mutate.md states no such limit.

**First report.** `kai mutate` never looks inside any surface form. mut_children returns [] for ESurface, and mutation runs on the unlowered parse tree.

In `map(xs, { x -> x > 2 })`, `match a, b { 0, _ -> a > 3 ... }`, a `requires` fn body `a > 5`, the tuple `(a > 6, a > 7)` and the interpolation `"v #{a > 8}"`, `kai mutate --list` reports no compare, literal or arm site for those expressions, only the outer return site. Untested code there is silently never mutated.

Evidence: Reproduced with the installed kai 0.210.2 on a scratch file: only `fn plain(a) = a > 1` got compare and literal sites. In the clone, mutate.kai:530 is `ESurface(_) -> []`, while expr_positions and ast_build.surface_children expose those children. The comment at 527-529 claiming prior desugaring is false. I found no mention of this limit in docs/info/mutate.md.

**Defence (confirmed-by-running).** Ran kai 0.210.2 `mutate --list` on a scratch file. `a > 2` in a block lambda and `a > 8` in an interpolation got only the outer return site, the tuple `(a > 6, a > 7)` got no site at all, and the contracted body `a > 5` got only a return site. Only the plain `a > 1` got compare and literal sites. mutate.kai:530 returns [] for ESurface, and docs/info/mutate.md does not mention the limit.

**Reproduction.**

```
s.kai: fn plain(a: Int) : Bool = a > 1
fn lam(xs: [Int]) : [Bool] = map(xs, (x) => x > 2)
fn trail(xs: [Int]) : [Bool] = map(xs, { x -> x > 3 })
fn multi(a: Int, b: Int) : Bool = match a, b {
  0, _ -> a > 4
  _, _ -> false
}
fn single(a: Int) : Bool = match a {
  0 -> a > 5
  _ -> false
}
fn tup(a: Int) : (Bool, Bool) = (a > 6, a > 7)
fn interp(a: Int) : String = "v #{a > 8}"
fn req(a: Int) : Bool
  requires a > 0
= a > 9
fn main() : Unit / Stdout = print("#{plain(1)}")
`kai mutate --list --module s.kai` (checks clean). Expected: compare/literal/arm sites in every body. Actual: they appear only for plain, lam `(x) => ...` and single-scrutinee match. trail, multi, interp and the requires body get only `return`; tup gets no site at all.
```


## kai-lsp turns \uXXXX JSON escapes into the text 'uXXXX'

- id P499-B8, medium, reproduced
- `tools/kai-lsp/main.kai:176`

**Impact.** Clients that escape '<' or non-ASCII characters as \uXXXX (Go and Python default encoders do) get corrupted source and false diagnostics. Clients that send raw UTF-8 are unaffected.

**Cause.** tools/kai-lsp/main.kai:173-176: json_decode_escape returns -1 for 'u' and the fallback appends the letter 'u', leaving the hex digits as text. The comment at 187-191 says this is deliberate because such escapes only cover control characters and surrogates, which is false under JSON.

**First report.** \uXXXX escapes in incoming JSON are decoded as the letter u followed by the hex digits.

A client sends document text with 'é' as \u00e9 (or '<' as \u003c): the compiler receives 'u00e9' or 'u003c', giving false diagnostics and wrong hover columns.

Evidence: json_decode_escape returns -1 for 'u'; line 176 appends nx ('u') and continues at i+2.

**Defence (confirmed-by-running).** A didOpen text with \u00e9 and \u003c reached the fake compiler as 'xu00e9u003cy'. Clients that send raw UTF-8 are unaffected.

**Reproduction.**

```
Framed initialize + textDocument/didOpen + exit piped to `kai lsp` (0.210.2). Document: 'fn lt(a: Int) : Bool = a < 3\nfn main() : Unit / Stdout = Stdout.print("#{lt(1)}")\n'. With '<' sent literally: "diagnostics":[] (correct). With '<' sent as the valid JSON escape \u003c: expected [], actual an error at line 0, character 25: "expected `fn`, `type`, `effect`, ... or `import`". The temp file /tmp/kai-lsp-diags-src.kai held `a u003c 3`. The \u00e9 and hover-column variants were not run separately.
```


## kai-lsp publishes an empty diagnostics list when the compiler fails or is missing

- id P499-B9, medium, reproduced
- `tools/kai-lsp/main.kai:1016`

**Impact.** A broken or crashing compiler looks like an error-free file and clears the editor markers.

**Cause.** tools/kai-lsp/main.kai:1017-1023 discards the exit status (Ok(_)) and returns the empty output file; run_holes_json does the same at 856-862. The comment at 993-995 accepts an empty list as the fallback for spawn or read failures of sh, but does not cover a compiler that exits non-zero with no output.

**First report.** A compiler that fails to run produces an empty diagnostics list, which looks like a clean file.

KAILSP_KAIC2 points to a missing path (or kaic2 crashes): sh exits non-zero, wait returns Ok, the output file is empty and publishDiagnostics sends [], clearing all markers.

Evidence: The exit status is ignored at 1019 (Ok(_)); run_holes_json does the same at 858.

**Defence (confirmed-by-running).** With KAILSP_KAIC2 pointing to a missing path the LSP published an empty diagnostics array.

**Reproduction.**

```
`kai lsp` with didOpen of 'fn main() : Unit / Stdout = Stdout.print(nope)\n'. Default compiler: one error "cannot find `nope` in this scope". KAILSP_KAIC2=/nonexistent/kaic2: expected a reported failure or preserved markers, actual "diagnostics":[]. KAILSP_KAIC2 set to a script doing `kill -SEGV $$`: also []. Also seen by accident: running kai-lsp directly, kaic2 exited 1 unable to open its stdlib and every file showed as clean.
```


## kai mutate --json exits 0 when mutants survive

- id P505-B10, medium, reproduced
- `tools/kai/cli_mutate.kai:340`

**Impact.** A script or CI step gating on the exit code with --json passes despite survivors. No repo gate found that relies on it (tools/test-kai-cli.sh uses `|| true`). --help does not state the exit code; the contract is the #[doc] on mutate_verb ('1 when a mutant survives').

**Cause.** tools/kai/cli_mutate.kai report(): the json branch returns 0 unconditionally; only the text branch returns 1 when n.survived > 0.

**First report.** `kai mutate --json` exits 0 even when mutants survive.

`kai mutate --json --oracle true` on a module with sites reports survived > 0 and returns status 0.

Evidence: report() returns 0 in the json branch and 1 only in the text branch (line 353); the mutate_verb doc (line 399) says 1 when a mutant survives.

**Defence (confirmed-by-running).** `kai mutate --json --oracle true` reported survived: 3 and returned 0. The verb doc promises 1 when a mutant survives.

**Reproduction.**

```
Same package m. `kai mutate --module main.kai --oracle true` prints '1 survived', rc=1. `kai mutate --json --module main.kai --oracle true`. Expected rc=1. Actual: {"mutants": 2, "killed": 0, "compile_failed": 1, "survived": 1, ...} and rc=0.
```


## kai doc hides dependency resolution and compile errors

- id P504-B2, medium, reproduced
- `tools/kai/cli_doc.kai:59`

**Impact.** Wrong diagnostic (an existing module reported missing) or a silent failure.

**Cause.** tools/kai/cli_doc.kai:53-66 package_flags sends stderr to /dev/null and maps Err(_) to [], dropping the package search paths; doc_json (line 16) discards kaic2 stderr, and document returns Ok(dump.fst) with no message.

**First report.** `kai doc` silences package resolution and kaic2 errors and turns them into a missing module or a bare exit status.

With a dependency that cannot resolve, `kai doc mymod` says `no module 'mymod' in the stdlib or the current package` and hides the real cause. A module that fails to compile exits nonzero with no output at all.

Evidence: package_flags redirects stderr to /dev/null and maps Err(_) to [] (lines 59-65). doc_json runs kaic2 with err /dev/null (line 16), and document returns Ok(dump.fst) without a message (lines 209-210).

**Defence (confirmed-by-running).** A module with a syntax error: `kai doc bad` exited 1 with no output. A package with an unfetchable git dependency: `kai doc good` said no module 'good', while `kai build` showed the real resolve error.

**Reproduction.**

```
(1) Package with dep = "file:///<nonexistent>@v1" under [dependencies] and a valid mymod.kai: kai doc mymod -> 'kai: error: no module 'mymod' in the stdlib or the current package', exit 1. Expected: the resolution error, which kai build shows ('kai-pkg: cannot resolve file://... @ v1'). (2) Package with bad.kai = 'pub fn f( : Int = ': kai doc bad >o 2>e -> exit 1, both o and e are 0 bytes. A missing path = dependency does not trigger (1).
```


## kai migrate --write ignores a failed source rewrite and still promotes the package edition

- id P505-B5, medium, reproduced
- `tools/kai/cli_migrate.kai:182`

**Impact.** The package claims the new edition with old-edition source and a normal rerun does nothing (recovery would presumably need --from hanga-roa). Separately, with no edition line in kai.toml nothing is stamped but the tool still prints 'now declares edition'.

**Cause.** tools/kai/cli_migrate.kai:182 discards the result of file.write and returns Ok(status); promotion (lines 224-226) depends only on b.status.

**First report.** A failed source rewrite is ignored under --write and the package edition is still promoted.

One read-only source file stays in the old edition, kai.toml is stamped with the new one, exit 0, and a second run reports nothing to do.

Evidence: `let _ = file.write(job.src, migrated)` then Ok(status); promotion at lines 224-226 depends only on b.status.

**Defence (confirmed-by-running).** With a read-only source, `kai migrate --write` reported 4 rewrites, returned 0, left the source unchanged and stamped kai.toml to orongo. The second run said already at orongo.

**Reproduction.**

```
Package with kai.toml containing edition = "hanga-roa" and main.kai with 'const answer : Int = 42', chmod 444 main.kai. kai migrate --write -> 'kai.toml now declares edition = "orongo"', exit 0, main.kai unchanged (still 'answer'). Expected: a write error, nonzero exit, edition unchanged. Second kai migrate --write -> 'migrate: already at edition orongo; no rules apply', exit 0.
```


## kai-lsp brace matcher counts braces inside JSON strings and publishes an empty diagnostic message

- id P499-B7, medium, reproduced
- `tools/kai-lsp/main.kai:570`

**Impact.** For parser errors whose message contains a `}`, the editor shows an error marker with no text. By reading, a surplus `{` followed by further diagnostics could also swallow them, but that was not reproduced. The claimed empty diagnostics array did not occur.

**Cause.** tools/kai-lsp/main.kai brace_loop (570-585) has no string or escape handling. A `}` inside "message" closes the entry early, so the message field is cut before its closing quote. The comment saying kaic2 never embeds braces in strings is false.

**First report.** The brace matcher counts braces inside JSON strings, so diagnostics whose message has an unbalanced brace are mis-sliced or dropped.

A single diagnostic 'expected `{` for ... body': depth reaches 0 only at the document's final '}', brace_loop hits i >= n and returns -1, and decode_diagnostics_loop publishes an empty array, so the editor shows no error.

Evidence: brace_loop 570-585 has no string handling; diags doc ends ']}' (stage2/compiler/verdicts.kai:47-55); messages with '{' exist in parse_stmt.kai:720.

**Defence (confirmed-by-running).** The stated single-diagnostic case is wrong: the output's trailing newline lets it decode correctly. But with two diagnostics where the first contains '{', the second is silently dropped, and an unmatched '}' yields an empty message.

**Reproduction.**

```
Source:
type R = { a: Int
fn main() = 1
`kai build --diags-json u.kai` gives message "expected `,` or `}` in record type". Send the same text to `kai lsp` with textDocument/didOpen. Expected: publishDiagnostics with that message. Actual: {"range":{"start":{"line":1,"character":0},...},"severity":1,"source":"kaikai","message":""}. The report's own example does not reproduce: `test "x" 5`, whose message has a lone `{`, is published correctly because the trailing newline lets brace_loop return.
```


## Documented pub unit and extern types are missing from kai doc

- id P40-B2, low, reproduced
- `stage2/compiler/doc_attr.kai:142`

**Impact.** Public declarations with mandatory docs are invisible in kai doc. The kind case was not run (by reading only). No note of a deliberate exclusion found.

**Cause.** doc_item_of (stage2/compiler/doc_attr.kai) has no DUnit, DExternType or DKind arm and falls to None, which its doc reserves for unnamed declarations.

**First report.** Documented pub unit declarations (and by the same fall-through extern types and kinds) never appear in the doc items.

A module with #[doc("m")] pub unit m and #[doc("s")] pub unit s plus two fns gives --doc-json items containing only the two fns.

Evidence: Reproduced for units with installed 0.210.2. doc_item_of (124-144) has no DUnit, DExternType or DKind arm; its doc says None is for unnamed decls. The extern type and kind cases come from reading the code only; stdlib has no pub unit or pub extern type.

**Defence (confirmed-by-running).** 'kai doc v' on a module with a documented pub unit m lists only the two fns, and 'kai doc v.m' says there is no such symbol. doc_item_of has no DUnit arm. The extern type and kind cases are confirmed by reading only.

**Reproduction.**

```
With units.kai from P40-B1: `kai doc units` lists only `half` and `speed`, and `kai doc units.m` prints "no symbol 'm' in module 'units'" (expected m and s listed). ext.kai:
#[doc("mod")]

#[doc("et")]
extern "C" pub type Color = { r: U8, g: U8, b: U8, a: U8 }

#[doc("f")]
pub fn f() : Int = 1
`kai check ext.kai` passes; `kai doc ext` lists only `f` (expected Color too).
```


## kai fmt flattens extern "C" struct bodies and displaces their comments

- id P73-B2, low, reproduced
- `stage2/compiler/fmt.kai:295`

**Impact.** Field comments in FFI struct declarations are moved after the type. No code change.

**Cause.** The extern type branch (stage2/compiler/fmt.kai, around line 295) uses fmt_field_decls, a flat printer with no comment, width or layout handling, instead of the record body printer.

**First report.** `kai fmt` flattens extern "C" struct bodies with no comment handling or width or layout check, unlike record types.

`extern "C" type Pt = {\n  # the x\n  x: I32,\n  y: I32\n}` is rewritten as `extern "C" type Pt = { x: I32, y: I32 }` with `# the x` moved after the declaration. A `# the y` trailing the second field becomes a trailing comment of the whole declaration.

Evidence: Reproduced with kai 0.210.2. fmt_extern_type_decl uses fmt_field_decls, not fmt_record_body.

**Defence (confirmed-by-running).** The struct is flattened to one line. With both comments, both land on their own lines after the declaration; with only the field-trailing comment, it becomes a trailing comment of the whole declaration.

**Reproduction.**

```
Input:
extern "C" type Pt = {
  # the x
  x: I32,
  y: I32 # the y
}
Command: kai fmt c.kai (rc=0). Expected: comments stay with their fields. Actual: 'extern "C" type Pt = { x: I32, y: I32 }', then '# the x' and '# the y' on separate lines after the declaration.
```


## [low, confirmed once] stage2/compiler/doc_attr.kai:586

must_use_message assumes the raw attribute ends exactly in ')]', so legal spacing corrupts the warning text.

#[must_use("x msg") ] on a type, then discarding a value, warns with the note 'x msg"' (stray quote).

Evidence: Reproduced with installed 0.210.2 --check. Line 586 slices a fixed string_length(raw) - open - 3; the parser accepts whitespace between ')' and ']'.

Defence (confirmed-by-running): '#[must_use("x msg") ]' then discarding the value warns with note 'x msg"'. must_use_message slices by a fixed offset from the end of the raw span. Unrelated: the audit clone has untracked files (stage2/compiler/g, g.kai, sc.kai) that this agent did not create.


## [low, confirmed once] stage2/compiler/fmt_expr.kai:941

fmt_block_inner takes last_limit from `e.line` (the operator's line for a binary tail), not from `fmt_leftmost(e).line`, so a trailing comment on the tail's first line is claimed by the previous statement.

`let a = 1\n  a   # first\n    + 2` formats to `let a = 1  # first\n  a\n    + 2`: the comment moves from the tail expression to the `let`.

Evidence: Reproduced with kai 0.210.2. Lines 949-952 use fmt_leftmost(e).line for the same tail.

Defence (confirmed-by-running): 'a   # first' followed by '+ 2' formats to 'let a = 1  # first'. fmt_block_inner uses e.line for last_limit while the drains for the same tail use fmt_leftmost(e).line.


## [low, confirmed once] stage2/compiler/migrate.kai:372

The map.from_pairs rename cannot run on a file that imports the module: the front end rejects the old name as a missing export before migrate rewrites it.

'import collections.map' with 'map.from_pairs([(1, 2)])', kai migrate --from tongariki: error "module 'map' does not export 'from_pairs'" and nothing is migrated. The same code without the import line is rewritten to map.from.

Evidence: Both cases reproduced with kai 0.210.2. The other three entries in from_verb_pairs were not tried.

Defence (confirmed-by-running): With 'import collections.map', migrate stops with "module 'map' does not export 'from_pairs'"; without the import the same call is rewritten to map.from. Workaround is removing the import. The other verb pairs were not tried.


## [low, confirmed once] tools/kai-lsp/main.kai:609

Temp file names are fixed across all LSP processes.

Two editor windows each running `kai lsp` write /tmp/kai-lsp-diags-src.kai concurrently; one publishes diagnostics computed from the other's buffer.

Evidence: run_diags_json and run_holes_json use constant tags; probe tags depend only on kind, line and column.

Defence (confirmed-by-reading): Tags are constants or kind/line/column only, with no pid, so two server processes share files. The race was not reproduced.


## [low, confirmed once] tools/kai-lsp/main.kai:654

String request ids are answered with id null.

A request with "id":"abc" (valid JSON-RPC): extract_int_field returns None, the response carries "id":null and the client never matches it; an unknown method with a string id gets no reply at all.

Evidence: extract_int_at returns None on a quote; envelope_result emits null; lines 691-694 return no body when id_opt is None.

Defence (confirmed-by-running): shutdown with id "abc" was answered with id null, and an unknown method with a string id got no reply.


## [low, confirmed once] tools/kai/cli_migrate.kai:89

promote reports that the manifest declares the new edition even when nothing was written.

`kai migrate --from tongariki --write` on a package whose kai.toml has no `edition` line prints "kai.toml now declares edition = \"orongo\"" while the file is unchanged.

Evidence: stamp only rewrites existing `edition` lines; line 89 runs regardless of `stamped != text` and of the write result.

Defence (confirmed-by-running): With a kai.toml lacking `edition`, it printed that the manifest now declares orongo while the file was byte-identical.


## [low, confirmed once] tools/kai/cli_migrate.kai:139

An unknown --to edition without --from is treated as already migrated and succeeds.

`kai migrate --to bogus` prints 'already at edition <x>; no rules apply' and exits 0.

Evidence: migrates() is false for any target other than orongo, and the error branch requires o.from_explicit.

Defence (confirmed-by-running): `kai migrate --to bogus a.kai` printed "already at edition hanga-roa; no rules apply" and returned 0.


## [low, confirmed once] tools/kai/cli_mutate.kai:111

`--limit 0` passes a check that asks for a positive integer.

`kai mutate --limit 0` stops before the first mutant, reports 0 mutants and 0 survived, and exits 0.

Evidence: digits("0") is true and full() is `n.total >= 0`.

Defence (confirmed-by-running): `--limit 0` printed "0 mutants ... 0 survived" and returned 0.


## [low, confirmed once] tools/kai/cli_mutate_driver.kai:64

A failed `--mutate-list-json` run yields an empty record list instead of an error.

`kai mutate --list --json` on a module where the text listing succeeds but the JSON listing fails prints nothing for it and exits 0.

Evidence: site_records returns [] on nonzero status, and cli_mutate.listing zips the sites with that empty list (cli_mutate.kai:259).

Defence (confirmed-by-reading): site_records returns [] on nonzero status, list.zip then yields nothing, and the list-only path returns Ok(0) with no message. The JSON call uses different --path roots from the text listing, and I did not construct a case where only it fails.
