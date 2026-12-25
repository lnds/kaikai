# Bugs: typ

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. "First report" is what the reader wrote, "defence" what the agent told to refute it answered, "reproduction" what an independent agent ran.


## Effect soundness hole: two rows with the same flexible tail and different labels unify, and one effect is silently lost

- id P112-B3, high, reproduced
- `stage2/compiler/infer_unify_rows.kai:363`

**Impact.** A type-correct program performs an effect that is absent from its declared row and aborts at runtime. The original report had not established that source code can reach this; it can.

**Cause.** infer_unify_rows.kai bind_open_tails: when a_id == b_id and there are leftover labels, r is bound to r_for_a and then bound again to r_for_b. subst_row_extend overwrites unconditionally and the occurs checks only look at the fresh tail, so unification succeeds and one side loses the other's label.

**First report.** bind_open_tails with the same flexible tail on both sides and different leftover labels binds that variable twice, the second write overwriting the first, and reports success.

unify_row(<A | r>, <B | r>) with r flexible: r := <B | fr> is written, then r := <A | fr> overwrites it, so the rows end as <A, A | fr> and <B, A | fr>; the requirement for B is lost instead of the unification failing.

Evidence: Traced from code, not run. The a_id == b_id shortcut (356) applies only when both leftovers are empty; the occurs checks (366, 370) see only the fresh tail; subst_row_extend does an unconditional array_set (infer_row_kinds.kai:1023). Whether a source program reaches this shape was not established.

**Defence (confirmed-by-running).** With k: (() -> Unit / A + e, () -> Unit / B + e) -> Unit, `[x, y]` is accepted, although the closed-row control (A vs B) is rejected. After `let z = pick(x, y)` with `pick(x: t, y: t) : t = y`, `run_a(z)` with run_a expecting `() -> Unit / A` also type-checks, although z is y, which performs B; `run_a(y)` alone is rejected. So the type system loses the B requirement. My run did not crash because an outer B handler was in place.

**Reproduction.**

```
s.kai:
effect Aa {
  a() : Unit
}
effect Bb {
  b() : Unit
}

fn nil_fn[e]() : Option[() -> Unit / e] = None

fn wa[e](x: Option[() -> Unit / e]) : (() -> Unit / Aa + e, () -> Unit / Bb + e) =
  (() => Aa.a(), () => Bb.b())

fn second[t](x: t, y: t) : t = y

fn only_a(f: () -> Unit / Aa) : Unit / Stdout =
  handle { f() } with Aa {
    a(resume) -> {
      println("a handled")
      resume(())
    }
  }

fn main() : Unit / Stdout {
  let (p, q) = wa(nil_fn())
  let s = second(p, q)
  only_a(s)
  println("end")
}

Expected: `kai check s.kai` rejects only_a(s), since s may be q, which performs Bb.
Actual: `kai check` passes (0/0 checks passed); `kai run s.kai` aborts with `kai: effect not handled in fiber: Bb`.
Control: replacing `let s = second(p, q)` with `let s = q` is correctly rejected (expected () -> Unit / Aa, found () -> Unit / Bb + ?e).
```


## Out-of-range Int32/UInt32 annotated literals wrap silently

- id P148-B1, high, reproduced
- `stage2/compiler/lit_mint.kai:93`

**Impact.** Wrong numeric values with no diagnostic. The lit_mint.kai header promises a fold-time error, not a wrap.

**Cause.** mint_int (stage2/compiler/lit_mint.kai:93-94) calls mk_fixed for TyInt32 and TyUInt32 without a range check, while TyByte goes through mint_byte, which checks. The report's side claim about a missing negative check for unsigned targets is wrong: negate_minted rejects negative literals for Byte, UInt32 and UInt64.

**First report.** mint_int does no range check for Int32/UInt32 (nor a negative check for unsigned targets on this path), so an out-of-range annotated literal wraps silently. The header at line 11 promises a fold-time error.

`let x : Int32 = 5000000000` compiles and prints 705032704. `let x : UInt32 = 5000000000` prints the same.

Evidence: Executed with installed kai 0.210.2, matching the repo VERSION; no diagnostic, only unrelated linker warnings.

**Defence (confirmed-by-running).** Installed kai 0.210.2: `let x : Int32 = 5000000000` and the UInt32 form both print 705032704 with no diagnostic. mint_int calls mk_fixed with no range check.

**Reproduction.**

```
a.kai: fn main() : Unit / Stdout = {
  let x : Int32 = 5000000000
  let y : UInt32 = 5000000000
  let z : Int32 = 2147483648
  print("#{x}")
  print("#{y}")
  print("#{z}")
}
`kai run a.kai`. Expected: a range error for each literal. Actual: no error, prints 705032704, 705032704, -2147483648. Controls: `let x : Byte = 300` gives 'Byte literal out of range 0..255'; `let x : Int32 = 99999999999999999999` errors; `let x : UInt32 = -1` errors.
```


## Vec match: a spread arm with a fixed prefix counts as covering every non-empty Vec

- id P91-B1, medium, reproduced
- `stage2/compiler/infer_env_exhaust.kai:397`

**Impact.** A non-exhaustive Vec match passes the compiler and traps at run time. It is a safe trap, not memory unsafety.

**Cause.** vec_match_validate (stage2/compiler/infer_env_exhaust.kai, about line 397) accepts `[]` plus any spread arm. pat_is_spread_list ignores how many head patterns the arm has, and the Vec path has no matrix exhaustiveness check.

**First report.** vec_match_validate counts any spread arm as covering all non-empty Vecs, whatever its fixed prefix length. vec_match_build then turns the last arm into an unconditional else, and no matrix check runs on the Vec path.

`match xs { [] -> 0  [a, b, ..._] -> a + b }` with `xs: Vec[Int] = [7]` is accepted at compile time and traps at run time with `kai: trap: index 1 out of range (len=1)`. It should be rejected as non-exhaustive.

Evidence: Reproduced with installed kai 0.210.2 (kai run). pat_is_spread_list (lines 881-890) ignores the head patterns. vm_chain in vec_surface.kai makes the last arm the bare else. The same arms on a [Int] list are correctly rejected ('no arm covers `[_]`') because check_exhaustive_matrix backs up the list path.

