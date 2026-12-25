# Bugs: ref

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. "First report" is what the reader wrote, "defence" what the agent told to refute it answered, "reproduction" what an independent agent ran.


## `^` keeps the base's refinement type, so the refinement is silently violated

- id P94-B2, high, reproduced
- `stage2/compiler/infer_fuse_arith.kai:90`

**Impact.** A value that violates its refinement flows on as that refined type, with no static or run-time check.

**Cause.** synth_dim_pow returns ls.base, which is still TyRefineT, as the result type. synth_dim_mul_div applies unwrap_refines, so the return refinement gets checked there but not for `^`.

**First report.** `^` keeps the base's refinement type on its result, so the refinement is violated with no static or runtime check. Multiplication strips it with unwrap_refines at lines 167-179.

`type Small = Int where self < 10`, `fn sq(s: Small) : Small = s ^ 2`, then `sq(9)` compiles and prints 81 as a `Small`.

Evidence: Reproduced: `kai run` printed 81 with rc=0. ls.base comes from ty_split_dim, which preserves TyRefineT, and lines 89 and 118 return it unchanged.

**Defence (confirmed-by-running).** `fn sq(s: Small) : Small = s ^ 2` with sq(9) prints 81, rc=0. The control with `s * s` panics with 'refinement violated in `sq`'. So `^` lets a value that violates the refinement through silently. synth_dim_pow keeps ls.base without unwrap_refines. A grep of docs found no statement that this is intended.

**Reproduction.**

```
type Small = Int where self < 10
fn sq(s: Small) : Small = s ^ 2
fn main() : Unit / Console { print("#{sq(9)}") }
`kai run c.kai`. Expected: refinement violation. Actual: prints 81, rc=0. Control with `s * s`: `panic: refinement violated in `sq`` (predicate self < 10), rc=1.
```


## Refined parameters in protocol impl methods, and lambdas in impl bodies, are never checked

- id P196-B1, high, reproduced
- `stage2/compiler/refine_coerce.kai:256`

**Impact.** Invalid values enter code that is typed as refined. The documented runtime check on fn and lambda parameters is silently missing (soundness hole).

**Cause.** renf_decl (stage2/compiler/refine_coerce.kai:256-289) has no DImpl arm, so impl decls fall to `_ -> d`. Protocol lowering (driver_lower.kai) runs after this pass.

**First report.** renf_decl has no DImpl arm, so refined parameters of protocol impl methods are never checked on entry. Lambdas inside impl bodies are not walked either.

`impl Pos for Box { fn pos(self: Box, x: Int where x > 0) : Int = x }` called with a runtime -5 prints -5. A plain `fn plain(x: Int where x > 0)` given the same value panics with 'refinement violated'.

Evidence: Reproduced with installed kai 0.210.2: output was `-5`, then `panic: refinement violated in `plain``. The DImpl decls fall to `_ -> d` at line 288, and protocol lowering (driver_lower.kai:180) runs after this pass.

**Defence (confirmed-by-running).** With installed kai 0.210.2 the impl method printed -5 and the plain fn then panicked with 'refinement violated'. renf_decl has no DImpl arm, and the pass runs at core_front.kai:153 and driver_kinds.kai:361. I found no documented limitation in the refinements docs.

**Reproduction.**

```
main.kai:
protocol Pos { pos(self: Self, x: Int) : Int }
type Box = { v: Int }
impl Pos for Box { fn pos(self: Box, x: Int where x > 0) : Int = x }
fn plain(x: Int where x > 0) : Int = x
fn neg() : Int = 0 - 5
fn main() : Unit / Stdout {
  let b = Box { v: 1 }
  Stdout.print("#{pos(b, neg())}")
  Stdout.print("#{plain(neg())}")
}

`kai run main.kai`
Expected: panic `refinement violated` on the pos call.
Actual: prints -5, and only `plain` panics.
Second variant: an impl method body with `let g = (y: Int where y > 0) => y` and `g(x)` with x = -5 also prints -5.
```


## Regex entailment ignores non-ASCII class members and drops a requires check that should fail

- id P196-B2, high, reproduced
- `stage2/compiler/refine_entail.kai:473`

**Impact.** A precondition is elided as proven although it is false for accepted inputs, so a contract violation goes unnoticed.

**Cause.** mask_single and the range builder (stage2/compiler/refine_entail.kai:473-496) only represent code points below 128 and silently drop the rest, and the pattern is read byte by byte (util.kai char_at_or_zero). The looser class therefore looks like a subset of the stricter one.