**Defence (confirmed-by-running).** Ran installed kai 0.210.2 in scratch. `[] -> 0  [a, b, ..._] -> a + b` on Vec [7] compiles and traps 'index 1 out of range (len=1)'. With the arms reversed (`[a, b, ..._]` first, `[] -> 100` last) it silently prints 100 for [7], a wrong answer with no trap. pat_is_spread_list ignores the fixed prefix length and vm_chain makes the last arm a bare else; no guard or other check intervenes on the Vec path.

**Reproduction.**

```
a.kai:
fn f(xs: Vec[Int]) : Int = match xs {
  [] -> 0
  [a, b, ..._] -> a + b
}
fn main() : Unit / Console { print("#{f([7])}") }
`kai run a.kai`. Expected: compile error, non-exhaustive. Actual: compiles, then `kai: trap: index 1 out of range (len=1)`, rc=1. Control with `xs: [Int]`: `kai check` rejects with "non-exhaustive match: no arm covers `[_]`".
```


## A shape application in a function-type parameter is rejected as shape composition

- id P102-B1, medium, reproduced
- `stage2/compiler/infer_name_collisions.kai:1179`

**Impact.** A valid shape-polymorphic higher-order signature is rejected with a misleading diagnostic.

**Cause.** In infer_name_collisions.kai (about lines 1178-1179), TyFn parameters are walked with validate_shape_refs_te_list, the walker for shape-application arguments, which flags any shape-headed TyParam. They should use validate_shape_refs_te_composition.

**First report.** Shape formation treats the parameters of a function type as arguments of a shape application. TyFn parameters go through validate_shape_refs_te_list, which flags any shape-headed TyParam as composition.

'fn app[s: Shape](f: (s[Int]) -> Int, xs: s[Int]) : Int = f(xs)' is rejected with "shape composition `s[t[..]]` is not supported: `s` is a shape variable and may not stand under another shape application", although there is no nesting. Line 1178-1179 should walk ps with validate_shape_refs_te_composition.

Evidence: Reproduced with installed kai 0.210.2 `kai check` on that file in the audit tmp folder: exit 1, error at a.kai:1:22. The code at lines 1178-1179 in the audited tree routes TyFn ps to the te_list function (1189-1227).

**Defence (confirmed-by-running).** Ran installed kai 0.210.2 check in the audit tmp folder. 'fn app[s: Shape](f: (s[Int]) -> Int, xs: s[Int]) : Int = f(xs)' fails with the shape composition error at 1:22, and the control without the function-typed parameter passes. By reading, the TyFn arm sends ps to validate_shape_refs_te_list, which treats each shape-headed TyParam as an argument under a shape application. No guard prevents it, and a valid program is rejected.

**Reproduction.**

```
fn app[s: Shape](f: (s[Int]) -> Int, xs: s[Int]) : Int = f(xs)
fn main() : Unit / Console { print("ok") }
`kai check e.kai`. Expected: accepted. Actual: "error: shape composition `s[t[..]]` is not supported: `s` is a shape variable and may not stand under another shape application" at 1:22, rc=1. Controls with `(Int) -> Int` or `(Int) -> s[Int]` check cleanly.
```


## A record pattern against a non-record type passes the typer, then the compiler panics

- id P103-B1, medium, reproduced
- `stage2/compiler/infer_patterns.kai:348`

**Impact.** A type error surfaces as an internal compiler panic, and `kai typecheck` reports success.

**Cause.** check_record_pattern (infer_patterns.kai, about line 323-350) sends every type other than TyCon or TyVarT, and TyCon when rec_pick returns None, to check_unknown_pfields, which emits no diagnostic.

**First report.** A record pattern against a non-record type is accepted by the typer without any diagnostic. check_record_pattern falls to check_unknown_pfields for any other type, and also when rec_pick returns None at line 339.

`fn main() : Unit / Stdout { let { a } = 5\n Stdout.print("ok") }` passes `kai typecheck` with only an unused-binding warning, and `kai build` then dies with `panic: record pattern field `a` has no resolved slot at 2:9`. `match 5 { { a: _, b: _ } -> ... }` and `match "s" { { a: 1 } -> ...  _ -> ... }` also typecheck with exit 0.

Evidence: Reproduced with installed kai 0.210.2 (same as the repo VERSION) on scratch files under audit/tmp/p103.

**Defence (confirmed-by-running).** Ran installed kai on scratch files in audit/tmp/def103. `let { a } = 5` and the match of `{ a: _, b: _ }` on 5 and of `{ a: 1 }` on a String all pass `kai typecheck` with exit 0. `kai build` then panics with "record pattern field `a` has no resolved slot". The control, a real record with a wrong field, gives the proper 'no field' diagnostic. In check_record_pattern the `_` arm and the rec_pick None arm go to check_unknown_pfields, which checks subpatterns against TyAny and pushes no diagnostic. No later pass gave a diagnostic. It fails at build, and no case produced a binary.

**Reproduction.**

```
g.kai:
fn main() : Unit / Stdout { let { a } = 5
  Stdout.print("ok") }
`kai typecheck g.kai` gives rc=0 with only an unused-binding warning. `kai build g.kai` and `kai check g.kai` give `panic: record pattern field `a` has no resolved slot at 1:35`, rc=1. The same happens for `match 5 { { a: _, b: _ } -> 1 }` and `match "s" { { a: 1 } -> 1  _ -> 2 }`: typecheck rc=0, then run or check panics. Expected: a type error.
```


## Effect labels with a dimensioned type argument never match

- id P112-B1, medium, reproduced
- `stage2/compiler/infer_unify_rows.kai:1113`

**Impact.** Valid programs that combine units with parameterised effects are rejected, with a self-contradictory diagnostic.

**Cause.** ty_eq_shape (infer_unify_rows.kai, about line 1113) has no TyDimT arm. The fallback requires scalar_rank >= 0, and scalar_rank is -1 for TyDimT.

**First report.** ty_eq_shape has no TyDimT arm, so two identical dimensioned types never compare equal and effect labels with a unit argument never match.

`unit m` / `effect Sink[t] { put(x: t) : Unit }` / `fn emit(x: Real<m>) : Unit / Sink[Real<m>] = Sink.put(x)` is rejected with 'effect not handled: Sink[Real<m>]' although the declared row contains it (the diagnostic prints 'enclosing row: Sink[Real<m>]'). The same program with plain Real checks cleanly.

Evidence: Reproduced with installed kai 0.210.2 `kai check`; files in <tmp> (c_plain.kai passes, c_dim.kai fails). In code, the `_` arm requires scalar_rank(ax) >= 0 and scalar_rank returns -1 for TyDimT (infer_glue.kai:318-332); labels_args_unify reaches it through ty_unifiable_shallow.

**Defence (confirmed-by-running).** My own copy run with `kai check` (0.210.2): c_dim.kai is rejected with 'effect not handled: Sink[Real<m>]' while the enclosing row lists it, and c_plain.kai passes. ty_eq_shape has no TyDimT arm and scalar_rank returns -1 for it; no guard found.

**Reproduction.**

```
unit m
effect Sink[t] { put(x: t) : Unit }
fn emit(x: Real<m>) : Unit / Sink[Real<m>] = Sink.put(x)
fn main() : Unit / Stdout { Stdout.print("ok") }
`kai check i.kai`. Expected: clean. Actual: "error: effect not handled: Sink[Real<m>]" with note "enclosing row: Sink[Real<m>]", rc=1. The same program with plain Real checks cleanly.
```


## Contested bare effect name in a type body or effect operation signature is not reported

- id P52-B1, medium, reproduced
- `stage2/compiler/effect_scope.kai:530`

**Impact.** An ambiguous declaration is accepted. If it is used, the user gets a misleading type mismatch instead of the ambiguity error. No wrong runtime behaviour observed.

**Cause.** eschk_decl (stage2/compiler/effect_scope.kai) has no DType or DEffect arm and falls to `_ -> acc`, although eschk_segmented documents an error for every contested bare effect name of the root file.

**First report.** eschk_decl has no DType or DEffect arm, so a contested bare effect name in a type body or an effect operation signature is never reported as an error.

ea.kai and eb.kai each declare `pub effect Emit`; the root imports both and declares `type T = { f: (Int) -> Unit / Emit }` or `effect Other { go(k: (Int) -> Unit / Emit) : Unit }`. `kai check` exits 0 with only a warning. The same row on a fn signature is the error "bare name 'Emit' is exported by multiple modules".

Evidence: Reproduced with installed kai 0.210.2 (matches VERSION). eschk_decl (502-531) falls to `_ -> acc` for those declarations, although the doc of eschk_segmented promises every contested bare effect name of the root file.

**Defence (confirmed-by-running).** With installed kai 0.210.2, a contested bare Emit in a type body and in an effect operation signature gives only the warning and `kai check` exits 0. The same row on a fn signature is an error with exit 1. eschk_decl has no DType or DEffect arm.

**Reproduction.**

```
ea.kai:
#[doc("m")]

#[doc("e")]
pub effect Emit {
  emit_ea() : Unit
}
eb.kai is the same with emit_eb. t.kai:
import ea
import eb

type T = { f: (Int) -> Unit / Emit }

fn main() : Int = 0
o.kai replaces the type with `effect Other {\n  go(k: (Int) -> Unit / Emit) : Unit\n}`. Expected for `kai check`: error "bare name 'Emit' is exported by multiple modules". Actual: rc=0 with only a warning for both. The same row on a fn signature errors with rc=1. Filling T.f with a function of row ea.Emit or eb.Emit fails with "type mismatch in record field 'f'" in both cases.
```


## An import used only inside a nested interpolation is reported unused

- id P82-B1, medium, reproduced
- `stage2/compiler/import_uses.kai:627`

**Impact.** False unused-import warning; following it breaks the build.

**Cause.** iu_hole_next (stage2/compiler/import_uses.kai, around line 627) skips a string literal inside a hole with iu_inner_end, including that string's own #{...} holes, so names used there are never counted.

**First report.** A name used only inside a nested interpolation is not counted, so its import is reported unused. iu_hole_next skips a string inside a hole whole, including that string's own `#{...}` holes.

main.kai: `import n.m`, `fn f(s: String) : String = s`, `Stdout.print("#{f("#{m.g(1)}")}")`. `kai check` prints `warning: unused import `m`` although m.g is called; following the advice breaks the build.

Evidence: Reproduced with the installed kai 0.210.2 in scratchpad/audit/tmp/p82-25930. Nested interpolation is legal and used in examples (examples/sugars/kinds_module_lit_interp.kai:23). Note: running kai check also wrote build cache files under ~/Library/Caches/kai, outside the audit folder.

**Defence (confirmed-by-running).** Reproduced with installed kai 0.210.2 in audit/tmp/def82/b1: `warning: unused import `m`` although m.g is called inside a nested interpolation. iu_hole_next skips the inner string whole via iu_inner_end, and no other path counts it. Following the warning would break the build.

**Reproduction.**

```
n/m.kai: #[doc("g")] pub fn g(x: Int) : String = "#{x}". main.kai: 'import n.m', 'fn f(s: String) : String = s', 'fn main() : Unit / Stdout = Stdout.print("#{f("#{m.g(1)}")}")'. kai check main.kai. Expected: no warning. Actual: 'warning: unused import `m`' while kai run prints 1. After deleting the import line, kai check fails with 'error: cannot find `m` in this scope'.
```


## derive(Eq) is rejected when a field's type itself carries a #[derive(...)]

- id P190-B1, medium, reproduced
- `stage2/compiler/protos_derive_check.kai:1017`

**Impact.** A valid program is rejected with a misleading diagnostic whenever a plain data field type has any derive.

**Cause.** type_decls (stage2/compiler/protos_derive_check.kai:1017-1027) has no DDerive arm, so a derived type is missing from env.types and plain_data_eq returns false for it.

**First report.** type_decls has no DDerive arm. In the pre-expansion derive validator, any type carrying a #[derive(...)] is missing from env.types, so plain_data_eq returns false for it.

'#[derive(Show)] type C = C1 | C2' followed by '#[derive(Eq)] type A = A1(C)' is rejected with: cannot derive `Eq` for `A`: variant `A1` field #0 has type `C` which has no `impl Eq for C`. The same program without the derive(Show) on C compiles and prints y.