**First report.** Non-ASCII members of a strict character class are dropped from the 128-bit mask (the pattern is read byte by byte), so a looser requires clause is treated as entailed and its assert removed.

`fn shout(s: String where matches ~r/^[a-zé]+$/) : String requires matches(s, ~r/^[a-z]+$/) = s` then `shout("é")` returns é instead of failing the requires.

Evidence: Reproduced with kai 0.210.2 (`import regexp.{matches}`): prints é, exit 0. mask_single returns an empty mask for code points >= 128 (475-477) and char_at_or_zero reads single bytes (util.kai:90-93). Negated classes and `.` also accept non-ASCII that the mask cannot represent.

**Defence (confirmed-by-running).** shout("é") printed é although the requires clause excludes it. The control with a non-entailed ASCII class panicked with 'requires violated', so the assert normally fires and was wrongly dropped here.

**Reproduction.**

```
main.kai:
import regexp.{matches}

fn shout(s: String where matches ~r/^[a-zé]+$/) : String requires matches(s, ~r/^[a-z]+$/) = s

fn main() : Unit / Stdout = Stdout.print(shout("é"))

`kai run main.kai`
Expected: `requires violated in shout`.
Actual: prints é, exit 0.
Control: the same function without the parameter refinement panics with `requires violated`.
```


## `^` accepts a String base and aborts at run time

- id P94-B1, medium, reproduced
- `stage2/compiler/infer_fuse_arith.kai:42`

**Impact.** An ill-typed program is accepted and crashes at run time. docs/grammar.md says `^` applies when the base is numeric.

**Cause.** synth_dim_pow (infer_fuse_arith.kai) never calls st_check_arith_string or any numeric check on the base.

**First report.** synth_dim_pow never rejects a String base. The typer accepts `^` on a String, unlike `+ - * /`.

`fn main() : Unit / Console { let x = "a" ^ 2
 print(x) }` compiles with no diagnostic and aborts at run time with `kai: type mismatch in ^`.

Evidence: Reproduced with kai 0.210.2, the version in the repo's VERSION file: `kai run` gave rc=1. synth_dim_pow (42-123) has no call to st_check_arith_string, and infer_ops.kai:911 adds no check. The control `"a" * "b"` is rejected at compile time.

**Defence (confirmed-by-running).** Installed kai 0.210.2: `"a" ^ 2` compiles with no diagnostic and aborts with `kai: type mismatch in ^` (rc=1). The control `"a" * "b"` is rejected at compile time. synth_dim_pow has no String check.

**Reproduction.**

```
fn main() : Unit / Console { let x = "a" ^ 2
  print(x) }
`kai run b.kai`. Expected: compile error (numeric operand required). Actual: compiles, then `kai: type mismatch in ^`, rc=1.
```


## A refined String passes the arithmetic operand check

- id P94-B3, medium, reproduced
- `stage2/compiler/infer_fuse_arith.kai:138`

**Impact.** An ill-typed program is accepted and crashes at run time.

**Cause.** st_check_arith_string matches only a bare TyString on split.base. ty_split_dim does not peel TyRefineT, and synth_dim_mul_div passes the unpeeled lt to the check.

**First report.** st_check_arith_string matches only a bare TyString, so a refined String passes the arithmetic check.

`type Name = String where string_length(self) > 0`, `fn f(s: Name) : Name = s * s` compiles and aborts at run time with `kai: type mismatch in *`.

Evidence: Reproduced with kai 0.210.2: rc=1 at run time and no compile error. Callers pass the unpeeled type (line 170, and infer_ops.kai:1052 for + and -), and ty_split_dim only peels TyDimT, so split.base is TyRefineT and takes `_ -> st`.

**Defence (confirmed-by-running).** A refined String `s * s` compiles and aborts with `kai: type mismatch in *`, and `s + s` aborts with `type mismatch in +`. A bare String `s * s` is rejected at compile time. st_check_arith_string matches only TyString after ty_split_dim, which does not peel TyRefineT.

**Reproduction.**

```
type Name = String where string_length(self) > 0
fn f(s: Name) : Name = s * s
fn main() : Unit / Console { print(f("a")) }
`kai run d.kai`. Expected: "arithmetic operator `*` requires a numeric operand, found `String`". Actual: compiles, then `kai: type mismatch in *`, rc=1.
```


## Refinement-alias pattern narrow is not lowered inside impl methods