Evidence: Reproduced with installed kai 0.210.2, and the clone's source has the same gap (lines 1017-1027 reach DDerive only through '_', which drops it). A #[doc]-wrapped C works. The negative fixtures derive_eq_no_field_eq and derive_eq_nested_no_field_eq use function-holding types, so they do not pin this behaviour.

**Defence (confirmed-by-running).** With installed kai 0.210.2, the program with #[derive(Show)] on C and #[derive(Eq)] on A is rejected ('type C which has no impl Eq for C'). Removing the derive(Show) line makes it compile and print y. type_decls has no DDerive arm, so the wrapped type falls to '_' and is dropped. This is a false rejection of a valid program.

**Reproduction.**

```
main.kai:
#[derive(Show)]
type C = C1 | C2

#[derive(Eq)]
type A = A1(C)

fn main() : Unit / Stdout = if A1(C1) == A1(C1) { Stdout.print("y") } else { Stdout.print("n") }

`kai run main.kai`
Expected: y
Actual: error at 4:1: cannot derive `Eq` for `A`: variant `A1` field #0 has type `C` which has no `impl Eq for C` in this compilation unit (exit 1).
Control: without the derive(Show) line it prints y.
```


## A selective import of a derived sum type does not pick its constructors

- id P205-B1, medium, reproduced
- `stage2/compiler/scope_view.kai:611`

**Impact.** A spurious type error after adding a derive to an imported sum whose constructor names collide with another module's.

**Cause.** fv_sum (stage2/compiler/scope_view.kai:611-617) unwraps only DDoc and DAttr, not DDerive, DUnstable or DConstructor (compare decl_transparent_inner in ast_decl.kai:421-430). Only the derive case was run.

**First report.** fv_sum unwraps only DDoc and DAttr, so a sum type wrapped by DDerive is not recorded and a selective import of it does not pick its constructors. DUnstable and DConstructor also fall to `_ -> acc`.

lib.kai has `#[derive(Show)] pub type Shape = Circle(Int) | Sq`, other.kai has `pub type Zed = Circle(Int) | Pa(Int)`, and main.kai has `import lib.{Shape, Plain}`, `import other`, `fn pick(s: Shape) : Int = 1`, `pick(Circle(1))`. The result is a type mismatch, expected (Shape) -> Int, found (Zed). Removing the derive line makes it compile and print 1.

Evidence: Reproduced with the installed kai 0.210.2 in scratch directory audit/tmp/p205/t1. fv_sum (lines 611-617) does not use decl_transparent_inner (ast_decl.kai:420-430), which covers DDerive, DUnstable and DConstructor. Only the derive case was run.

**Defence (confirmed-by-running).** Reproduced with installed kai 0.210.2 (same as VERSION) in scratchpad/audit/tmp/p205def. With `#[derive(Show)]` on Shape, `import lib.{Shape, Plain}`, `import other`, `let a = Circle(1); pick(a)` fails with expected (Shape) -> Int, found (Zed); without the derive it prints 1. Correction to the report: the direct form `pick(Circle(1))` prints 1 even with the derive, because the expected type picks the sum, so the failure needs the constructor in a position with no expected type. fv_sum unwraps only DDoc and DAttr, not through decl_transparent_inner. The DUnstable and DConstructor cases are by reading only.

**Reproduction.**

```
lib.kai:
#[derive(Show)]
pub type Shape = Circle(Int) | Sq

pub type Plain = Pa(Int) | Pb

other.kai:
pub type Zed = Circle(Int) | Pa(Int)

main.kai:
import lib.{Shape, Plain}
import other

fn pick(s: Shape) : Int = 1

fn main() : Unit / Stdout = {
  let a = Circle(1)
  println("#{pick(a)}")
}

`kai run main.kai`
Expected: 1
Actual: error: type mismatch in function call, expected (Shape) -> Int, found (Zed) -> ?t2.
Control: without the derive line it prints 1. Note: with Plain = P1 | P2 (no `Pa` overlap with other.kai) the derived version also printed 1, so the overlap is part of the trigger.
```


## Unknown unit in a lambda parameter annotation is accepted

- id P115-B1, medium, reproduced
- `stage2/compiler/infer_unit_validate.kai:340`

**Impact.** An undeclared unit is accepted silently and later produces a misleading type error.

**Cause.** infer_unit_validate.kai: the arm `ELambda(_, b) -> validate_unit_refs_expr(b, ...)` ignores the parameter type annotations.

**First report.** Unit validation skips lambda parameter type annotations: the ELambda arm walks only the body.

`let f = (x: Real<bogusunit>) => x` with no `unit bogusunit` passes `kai check`. Calling `f(1.0)` then gives a confusing 'type mismatch: expected (Real<bogusunit>) -> Real<bogusunit>' instead of 'unknown unit'.

Evidence: Reproduced with installed kai 0.210.2. The control `fn g(x: Real<bogusunit>)` is rejected with 'unknown unit `bogusunit`'.

**Defence (confirmed-by-running).** With kai 0.210.2, a lambda annotated Real<bogusunit> passes check; calling it gives the confusing type mismatch; the same annotation on a fn parameter is rejected with 'unknown unit'. The ELambda arm walks only the body.

**Reproduction.**

```
l.kai:
fn main() : Unit / Stdout {
  let f = (x: Real<bogusunit>) => x
  println("ok")
}
`kai check l.kai`: expected `unknown unit `bogusunit``; actual: passes (0/0 checks passed).
Adding `println("#{f(1.0)}")` instead gives `type mismatch in function call ... expected: (Real<bogusunit>) -> Real<bogusunit>, found: (Real) -> ?t2`.
Control `fn g(x: Real<bogusunit>) : Int = 1` is rejected with `unknown unit`.
```


## A const inherits the previous declaration's home module, so multi-home units resolve wrongly

- id P118-B1, medium, reproduced
- `stage2/compiler/kind_resolve.kai:724`

**Impact.** A valid program is rejected, and whether it is accepted depends on declaration order.

**Cause.** kind_resolve.kai rk_decl_home has no DConst arm (decl_home_hint_reset has one), so `_ -> cur` keeps the imported module as home.

**First report.** rk_decl_home has no DConst arm (nor DTest, DBench, DCheck, DProtocol and others), so such a declaration inherits the previous declaration's home module. Its unit symbols then resolve against the wrong module when the name is declared by several modules.

metric.kai declares `pub unit tock`. main.kai has `import metric`, `unit tock`, then `const K : Real<tock> = 2.5<tock>` before any fn, then `fn ratio() : Real = K / 1.0<tock>`. The valid program is rejected with 'type mismatch in return type of ratio ... found: Real<metric::tock/main::tock>'. Moving the const below a root fn makes it check.

Evidence: Reproduced with installed kai 0.210.2 (`kai check`); files are in <tmp> (main.kai fails, ctl.kai passes). decl_home_hint_reset (modules_homes.kai:45) handles DConst; the copy falls to `_ -> cur`.

**Defence (confirmed-by-running).** Ran installed kai 0.210.2, matching the clone version, on a copy of the three files in audit/tmp/def118. main.kai is rejected with 'found: Real<metric::tock/main::tock>' and ctl.kai checks. The code path matches: rk_decl_home has no DConst arm, so the const inherits the previous home. The same gap for DTest, DBench, DCheck and DProtocol was read, not run.

**Reproduction.**

```
metric.kai:
pub unit tock

main.kai:
import metric

unit tock

const K : Real<tock> = 2.5<tock>

fn ratio() : Real = K / 1.0<tock>

fn main() : Unit / Stdout {
  println("#{ratio()}")
}

Expected: `kai check main.kai` passes and the program prints 2.5.
Actual: `type mismatch in return type of ratio ... found: Real<metric::tock/main::tock>`.
Control ctl.kai, identical but with `fn first() : Int = 1` before the const, passes and prints 2.5.
```


## #[doc] on a generic pub fn bypasses the check for non-pub protocols exposed in type-parameter bounds

- id P193-B1, medium, reproduced
- `stage2/compiler/parse_decls.kai:149`

**Impact.** The privacy leak diagnostic for bounds is skipped on every documented generic pub fn, and #[doc] is mandatory on pub symbols, so in practice the check rarely runs. Non-conforming public APIs compile.

**Cause.** fn_bounds_seed (stage2/compiler/parse_decls.kai, around lines 143-153) matches DFn and unwraps DAttr but not DDoc, so a documented fn gets no FnBoundsRec for the check in pub_access.kai to read.

**First report.** A #[doc] generic fn loses its entry in the fn-bounds side table: fn_bounds_seed unwraps DAttr but not DDoc. The privacy leak check for tparam bounds (pub_access.kai:513-569) therefore skips it.

`protocol Sneaky { sn(x: Self) : Int }` followed by `#[doc("d")] pub fn g[t: Sneaky](x: t) : Int = sn(x)` passes `kai check` with no privacy error. The same file without the #[doc] line fails with "pub fn `g` exposes non-pub protocol `Sneaky`". Since every pub symbol is expected to carry #[doc], the check is usually bypassed.

Evidence: Reproduced with installed kaikai 0.210.2 in audit/tmp/p193/b (doc.kai vs nodoc.kai). In the source, the match arms in fn_bounds_seed are DFn, DAttr and `_ -> bacc`, while parse_attrs.kai:229 wraps documented decls in DDoc. Call-site bound enforcement still works with #[doc], so only consumers of the side table are affected.

**Defence (confirmed-by-running).** Ran installed kai 0.210.2 on copies in audit/tmp/p193-def. nodoc.kai fails with 'pub fn `g` exposes non-pub protocol `Sneaky`', while doc.kai, identical but with #[doc], passes `kai check`. fn_bounds_seed (parse_decls.kai:149-157) unwraps DAttr but not DDoc, whereas the parallel surface_bounds_of in fn_index.kai does unwrap DDoc. No other guard caught it.

**Reproduction.**

```
d1.kai:
'''
protocol Sneaky { sn(x: Self) : Int }

#[doc("d")]
pub fn g[t: Sneaky](x: t) : Int = sn(x)

fn main() : Unit = ()
'''
`kai check d1.kai`
Expected: ``error: pub fn `g` exposes non-pub protocol `Sneaky` ``. Actual: `0/0 checks passed`, rc=0. The same file without the #[doc] line (d0.kai) gives that error with rc=1.
```


## A protocol call with no impl inside region { } compiles and panics at run time

- id P184-B1, medium, reproduced
- `stage2/compiler/protos_calls.kai:938`

**Impact.** A missing impl is not diagnosed at compile time; the program panics at run time.

**Cause.** validate_resolved_kind (stage2/compiler/protos_calls.kai, around lines 875-944) has no ERegionBlk arm and falls to `_ -> errs`, so the post-rewrite coherence check never visits region bodies.

**First report.** The post-rewrite coherence check never descends into region blocks (validate_resolved_kind ends in '_ -> errs'), so a call with no impl inside 'region { }' compiles.

protocol Sh { sh(x: Self) : String }
type T = T(Int)
fn main() : Unit / Stdout { let s = region { sh(T(1)) }
 Stdout.print(s) }
builds with no diagnostic and the binary dies with 'panic: no impl of Sh.sh for runtime head 34'. Expected the compile error 'no impl of `Sh` for type `T`'.

Evidence: Reproduced with the installed kai 0.210.2. The same program without 'region' is rejected at compile time. ERegionBlk has no arm in lines 884-938. EIntrinsic and ESurface also have none (not reproduced).

**Defence (confirmed-by-running).** With the installed kai, 'region { sh(T(1)) }' with no impl builds with no diagnostic and the binary dies with 'panic: no impl of Sh.sh for runtime head 34'. The control without region is rejected at compile time. validate_resolved_kind has no ERegionBlk arm, and I saw no other check that caught it.

**Reproduction.**

```
r1.kai:
'''
protocol Sh { sh(x: Self) : String }
type T = T(Int)
fn main() : Unit / Stdout {
  let s = region { sh(T(1)) }
  Stdout.print(s)
}
'''
`kai build r1.kai -o r1 && ./r1`
Expected: compile error ``no impl of `Sh` for type `T` ``. Actual: builds with no diagnostic; running prints `panic: no impl of Sh.sh for runtime head 34`, rc=1. Without `region` the compile error appears. With an impl, the region version prints ok.
```


## A protocol call with no impl in a const initialiser is not diagnosed