- id P37-B3, medium, reproduced
- `stage2/compiler/desugar_refine_pred.kai:423`

**Impact.** A valid match in an impl method is rejected with a misleading diagnostic.

**Cause.** lower_narrow_decl (stage2/compiler/desugar_refine_pred.kai) has no DImpl arm. The comment on its DUnstable arm describes this same error as something to prevent, so the omission is not intended.

**First report.** lower_narrow_decl has no DImpl arm, so a refinement-alias pattern narrow inside an impl method is never lowered to a bind plus predicate guard.

With type Pos = Int where self > 0, `match self { p : Pos -> p ... }` inside an impl method fails with 'type-narrowing pattern `p : Int where <pred>` requires a union scrutinee, found `Int`'. The same match in a plain fn works.

Evidence: Reproduced with kai 0.210.2: narrow.kai and narrow_ctl.kai in <tmp>

**Defence (confirmed-by-running).** narrow.kai (impl method) fails with 'requires a union scrutinee, found Int', while narrow_ctl.kai (plain fn) runs and prints 1. lower_narrow_decl has no DImpl arm.

**Reproduction.**

```
`kai run narrow.kai`:
type Pos = Int where self > 0
protocol Mk {
  mk(self: Self) : Int
}
impl Mk for Int {
  fn mk(self: Int) : Int = match self {
    p : Pos -> p
    _ -> 0
  }
}
fn main() : Int / Console {
  Stdout.print(int_to_string(mk(1)))
  0
}
Expected: 1. Actual: rc=1, "type-narrowing pattern `p : Int where <pred>` requires a union scrutinee, found `Int`". Control with a plain fn prints 1.
```


## A two-variable requires is treated as single-variable, giving a false compile error at the call site

- id P199-B1, medium, reproduced
- `stage2/compiler/refinements.kai:553`

**Impact.** A valid program is rejected, and adding a refinement to a caller parameter breaks a call that otherwise compiles.

**Cause.** free_var_of_pred (stage2/compiler/refinements.kai:553-564) returns None both for no variable and for several. The outer binop reads the None from `x + y` as variable-free, takes m as the only variable, and classify_requires_clause returns CSLoose, which is a SevError.

**First report.** free_var_of_pred returns None both for 'no variable' and for 'more than one', so an enclosing binop takes the other side's variable as the unique one. The call is then reported as statically refuted when it should be a runtime check.

f(a: Int, b: Int, n: Int) requires a + b < n, called from g(x: Int, y: Int, m: Int where self > 0) as f(x, y, m). The expected result is CSRuntime. Instead x + y yields None, m becomes the 'only' variable, `m > 0` does not entail `x + y < m`, and a compile error 'caller refinement does not entail callee precondition' is issued.

Evidence: Lines 554-560: `None -> free_var_of_pred(b)` follows a None that line 556 produces for two distinct variables. classify_requires_clause (lines 494-503) turns a non-entailment into CSLoose, and call_site_check.kai:363 makes CSLoose a SevError. ECall operands also count as variable-free. Found by reading the code; not run.

**Defence (confirmed-by-running).** With installed kai 0.210.2, f requiring a + b < n called from g(x, y, m: Int where self > 0) as f(x, y, m) fails to compile: 'caller refinement `m > 0` does not entail callee precondition `a + b < n`'. No guard stops the None from two distinct variables falling through to the other operand (refinements.kai:559). Valid code is rejected.

**Reproduction.**

```
main.kai:
fn f(a: Int, b: Int, n: Int) : Int requires a + b < n = a + b

fn g(x: Int, y: Int, m: Int where self > 0) : Int = f(x, y, m)

fn main() : Unit / Stdout = Stdout.print("#{g(0 - 3, 0 - 3, 1)}")

`kai run main.kai`
Expected: -6 (runtime check, which holds).
Actual: error: call to `f`: caller refinement `m > 0` does not entail callee precondition `a + b < n`.
Control: removing `where self > 0` compiles and prints -6.
```


## ensures on `result` is elided when a parameter named `result` has the same refinement

- id P199-B2, medium, reproduced
- `stage2/compiler/refinements.kai:101`

**Impact.** A false postcondition is silently removed. It needs a parameter literally named `result`, so it is rare.

**Cause.** wrap_with_contracts (stage2/compiler/refinements.kai:40-66) passes the parameter predicates to the CkEnsures pass, and pred_entailed_by_params matches by written text although `result` in ensures is the return value.