- id P184-B2, medium, reproduced
- `stage2/compiler/protos_calls.kai:643`

**Impact.** A missing impl in a const is reported only as a run-time panic.

**Cause.** validate_resolved_decls (stage2/compiler/protos_calls.kai, around lines 634-644) validates only DFn, DTest, DBench and DCheck. DConst falls to `_ -> errs`.

**First report.** validate_resolved_decls rewrites nothing for const bodies in its check: DConst falls into '_ -> errs', although resolve_protocol_calls_decl (line 182) rewrites it. A missing impl in a const initialiser is not diagnosed.

protocol Sh { sh(x: Self) : String }
type T = T(Int)
const K : String = sh(T(1))
fn main() : Unit / Stdout = Stdout.print(K)
builds with no diagnostic and panics at run time with 'no impl of Sh.sh for runtime head 34'.

Evidence: Reproduced with the installed kai 0.210.2. Lines 634-644 match only DFn, DTest, DBench and DCheck.

**Defence (confirmed-by-running).** 'const K : String = sh(T(1))' with no impl builds with no diagnostic and panics at run time with the same message. validate_resolved_decls matches only DFn, DTest, DBench and DCheck, while the rewrite also handles DConst.

**Reproduction.**

```
k1.kai:
'''
protocol Sh { sh(x: Self) : String }
type T = T(Int)
const K : String = sh(T(1))
fn main() : Unit / Stdout = Stdout.print(K)
'''
`kai build k1.kai -o k1 && ./k1`
Expected: compile error ``no impl of `Sh` for type `T` ``. Actual: builds with no diagnostic; running prints `panic: no impl of Sh.sh for runtime head 34`, rc=1. With `impl Sh for T { fn sh(x: T) : String = "ok" }` it prints ok.
```


## Qualified predicate in a var annotation fails with 'cannot find module in this scope'

- id P154-B1, medium, reproduced
- `stage2/compiler/modules.kai:646`

**Impact.** A valid program is rejected with a misleading diagnostic. The check is not silently skipped.

**Cause.** rqc_stmt's SVar arm (stage2/compiler/modules.kai, around line 640) passes ty_opt through unchanged, while the SLet arm runs rqc_ty_opt. var is desugared after this pass, so the arm is live and its comment saying otherwise is wrong.

**First report.** rqc_stmt's SVar arm rewrites the initializer but keeps ty_opt unchanged, while the SLet arm runs rqc_ty_opt on the annotation. The arm is reached because var is desugared only after this pass.

A var whose annotation carries a refinement predicate calling a qualified function, e.g. `var x : Int where mathx.ok(self) = 1`, keeps `mathx.ok` as a field access instead of EModCall. The equivalent `let` is rewritten.

Evidence: Line 620 has rqc_ty_opt(ty_opt, ...) and line 646 passes ty_opt through. lower_vars_decls runs only at post_resolve.kai:36. Found by reading, not reproduced.

**Defence (confirmed-by-running).** Ran installed kai 0.210.2, matching the clone's VERSION. 'let n : Int where mathx.ok(self) = 1' runs. 'var n : Int where mathx.ok(self) := 1' fails with 'cannot find `mathx` in this scope'. 'var' with a local unqualified ok(self) runs, and 'self < mathx.MAX' fails the same way. The var syntax needs ':=', not '=' as written in the claim. rqc_stmt's SVar arm keeps ty_opt, and lower_var later moves it into a let that is never rewritten. It rejects valid code loudly, with no miscompile.

**Reproduction.**

```
mathx.kai: pub fn ok(n: Int) : Bool = n > 0
main: import mathx

fn main() : Unit / Stdout = {
  var x : Int where mathx.ok(self) := 1
  print("#{x}")
}
`kai run`. Expected: prints 1. Actual: 'error: cannot find `mathx` in this scope' at 4:21 (same with := 0). Controls: the same with `let x ... = 1` prints 1, and `= 0` panics with 'refinement violated'; `var` with an unqualified local `ok` prints 1 for 1 and panics for 0.
```


## Spawn-boundary row check is skipped for reads inside test and bench blocks

- id P208-B1, medium, reproduced
- `stage2/compiler/spawn_row.kai:84`

**Impact.** An unsound program type-checks and aborts at runtime, limited to test and bench blocks. Impl methods are checked correctly, contrary to the report's speculation. `check` blocks were not tried.

**Cause.** stage2/compiler/spawn_row.kai: check_read calls find_fn_decl(typed, owner), which matches only DFn; None returns [] (lines 83-84, 100-111).

**First report.** The spawn-boundary row check is skipped for reads inside a `test` block (any owner that is not a top-level DFn). check_read gets None from find_fn_decl and returns [].

With `effect Oops`, a generic `fn pmap[e](f: () -> Int / e)` that runs f in n.spawn, and `test "t" { let r = handle { pmap(bad) } with Oops { oops(m, resume) -> 0 }  assert r == 0 }`: `kai check` accepts it and `kai test` dies at runtime with 'kai: effect not handled in fiber: Oops'. The same expression in `main` is rejected at compile time.

Evidence: Reproduced with installed kai 0.210.2 in scratchpad/audit/tmp/r208 (in_test.kai rejected by nothing; in_const.kai, the same code in main, gets 'effect not handled in spawned fiber: Oops'). find_fn_decl (lines 100-111) only matches DFn. By reading, impl methods and bench or check blocks may be affected too; those were not reproduced.

**Defence (confirmed-by-running).** With installed kai 0.210.2, the pmap(bad) program inside a `test` block passes `kai check`, and `kai test` prints 'kai: effect not handled in fiber: Oops'. The same expression in main is rejected at compile time. In the code, check_read (spawn_row.kai:83-84) returns [] whenever find_fn_decl, which matches only DFn and its wrappers, finds no owner. impl, bench and check owners were not tested.

**Reproduction.**

```
f.kai:
import spawn
effect Oops {
  oops(m: String) : Int
}
fn bad() : Int / Oops = Oops.oops("x")
fn pmap[e](f: () -> Int / e) : Int / Spawn + e =
  nursery { n -> n.await(n.spawn(f)) }
fn main() : Unit / Console = print("ok")
test "t" {
  let r = handle { pmap(bad) } with Oops { oops(m, resume) -> 0 }
  assert r == 0
}

Expected: `kai check f.kai` rejects with 'effect not handled in spawned fiber: Oops'. Actual: check exits 0 ('0/0 checks passed'); `kai test f.kai` dies with 'kai: effect not handled in fiber: Oops', rc=1. The same with a `bench "b" { ... }` block: check passes, `kai bench` dies the same way. Control: the same handle expression in main, or in an impl method, is rejected at compile time.
```


## Unknown type names in protocol operation signatures are not diagnosed

- id P217-B1, low, reproduced
- `stage2/compiler/type_scope_check.kai:152`

**Impact.** Missing diagnostic: a protocol with no impl can name undeclared types; with an impl the error surfaces indirectly.

**Cause.** stage2/compiler/type_scope_check.kai: tschk_decl has no DProtocol arm, so it falls to `_ -> []`.

**First report.** tschk_decl has no DProtocol arm, so the types written in protocol operation signatures are never checked for unknown, hidden or ambiguous names. The '_ -> []' catch-all swallows them.

The program 'protocol Named {
  name(self: Int) : Bogus
}
fn main() : Unit / Console = print("ok")' passes kai check, and kai run prints ok, although Bogus is declared nowhere. The same name in a fn signature gives 'error: unknown type `Bogus`'.

Evidence: Reproduced with the installed kai 0.210.2 (matches the repo VERSION). The arms at lines 130-152 cover DFn, DConst, DTest, DBench, DCheck, DType, DEffect, DAxiom, DImpl and the wrappers, but not DProtocol. type_scope.kai:135-136 does scope DProtocol ops, so the omission is only in the check.

**Defence (confirmed-by-running).** With installed kai 0.210.2, a protocol op returning the undeclared type Bogus passes kai check and kai run prints ok. The same name in a fn signature gives 'unknown type'. With an impl present, the error appears only at the impl method (line 5), never at the protocol op on line 2. tschk_decl has no DProtocol arm, while type_scope.kai:135 does scope those ops.

**Reproduction.**

```
p.kai:
protocol Named {
  name(self: Bogus, x: Nope) : Int
}
fn main() : Unit / Console = print("ok")

`kai check p.kai`. Expected: 'unknown type' errors. Actual: rc=0. Also `name(self: Int) : Bogus` runs and prints ok. Control: `fn name(self: Int) : Bogus = self` gives 'error: unknown type `Bogus`'. With `name(x: Self) : Bogus` plus `impl Named for Int { fn name(x: Int) : Int = x }` an error does appear, but as a return-type mismatch against `Bogus`, not as an unknown type.
```


## [low, confirmed once] stage2/compiler/infer_dump.kai:270

dump_typed_subexprs has a `_ -> ()` arm that silently drops the children of EHandle, ERegionBlk, ELitUnit, EIntrinsic and ESurface.

`kaic2 --dump-typed` on a fn whose body is `handle { ... } with E { ... }` or `region { ... }` prints only the header line and none of the body or clause nodes. An un-annotated node there passes test-dump-typed (which greps for ' : ?'), and --dump-typed-core has the same blind spot.

Evidence: Arms at lines 216-269 have no case for these constructors, while expr_positions.kai:108-117 visits their children. Established by reading; not run.

Defence (confirmed-by-running): Installed kaic2 0.210.2 with --dump-typed on a scratch program printed only 'handle Ask : Int' and 'region : Int', with no body or clause nodes. ELitUnit, EIntrinsic and ESurface fall into the same `_ -> ()` arm (by reading). Debug dump only.


## [low, confirmed once] stage2/compiler/infer_decl_check.kai:1196

infer_const_body (and finish_test_body at line 1109) tags resolved call sites with module_origin None even when the decl belongs to an imported module, and None is read as 'root file'.

A `const` in an imported or core module whose initialiser calls a generic fn is listed by `--dump-mono` / `--dump-mono-out` as a root-file instantiation, because root_only_insts keeps mo == None.

Evidence: dump_decls.kai:177-186 keeps RCS with mo == None; infer_const_body has `mo` in scope but passes None to resolve_callsites. Established by reading; not run.

Defence (confirmed-by-running): --dump-mono on a root file importing a module with `const C : Int = idg(5)` listed idg@4:21 [Int], a call site in the imported file. The control with the same call inside an imported fn did not list it. Only the dump-mono diagnostics are affected; finish_test_body was not exercised.


## [low, confirmed once] stage2/compiler/import_unit.kai:331

find_keep matches a kept import by file and written name only, so two imports with the same last segment share one verdict.

main.kai imports unused `src.a.settings` (needed by q.kai) and unused `src.b.settings` (needed by nobody). The second is reported as `import `settings` is not used in this file, but it brings in `settings`, which `q.kai` needs` instead of `unused import`, so the user is told to keep a removable import.

Evidence: Reproduced with kai 0.210.2 (tmp/p82-25930/d). Kp stores the origin and UImp has it, but the comparison is `f == file and w == imp_written(u)`; import_uses.kai says two imports may bind one name.

Defence (confirmed-by-running): Reproduced (tmp/def82/b2): the unneeded src.b.settings is reported as bringing in `settings` that q.kai needs, instead of as unused. find_keep compares only file and written name, although Kp carries the origin. It affects only same-basename imports.


## [low, confirmed once] stage2/compiler/import_unit.kai:357

The misplaced-import help and message name the module by its file stem, not its dotted import path.

main.kai has `import geo.shapes`, used only by q.kai. The help says `import `shapes` in `q.kai``, but the line needed is `import geo.shapes`.

Evidence: Reproduced with kai 0.210.2: output was `= help: import `shapes` in `q.kai`, the file that uses it`. module_stem keeps only the basename of the origin.

Defence (confirmed-by-running): Reproduced (tmp/def82/b3): the help says to import `shapes` in q.kai, while the required line is `import geo.shapes`. module_stem keeps only the basename of the origin, and nothing later restores the dotted path.


## [low, confirmed once] stage2/compiler/infer_tparam_escape.kai:293

A clause parameter annotation that names the effect's type parameter inside another type is not skipped and resolves as an unrelated type.

`effect St[t] { setl(xs: [t]) : Unit }` handled `with St[Int] { setl(xs: [t], resume) -> resume(()) }` fails with 'type mismatch in handler clause parameter annotation, expected: [] found: [Int]'. Without the annotation it checks.