**First report.** ensures predicates are dropped when they match a parameter's refinement, but in an ensures clause `result` is the body's value and shadows a parameter named `result`.

fn f(result: Int where self > 0) : Int ensures result > 0 = 0 - 1. The ensures assert is elided as entailed by the parameter, so f returns -1 with no contract violation.

Evidence: wrap_with_contracts passes the same param_preds to the CkEnsures pass (line 58). pred_entailed_by_params substitutes self with the param name and compares by written text (refine_entail.kai:48-65). The body value is bound as `result` at line 56. Found by reading the code; not run.

**Defence (confirmed-by-running).** With installed kai 0.210.2, fn f(result: Int where self > 0) : Int ensures result > 0 = 0 - 1 prints -1 with no violation. The control with the param renamed to r panics 'ensures violated'. It needs a param literally named result, so it is narrow, but the contract is silently dropped.

**Reproduction.**

```
main.kai:
fn f(result: Int where self > 0) : Int ensures result > 0 = 0 - 1

fn main() : Unit / Stdout = Stdout.print("#{f(5)}")

`kai run main.kai`
Expected: `ensures violated in f`.
Actual: prints -1, exit 0.
Control: renaming the parameter to x panics with `ensures violated`.
```


## Names inside `if` in an imported refinement alias predicate are captured by the importer's declarations

- id P202-B2, medium, reproduced
- `stage2/compiler/resolve_names.kai:666`

**Impact.** The imported type's check runs the user's unrelated function, so it can panic spuriously or accept invalid values. It only happens with predicate forms that are not walked, plus a name collision.

**Cause.** settle (stage2/compiler/resolve_names.kai:658-668) handles only EName, ECall, EBinop, EUnop, EField and EIndex. EIf and other forms fall to `_ -> e`, so their names are not resolved in the alias's home module.

**First report.** `settle` does not walk `if` (or other unlisted forms) in an imported refinement alias's predicate, so names inside are not resolved in the alias's home and can be captured by the user's declarations.

m.kai: `pub fn ok(n: Int) : Bool = n > 0` and `pub type Pos = Int where if true { ok(self) } else { false }`. main.kai: `import m.{Pos}`, `fn ok(n: Int) : Bool = n > 100`, `fn take(p: Pos) : Int = p`, main calls take(5). It panics with `refinement violated in take` because main's `ok` is called. With the predicate written as `ok(self)` it prints 5.

Evidence: Reproduced both variants with installed kai 0.210.2. settle (lines 658-668) handles EName, ECall, EBinop, EUnop, EField and EIndex, with `_ -> e` for EIf.

**Defence (confirmed-by-running).** The `if` predicate variant panics with `refinement violated in take` because main's `ok` is called. The `ok(self)` variant prints 5. docs/info/contracts.md:61-65 promises that an alias predicate sees what the declaring module sees and that its calls are never replaced. In a control with main's `ok` renamed, the `if` form fails to type-check by binding to core result.ok, so the name is not settled in m at all. settle() falls to `_ -> e` for EIf.

**Reproduction.**

```
m.kai:
pub fn ok(n: Int) : Bool = n > 0

pub type Pos = Int where if true { ok(self) } else { false }

main.kai:
import m.{Pos}

fn ok(n: Int) : Bool = n > 100

fn take(p: Pos) : Int = p

fn main() : Unit / Stdout = Stdout.print("#{take(5)}")

`kai run main.kai`
Expected: 5
Actual: panic: refinement violated in `take`, predicate: if true { ok(self) } else { false }.
Control: with the predicate written as `ok(self)` it prints 5.
```


## Functorial law-check synthesis treats a constructor with extra fields as a two-argument cons

- id P145-B1, medium, reproduced
- `stage2/compiler/law_checks.kai:300`

**Impact.** A valid Functorial impl is rejected with errors from generated code. No documented restriction on constructor shapes was found.

**Cause.** law_checks.kai CtS records no arity; lc_is_cons only tests for one element slot and one recursive slot, and lc_apply_cons emits `Ctor(a0, a1)`.

**First report.** Functorial law-check synthesis treats any constructor with one element slot and one recursive slot as a two-argument cons, even if it has other fields. lc_apply_cons then emits Ctor(a0, a1) with too few arguments.

A valid `type Chain[a] = Empty | Link(String, a, Chain[a])` with `impl Sequence for Chain` (protocol declared `: Functorial`) fails `kai check` with "wrong number of arguments to `Link`", coming from the generated checks, although the user wrote no check blocks.

Evidence: Reproduced with the installed kai 0.210.2 (not a build of this clone) on scratch file <tmp> "`Link` expects 3 argument(s), got 2". In source, CtS carries no arity and lc_is_cons tests only lc_len(es) == 1 and lc_len(rs) == 1.

**Defence (confirmed-by-running).** Ran kai check on tmp/p145/arity.kai with installed kai 0.210.2, the same version as the clone's VERSION: '`Link` expects 3 argument(s), got 2'. In the source, lc_shape_of_variant records only element and recursive positions, lc_is_cons does not check total arity, and lc_apply_cons always emits two arguments. No guard exists. It only affects Functorial impls on constructors with extra fields, but it rejects a valid program.

**Reproduction.**

```
arity.kai:
protocol Sequence[s: Shape] : Functorial {
  map(xs: s[Int], f: (Int) -> Int) : s[Int]
  foldl(xs: s[Int], init: Int, f: (Int, Int) -> Int) : Int
}

type Chain[a] = Empty | Link(String, a, Chain[a])

impl Sequence for Chain {
  fn map(xs: Chain[Int], f: (Int) -> Int) : Chain[Int] = match xs {
    Empty -> Empty
    Link(s, h, t) -> Link(s, f(h), map(t, f))
  }
  fn foldl(xs: Chain[Int], init: Int, f: (Int, Int) -> Int) : Int = match xs {
    Empty -> init
    Link(_, h, t) -> foldl(t, f(init, h), f)
  }
}

pub fn main() : Unit / Console = print("ok")

`kai check arity.kai`: expected to pass (laws synthesized or skipped); actual: repeated `error: wrong number of arguments to `Link`` ... `expects 3 argument(s), got 2`, pointing at lines of the impl although the user wrote no checks.
```


## Contract clause combined with a case-arm fn body panics the compiler

- id P208-B2, medium, reproduced
- `stage2/compiler/surface_lower.kai:140`

**Impact.** Compiler panic when two documented features (contracts and case-led bodies) are combined, with no location.

**Cause.** stage2/compiler/surface_lower.kai: the SfContract arm of sfl_fn_body calls sfl_expr(inner), and sfl_expr panics on SfCaseBlock instead of lowering it as a fn body.

**First report.** A function with a contract clause and a case-arm body panics the compiler: the SfContract arm calls sfl_expr on the inner body, and sfl_expr panics on SfCaseBlock.

`fn f(n: Int) : Int\n  requires n >= 0\n{\n  case 0 -> 1\n  case k -> k\n}` with a main that calls f(1): `kai check` prints 'panic: surface_lower: case-block outside a fn body' instead of compiling or reporting a diagnostic.

Evidence: Reproduced with kai 0.210.2 (scratchpad/audit/tmp/r208/req.kai). The same requires clause with a `match` body compiles. Line 140 passes `inner` to sfl_expr and line 242 panics on SfCaseBlock.

**Defence (confirmed-by-running).** A function with `requires n >= 0` and a case-arm body makes `kai check` print 'panic: surface_lower: case-block outside a fn body'. The same contract with a `match` body compiles. sfl_fn_body passes the contract's inner body to sfl_expr, which panics on SfCaseBlock.

**Reproduction.**

```
req.kai:
fn f(n: Int) : Int
  requires n >= 0
{
  case 0 -> 1
  case k -> k
}
fn main() : Unit / Console = print(int_to_string(f(1)))

`kai check req.kai`. Expected: compiles (or a located diagnostic). Actual: 'panic: surface_lower: case-block outside a fn body', rc=1. Control: the same function with `match n { 0 -> 1  k -> k }` passes.
```


## [low, confirmed once] stage2/compiler/refine_entail.kai:352

The escapes \f and \v are masked as the letters 'f' and 'v', while the regex engine reads them as form feed and vertical tab (stdlib/regexp/syntax.kai rx_escape_char).

`fn f(s: String where matches ~r/^\f$/) : String requires matches(s, ~r/^[a-z]$/) = "accepted"` called with "\u{0c}" returns accepted. The requires clause should panic.

Evidence: Reproduced with kai 0.210.2: prints `accepted`, exit 0. Lines 352 and 375 fall back to mask_single(c), and syntax.kai maps 'f' to int_to_char(12) and 'v' to int_to_char(11).

Defence (confirmed-by-running): f("\u{0c}") printed 'accepted'. The parameter refinement ~r/^\f$/ accepts form feed, while the mask reads \f as the letter f and so entails [a-z].