Evidence: Reproduced with kai 0.210.2 (gen.kai fails, gen0.kai passes in audit/tmp/p112). ty_is_generic_slot (infer_clause_holes.kai:97-103) accepts only a bare TyVarT or TyAny, so `[t]` falls to st_annot_ty; the comment at 279-284 describes exactly this hazard.

Defence (confirmed-by-running): gen.kai fails with 'expected: [] found: [Int]' on the clause annotation xs: [t], and the same program without the annotation checks. ty_is_generic_slot only skips a bare slot. It is a false rejection with an easy workaround.


## [low, confirmed once] stage2/compiler/infer_program.kai:1005

synth_find_arg tries candidates against a shared mutable Subst. A failed unify leaves its partial bindings in the slot array, and the next candidate reuses the same `sub` and `fresh`, so it sees stale bindings and is rejected. This breaks the 'never fork a Subst' contract stated in infer_row_kinds.kai.

Program: `fn cand_ok[b](x: Int, y: b) : Int = x`; `fn use_it(f: (Int, Bool) -> Int) : String = "s"`; `fn main() ... { let r : String = ? ... }`. `kai typecheck --holes` lists `use_it(cand_ok)`. Adding the unrelated `fn cand_bad[a](x: a, y: a) : Int = 1` after use_it removes `use_it(cand_ok)` from the hole candidates.

Evidence: Reproduced with installed kai 0.210.2. Without cand_bad the candidate appears. With a monomorphic `cand_bad(x: Bool, y: Bool)` it still appears. With the generic cand_bad it disappears. subst_extend (infer_row_kinds.kai:973-993) array_sets s.slots in place. cand_bad binds a:=Int then fails on Bool, and cand_ok's fresh b gets the same var id.

Defence (confirmed-by-running): Ran the installed kai 0.210.2 with `typecheck --holes` on three scratch variants. use_it(cand_ok) is listed with no cand_bad and with a monomorphic cand_bad, and disappears with the generic cand_bad. The code matches: synth_find_arg's None branch (infer_program.kai:1006) reuses the same sub and fresh, while subst_extend array_sets the shared slots in place, and no rollback was seen on that path. synth_try_entry and synth_apply_args start each head from subst_empty(), so the damage stays within one head's argument search and only affects hole suggestions.


## [low, confirmed once] stage2/compiler/infer_synth.kai:357

A fixed-width Vec literal is type-checked twice, so element errors are reported twice.

`let v : Vec[Int]<2> = [1, "a"]` prints the identical 'type mismatch in list element' error twice at 2:25.

Evidence: Reproduced with `kai check` from the installed 0.210.2, not a build of the clone. In the clone, check_fixed_vec_lit calls check_vec_lit_against (line 294), which checks els, then fixed_vec_lit_inferred (line 302) runs check_vec_elems on the same raw els over r.st (line 357), appending the diagnostic again.

Defence (confirmed-by-running): With installed kai 0.210.2 (not a build of the clone), `let v : Vec[Int]<2> = [1, "a"]` prints the same 'type mismatch in list element' error twice at 2:25; the dynamic Vec[Int] control prints it once. In the clone, by reading, check_vec_lit_against runs check_vec_elems on els and fixed_vec_lit_inferred runs it again on the same raw els over r.st. No guard was seen on that path. It affects only programs already in error.


## [low, confirmed once] stage2/compiler/infer_unit_validate.kai:132

Unit validation ignores effect rows on function declarations and on function types (DFn's row slot, and the `_` in `TyFn(ps, ret, _)` at line 239).

`fn h() : Int / Reader[Real<bogusunit>] = 1` runs and prints ok, and `fn h(f: (Int) -> Int / Reader[Real<bogusunit>])` passes `kai check`. Neither reports the unknown unit.

Evidence: Both reproduced with kai 0.210.2. The TyRow arm at lines 252-254 shows row labels are meant to be validated.

Defence (confirmed-by-running): Both the DFn effect row (Reader[Real<bogusunit>]) and a function-type row pass kai check with no diagnostic. The DFn arm ignores the row slot and the TyFn arm discards it.


## [low, confirmed once] stage2/compiler/lit_mint.kai:137

An integer literal past i64 cannot be minted to Real, although the header lattice (lines 8-9) lists Real for integer literals.

`let x : Real = 100000000000000000000` fails with 'integer literal out of Int range; use a BigInt literal ...n'.

Evidence: Executed with kai 0.210.2. mint_big_int sends TyReal to the `_` arm.

Defence (confirmed-by-running): `let x : Real = 100000000000000000000` fails with 'integer literal out of Int range', although the header lattice lists Real. It fails loudly and `1e20`-style point literals are a workaround.


## [low, confirmed once] stage2/compiler/protos_derive_check.kai:549

The fallback arm of validate_derive_layout_body says 'not sum types' for every non-record body, type aliases included.

'#[derive(Layout)] type A = Int' reports: cannot `#[derive(Layout)]` for `A`: Layout applies to records, not sum types.

Evidence: Reproduced with installed kai 0.210.2. The Json counterpart (lines 797-808) names type aliases.

Defence (confirmed-by-running): #[derive(Layout)] type A = Int reports 'Layout applies to records, not sum types' with installed kai 0.210.2. The rejection is correct and only the wording is wrong for aliases.


## [low, confirmed once] stage2/compiler/resolve_use.kai:65

The error for a file-level `use` naming no effect is reported at line 0, column 0, although DUse carries the line and column.

A file u.kai with `use Nope` on line 3: `kai check u.kai` prints `--> u.kai:0:0`. It should point at 3:1.

Evidence: Line 54 matches `DUse(name, _, _)` and line 65 passes 0, 0 to mk_diag and ri_help. Reproduced with installed kai 0.210.2, which also exited 0 for that `kai check` in my pipeline measurement (exit status not verified).

Defence (confirmed-by-running): With installed kai 0.210.2, `kai check u.kai` with `use Nope` on line 3 prints `--> u.kai:0:0`. resolve_use.kai discards the DUse line and column and passes 0, 0. The exit status is 1 (measured without a pipe), so the claim's remark about exit 0 is wrong.
