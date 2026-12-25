# Bugs: fro

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. "First report" is what the reader wrote, "defence" what the agent told to refute it answered, "reproduction" what an independent agent ran.


## stage1: indexing compiles to unit with no diagnostic

- id P460-B4, high, reproduced
- `stage1/compiler.kai:5086`

**Impact.** Silent wrong result for a construct documented in docs/kaikai-minimal.md ('Indexed access'). Stage 1 is frozen and does not build stage 2 by default, so shipped kai is not affected through this path.

**Cause.** EIndex lowers to 'kai_unit() /* index: not used by bootstrap examples */' (stage1/compiler.kai:5086). The comment explains the omission but does not justify emitting a wrong value.

**First report.** EIndex lowers to kai_unit() with a C comment instead of a diagnostic.

`print("v=#{xs[0]}")` compiles cleanly and prints `v=()`.

Evidence: Reproduced.

**Defence (confirmed-by-running).** Compiles cleanly and prints v=(). The emitted C comment says index is unused by bootstrap examples, but there is no diagnostic.

**Reproduction.**

```
fn main() {
  let xs = [1, 2, 3]
  print("v=#{xs[0]}")
}
kaic1 p4.kai > p4.c; cc ...; ./p4
Expected: v=1 (or a rejection). Actual: kaic1 exits 0, cc succeeds, the program prints v=() and exits 0. kaic0 rejects it with 'emit: 1:3: unsupported construct: index'.
```


## stage1: record pattern 'Name { f: v }' never matches a record value

- id P460-B9, high, reproduced
- `stage1/compiler.kai:4281`

**Impact.** Silent wrong control flow for record patterns, which docs/kaikai-minimal.md documents. Stage 1 is frozen and does not build stage 2 by default, so shipped kai is not affected through this path.

**Cause.** The pattern parses as PVariantRecord and emit_pat_test_variant_record (stage1/compiler.kai:4281) requires tag == KAI_VARIANT, while record literals build KAI_RECORD values.

**First report.** A `Name { f: v }` pattern parses as PVariantRecord and tests tag == KAI_VARIANT, but record literals build KAI_RECORD.

`let r = R { a: 7 }; match r { R { a: v } -> print(..) _ -> print("no match") }` prints 'no match'.

Evidence: Reproduced.

**Defence (confirmed-by-running).** Record pattern R { a: v } prints 'no match'. Silent wrong behavior.

**Reproduction.**

```
type R = { a: Int }
fn main() {
  let r = R { a: 7 }
  match r {
    R { a: v } -> print("a=#{v}")
    _ -> print("no match")
  }
}
kaic1 p9.kai > p9.c; cc ...; ./p9
Expected: a=7. Actual: compiles cleanly, prints 'no match', exit 0. kaic0 also prints 'no match', so it is not an oracle here.
```


## kaic0 use-after-free for a lambda inside #{...}

- id P436-B1, high, reproduced
- `stage0/emit.c:1355`

**Impact.** kaic0 crashes on documented syntax. Stage 0 is frozen, compiles only kaikai-minimal and is not on the release boot path, so end users of kai are unaffected.

**Cause.** From reading stage0/emit.c: emit_string_expr parses the interpolation, collect_lambdas registers LamInfo.lam pointing into that AST (line 1355), then kai_free_node(en) frees it (1359). The later helper loop (about line 2052) dereferences it. Such lambdas are also registered after the forward declarations are printed, so they get none. ASan was not run here.

**First report.** Lambdas inside #{...} are registered from an AST that is freed at 1359 and are dereferenced later. They also miss the forward declarations.

let y = 1; print("#{map([1,2], (x) => x + y)}") makes kaic0 segfault (rc 139).

Evidence: Built a scratch copy. ASan reports heap-use-after-free at emit.c:1393 in emit_lambda_helper_def.

**Defence (confirmed-by-running).** Scratch build of kaic0 segfaults (rc 139) on a lambda inside #{...}; ASan reports heap-use-after-free in emit_lambda_helper_def at emit.c:1393.

**Reproduction.**

```
b1.kai:
fn main() : Unit {
  let y = 1
  print("#{map([1,2], (x) => x + y)}")
}
Command: `kaic0 b1.kai > b1.c`. Expected: C is emitted and the program prints [2, 3] (installed kai prints that once `/ Console` is added). Actual: Segmentation fault, rc=139, with two separately built kaic0 binaries (made earlier by other agents beside sources identical to the clone). Control: binding the map result with let and interpolating the variable compiles and prints [2, 3].
```


## Stack buffer overflow in kaic0 on strings with more than 64 interpolation parts

- id P436-B2, high, reproduced
- `stage0/emit.c:1309`

**Impact.** Memory-unsafe crash of kaic0 on a valid program. Stage 0 is frozen, compiles only kaikai-minimal and is not on the release boot path.

**Cause.** `Part parts[64]` in emit_string_expr (stage0/emit.c, about line 1309) is written through n_parts++ with no bounds check. No documented limit exists.

**First report.** Part parts[64] has no bounds check.

A string with 40 '-#{a}' segments overflows the stack array and kaic0 aborts (rc 134).

Evidence: ASan reports stack-buffer-overflow at emit.c:1317.

**Defence (confirmed-by-running).** 40 '-#{a}' segments give rc 134; ASan reports stack-buffer-overflow in emit_string_expr at emit.c:1317.

**Reproduction.**

```
b2.kai: `fn main() : Unit {`, `let a = 1`, then print of one string made of `-#{a}` repeated 40 times (80 parts), then `}`. Command: `kaic0 b2.kai > b2.c`. Expected: compiles and prints -1 forty times (installed kai does). Actual: Abort trap, rc=134, with both kaic0 binaries. Control: 30 repetitions (60 parts) compiles and runs correctly.
```


## kaic0 TCO treats a call to a parameter named like the function as a self-call

- id P436-B11, high, reproduced
- `stage0/emit.c:1839`

**Impact.** Silent wrong result, though only with an unusual shadowing name. Stage 0 is frozen, compiles only kaikai-minimal and is not on the release boot path.

**Cause.** emit_fn_body (stage0/emit.c, about line 1839) starts TcoShadows empty and never adds the function's parameters, so tcs_has misses the shadowing parameter and the call is lowered to rebind plus goto _kai_go_entry.

**First report.** TCO shadow tracking starts empty, so a parameter with the same name as the function is taken for a self-call.

fn go(go : (Int,Int)->Int, x : Int) : Int = if x == 0 { 0 } else { go(x - 1, 0) }, with go passed a function returning 41, prints 0 instead of 41.

Evidence: Reproduced. The generated C rebinds the params and does goto _kai_go_entry.

**Defence (confirmed-by-running).** The program prints 0 instead of 41: a parameter named like the fn is rewritten as a self tail call. It is a silent miscompile, though it needs an unusual name.

**Reproduction.**

```
b11.kai:
fn ret41(a : Int, b : Int) : Int = 41
fn go(go : (Int,Int)->Int, x : Int) : Int = if x == 0 { 0 } else { go(x - 1, 0) }
fn main() : Unit { print(int_to_string(go(ret41, 5))) }
Commands: `kaic0 b11.kai > b11.c; cc -std=c99 -w -I stage0 b11.c -o b11 -lm; ./b11`. Expected: 41 (installed kai prints 41). Actual: all steps rc=0 and it prints 0. Control: renaming the parameter to g prints 41.
```


## stage1: outer lambda does not capture a variable used only by an inner lambda

- id P460-B3, medium, reproduced
- `stage1/compiler.kai:4671`

**Impact.** A valid program with nested closures emits C that does not compile, with no kaikai diagnostic. Limited to the frozen stage 1 bootstrap compiler.

**Cause.** fv_expr returns acc unchanged for ELambda (stage1/compiler.kai:4671), so free variables of inner lambdas never propagate to the enclosing lambda's captures.

**First report.** fv_expr skips nested ELambda, so an outer lambda does not capture variables that only an inner lambda uses.

`let z = 5; let g = (x) => (y) => x + y + z` emits C that fails with "use of undeclared identifier 'kai_z'".

Evidence: Reproduced.

**Defence (confirmed-by-running).** cc fails with undeclared kai_z. kaic0 has the same failure, so it is a limitation of both frozen stages; it fails loudly.

**Reproduction.**

```
Run with a prebuilt kaic1 whose compiler.kai is byte-identical to the clone's (installed kai is stage 2 and does not run this code). Program:
fn main() {
  let z = 5
  let g = (x) => (y) => x + y + z
  let h = g(1)
  print(int_to_string(h(2)))
}
Command: kaic1 p3.kai > p3.c && cc -std=c99 -w -I stage0 p3.c -o p3 -lm
Expected: prints 8. Actual: kaic1 exits 0, cc fails with 'use of undeclared identifier 'kai_z''. kaic0 fails the same way. Control: with 'x + y' (no outer capture) and print(int_to_string(g(1)(2))), it builds and prints 3.
```


## stage1: unparseable interpolation becomes an empty string and kaic1 exits 0

- id P460-B5, medium, reproduced
- `stage1/compiler.kai:4582`

**Impact.** A source error does not fail the build, so a script that checks only the exit status accepts a broken program. The report's description omits that the error is printed to stderr.

**Cause.** emit_interp_part maps a failed parse_expr to kai_str("") at emit time (stage1/compiler.kai:4582), and the parser errors do not affect the exit status.

**First report.** An interpolation that fails to parse is replaced by an empty string.

`print("w=#{)}")` compiles with rc 0 and prints `w=`.

Evidence: Reproduced.

**Defence (confirmed-by-running).** kaic1 prints parse errors for <interp> to stderr but still exits 0; the program prints 'w='. The claim holds, though it is not wholly silent.

**Reproduction.**

```
fn main() {
  print("w=#{)}")
}
kaic1 p5.kai > p5.c; echo $?; cc ...; ./p5
Expected: compile failure with nonzero exit. Actual: kaic1 prints '<interp>:1:1: error: expected expression' (four times) on stderr but exits 0 and emits C; the program prints w=. kaic0 exits 1 on the same input.
```


## stage1: tail-call goto uses the bare name while the label is module-suffixed

- id P460-B6, medium, reproduced
- `stage1/compiler.kai:6681`

**Impact.** Two modules with a same-named self-tail-recursive function cannot be built by kaic1. The existing stage1-homonyms fixture has no recursive function, so its gate does not catch this.

**Cause.** tcrec_rewrite_decl passes the bare name as the sentinel name (stage1/compiler.kai:6681), while emit_fn_body builds the label from fn_cname, which adds the module suffix for contested names.

**First report.** The tail-call sentinel uses the bare `name`, while the entry label (5317) uses fn_cname, which is module-suffixed for contested names.

Two imported modules each with `pub fn count(n) = if n == 0 {..} else { count(n - 1) }`: the C has label _kai_count__a_entry but `goto _kai_count_entry`, giving 'use of undeclared label'.

Evidence: Reproduced.

**Defence (confirmed-by-running).** cc reports undeclared label '_kai_count_entry' with two modules defining count. The repro also hit a separate error on the qualified call, independent of the label errors.

**Reproduction.**

```
h/lib/left.kai:
pub fn count(n: Int) : Int = if n == 0 { 100 } else { count(n - 1) }
pub fn left_go() : Int = count(3)
h/lib/right.kai:
pub fn count(n: Int) : Int = if n == 0 { 200 } else { count(n - 1) }
pub fn right_go() : Int = count(4)
h/main.kai:
import lib.left
import lib.right
fn main() {
  print(int_to_string(left_go()))
  print(int_to_string(right_go()))
}
kaic1 h/main.kai > h.c && cc -std=c99 -w -I stage0 h.c -o h -lm
Expected: prints 100 and 200. Actual: kaic1 exits 0, cc fails with two 'use of undeclared label '_kai_count_entry'' errors. The C defines label _kai_count__lib_left_entry but emits goto _kai_count_entry. kaic0 cannot serve as oracle because it rejects these imports.
```


## stage1: binders of a destructuring let are out of scope for later statements

- id P460-B10, medium, reproduced
- `stage1/compiler.kai:5255`

**Impact.** Destructuring let, documented in kaikai-minimal, produces uncompilable C under kaic1 when the binders are used.

**Cause.** emit_let_stmt wraps the temporary and the binder declarations in a C block '{ ... }' (stage1/compiler.kai:5255), which ends their scope immediately.

**First report.** A destructuring let wraps its binders in a `{ ... }` C block, so they are out of scope for later statements.

`let P(a, b) = P(1, 2); print("#{a + b}")` emits C with undeclared kai_a and kai_b. kaic0 compiles the same program and prints 3.

Evidence: Reproduced, with kaic0 as oracle.

**Defence (confirmed-by-running).** cc fails with undeclared kai_a and kai_b; kaic0 prints 3.

**Reproduction.**

```
type P = P(Int, Int)
fn main() {
  let P(a, b) = P(1, 2)
  print("#{a + b}")
}
kaic1 p10.kai > p10.c && cc ...
Expected: 3. Actual: kaic1 exits 0, cc fails with 'use of undeclared identifier 'kai_a'' and 'kai_b'. The kaic0 build of the same program prints 3.
```


## stage1: constructor with arguments used as a value emits a nullary variant

- id P460-B11, medium, reproduced
- `stage1/compiler.kai:3875`

**Impact.** Runtime abort in rare use. docs/kaikai-minimal.md does not explicitly promise constructors as function values, but the checker accepts the program and no diagnostic is given.

**Cause.** emit_ident_value emits kai_variant_u(tag, name, 0, 0, NULL) for any constructor name without checking its arity (stage1/compiler.kai:3875).

**First report.** A constructor with arguments used as a value emits a nullary variant instead of a closure.

`map([1], Some)` compiles and at run time aborts with 'attempted to call a non-callable value'.

Evidence: Reproduced.

**Defence (confirmed-by-running).** map([1], Some) compiles, then aborts with 'attempted to call a non-callable value'.

**Reproduction.**

```
fn show(o: Option[Int]) : String =
  match o {
    Some(n) -> int_to_string(n)
    None -> "none"
  }
fn main() {
  [1] |> map(Some) |> map(show) |> each(print)
}
kaic1 p11.kai > p11.c; cc ...; ./p11
Expected: 1 (or a compile diagnostic). Actual: compiles cleanly, then at run time prints 'kai: attempted to call a non-callable value' and exits 1. kaic0 behaves the same way.
```


## kaic0 emits invalid C for triple-quoted strings containing quotes or newlines

- id P436-B3, medium, reproduced
- `stage0/emit.c:1286`

**Impact.** A documented string form (docs/kaikai-minimal.md, triple-quote) produces uncompilable output. Stage 0 is frozen and not on the release boot path.

**Cause.** write_c_string_slice (stage0/emit.c, about line 1286) copies the raw source bytes into a C literal without escaping quotes or newlines, which the triple-quoted form allows unescaped.

**First report.** write_c_string_slice copies the raw source into a C literal, so triple-quoted strings with quotes or newlines produce invalid C.

print("""say "hi"<newline>now""") gives rc 0 from kaic0, then cc fails with "expected ')'".

Evidence: Reproduced. docs/kaikai-minimal.md documents triple-quoted multi-line strings.

**Defence (confirmed-by-running).** kaic0 exits 0 and cc fails with "expected ')'" on a triple-quoted string with quotes and a newline.

**Reproduction.**

```
b3.kai:
fn main() : Unit {
  print("""say "hi"
now""")
}
Commands: `kaic0 b3.kai > b3.c; cc -std=c99 -w -I stage0 b3.c -o b3 -lm`. Expected: prints `say "hi"` and `now` on two lines (installed kai does). Actual: kaic0 rc=0, cc fails with `b3.c:10:41: error: expected ')'`.
```


## In --test mode, assert inside an ordinary fn emits a bare return in a KaiValue* function

- id P436-B9, medium, reproduced
- `stage0/emit.c:1525`

**Impact.** Test builds with kaic0 fail for any non-test function that uses assert. Stage 0 is frozen and not on the release boot path.

**Cause.** emit_assert (stage0/emit.c, about lines 1525 and 1529) emits `return;` whenever e->test_mode is set, without checking whether it is inside a test function.

**First report.** In test mode, assert inside an ordinary fn emits a bare `return;` in a KaiValue* function.

fn chk(x : Int) : Int { assert x == 1; x } compiled with --test fails with 'non-void function should return a value'.

Evidence: Reproduced. Line 1529 does the same.

**Defence (confirmed-by-running).** With --test, assert in a value-returning fn emits a bare return; and cc errors.

**Reproduction.**

```
b9.kai:
fn chk(x : Int) : Int {
  assert x == 1
  x
}
test "t" { assert chk(1) == 1 }
fn main() : Unit { print("ok") }
Commands: `kaic0 --test b9.kai > b9.c; cc -std=c99 -I stage0 -c b9.c`. Expected: compiles and the test passes (`kai test` reports 1/1 passed). Actual: kaic0 rc=0, cc fails with `b9.c:12:149: error: non-void function 'kai_chk' should return a value`.
```


## Two non-simple lets in one block redefine _letv in the generated C

- id P436-B12, medium, reproduced
- `stage0/emit.c:1490`

**Impact.** Valid code (the grammar is `let Pattern = Expr`) yields uncompilable C. This applies to any two non-binding patterns in one block. Stage 0 is frozen and not on the release boot path.

**Cause.** emit_let (stage0/emit.c, about line 1490) declares `KaiValue *_letv` with a fixed name directly in the enclosing C scope.

**First report.** Every non-simple let declares `KaiValue *_letv` in the current C scope.

Two `let _ = ...` statements in one block give the cc error "redefinition of '_letv'".

Evidence: Reproduced.

**Defence (confirmed-by-running).** Two 'let _' statements give cc error 'redefinition of _letv'.

**Reproduction.**

```
b12.kai:
fn main() : Unit {
  let _ = 1
  let _ = 2
  print("ok")
}
Commands: `kaic0 b12.kai > b12.c; cc -std=c99 -w -I stage0 b12.c -o b12 -lm`. Expected: prints ok (installed kai does). Actual: kaic0 rc=0, cc fails with `b12.c:10:58: error: redefinition of '_letv'`. Control: a single `let _` compiles and prints ok.
```


## kaic1 parse_if without else rewinds the parser, so the then-block also runs unconditionally

- id P457-B1, medium, reproduced
- `stage1/compiler.kai:1815`

**Impact.** Silent miscompile in the frozen stage1 compiler of a form that docs/kaikai-minimal.md allows (else is optional for Unit). Shipped kai is not affected. Rated medium rather than high because it is confined to the bootstrap compiler.

**Cause.** stage1/compiler.kai:1815 returns ok_e(rc.p, EIf(cond, then_e, None)), where rc.p is the state after the condition. It should return the state after the then-block (rt.p or p3).

**First report.** parse_if, for an `if` without `else`, returns the parser state from after the condition (rc.p) instead of after the then-block (rt.p or p3). The then-block is parsed a second time as a standalone block statement and runs unconditionally.

`fn main() : Unit { let x = 1\n if x == 2 {\n print("then-branch ran")\n }\n print("end") }` compiled with kaic1 prints 'then-branch ran' and 'end'. kaic0 prints only 'end'.

Evidence: Reproduced by building kaic0 and kaic1 from the repo sources into the scratch folder. `kaic1 --ast` shows the `if` node followed by a second copy of `block @3:13` as a sibling statement. When the if is the last item of a block, the trailing block also becomes the block's value.

**Defence (confirmed-by-running).** Built kaic0 and kaic1 from the repo sources in scratch. The kaic1 binary printed 'then-branch ran' and 'end', the kaic0 binary only 'end', and --ast shows a duplicated sibling block. Line 1815 returns rc.p. No guard found. It is latent in the boot chain: an --ast scan of stage2/compiler/*.kai found no if without else, so it affects other programs or a future else-less if in compiler source.

**Reproduction.**

```
p457.kai: fn main() : Unit {\n let x = 1\n if x == 2 {\n print("then-branch ran")\n }\n print("end")\n}. kaic1 output compiled with cc prints 'then-branch ran' then 'end'. Expected only 'end', which is what kaic0 and `kai run` print.
```


## kaic1: lambdas inside different string interpolations collide on (line, col), so the wrong lambda body runs

- id P460-B2, medium, reproduced
- `stage1/compiler.kai:4630`

**Impact.** Silent miscompile in the frozen stage1 compiler. Shipped kai is not affected. Rated medium because it is confined to the bootstrap compiler.

**Cause.** find_lam (stage1/compiler.kai:4630) keys lambdas only on (line, col). Interpolation snippets are re-parsed with line 1 and snippet-relative columns, so lambdas in different strings match the same entry.

**First report.** find_lam keys lambdas on (line, col). Lambdas parsed out of interpolations all get line 1 with columns relative to the snippet, so they collide.

`print("#{map(xs, (x) => x + 1)}")` then `print("#{map(ys, (y) => y * 100)}")` with xs=[1,2], ys=[10,20] prints [100, 200] then [1000, 2000]. The first should be [2, 3]. Silent miscompile.

Evidence: Reproduced.

**Defence (confirmed-by-running).** Output was [100, 200] then [1000, 2000]; the first should be [2, 3]. Silent miscompile.

**Reproduction.**

```
p460b.kai: fn main() : Unit {\n let xs = [1, 2]\n let ys = [10, 20]\n print("#{map(xs, (x) => x + 1)}")\n print("#{map(ys, (y) => y * 100)}")\n}. kaic1-built binary prints [100, 200] then [1000, 2000]. Expected [2, 3] then [1000, 2000], which is what `kai run` prints.
```


## stage0 and stage1: shadowing let whose RHS reads the outer name uses the new, uninitialised C variable

- id P436-B13, low, reproduced
- `stage0/emit.c:1481`

**Impact.** Affects only the frozen bootstrap compilers kaic0 and kaic1, which compile kaikai-minimal. Shipped kai is correct. The program compiles and then crashes at run time. kaic1 has the same defect, although the report only named stage0.

**Cause.** emit_let in stage0/emit.c (about line 1481) writes `KaiValue *kai_x = <rhs>`. C brings the new kai_x into scope inside its own initialiser. Delaying ls_add affects only kaikai-side bookkeeping, not C scoping. stage1 emits the same pattern.

**First report.** A shadowing let whose RHS reads the outer name emits `KaiValue *kai_x = ...kai_x...`, which reads the new uninitialised C variable.

let x = 1; let y = { let x = x + 1; x } compiles, then aborts at run time with 'kai: type mismatch in +' instead of giving 2.

Evidence: Reproduced. The comment at 1484-1486 claims the RHS does not see the new name.

**Defence (confirmed-by-running).** let x = x + 1 in an inner block compiles, then aborts at run time with a type mismatch.

**Reproduction.**

```
b13.kai: fn main() : Unit {\n let x = 1\n let y = {\n let x = x + 1\n x\n }\n print(int_to_string(y))\n}. Run `kaic0 b13.kai > b.c && cc -std=c99 -I stage0 b.c -lm && ./a.out`. Expected 2. Actual with kaic0: 'kai: type mismatch in +' (exit 1). The same with kaic1 exits 138 (SIGBUS). `kai run` (stage2 0.210.2) prints 2. The generated C is `KaiValue *kai_x = kai_op_add(..kai_x.., kai_int(1LL));`.
```


## stage0 and stage1: an intermediate lambda does not capture variables used only by a nested lambda

- id P436-B14, low, reproduced
- `stage0/emit.c:727`

**Impact.** Frozen bootstrap compilers only. The failure is loud, at the C compile step, with no wrong output.

**Cause.** collect_free_vars in stage0/emit.c (line 727) does `case N_LAMBDA: return;`, so the free variables of inner lambdas never reach the enclosing lambda's capture set. stage1's fv_expr also skips nested ELambdas.

**First report.** Free-variable collection stops at nested lambdas, so an intermediate lambda does not capture what only the inner one uses.

let z = 10; let f = (x) => (y) => x + y + z gives the cc error "use of undeclared identifier 'kai_z'".

Evidence: Reproduced.

**Defence (confirmed-by-running).** A nested lambda using an outer local gives cc 'undeclared identifier kai_z'.

**Reproduction.**

```
b14.kai: fn main() : Unit {\n let z = 10\n let f = (x) => (y) => x + y + z\n let g = f(1)\n print(int_to_string(g(2)))\n}. Expected 13. Actual with kaic0 and kaic1: cc fails with "use of undeclared identifier 'kai_z'". `kai run` prints 13.
```


## stage0 runtime.h: the 64-bucket nullary singleton table overflows, so each later construction leaks a cell

- id P444-B1, low, reproduced
- `stage0/runtime.h:3311`

**Impact.** Memory leak that grows with use, only in binaries emitted by kaic0 or kaic1 (for example kaic1 itself, since stage1/compiler.kai has about 66 nullary constructors). Output is correct. The shipped stage2 output did not show the leak.

**Cause.** In stage0/runtime.h, kai_variant_u sets rc = INT32_MAX before kai_nullary_install (about line 3488). Install silently drops the cell when all 64 buckets are full, and the 'unreachable in practice' comment at about line 3310 is wrong.

**First report.** The nullary singleton table has 64 buckets. When it is full, the new cell is already rc = INT32_MAX but is not cached, so each later construction allocates another immortal cell that can never be freed. The comment calls this branch unreachable.

A stage0-compiled program using more than 64 distinct nullary constructors leaks one cell on every construction of each overflow constructor. stage1/compiler.kai declares about 66.

Evidence: KAI_NULLARY_SINGLETON_BUCKETS is 64. kai_variant_u sets v->rc = INT32_MAX (3488) before kai_nullary_install, which drops silently when full. A script count of nullary constructors in stage1/compiler.kai gave 66. Not reproduced at run time.

**Defence (confirmed-by-running).** A C harness including the header built 70 distinct nullary tags twice each: 6 were not shared (70-64), and those cells are rc=INT32_MAX so never freed. emit.c:619 routes nullaries through kai_variant_u and stage1/compiler.kai declares about 69. A leak occurs only when more than 64 are constructed in one run.

**Reproduction.**

```
Program with `type T = C0 | ... | C99`, an if chain mk(i) that returns Ci, and a loop calling val(mk(k % 100)) 100000 times. Build with `kaic0 n0.kai > n0.c && cc -std=c99 -I stage0 n0.c -lm`, run with KAI_TRACE_RC=1. Expected about 100 variant allocations. Actual: output 4950000 is correct, but 'variant allocs=36064' and 'leaked=36066' (64 cached plus 36 overflow constructors times 1000). The same program built with installed `kai build` (both c and native) shows 'variant allocs=100'.
```


## kaic1 panics on any assert inside a function body

- id P460-B1, low, reproduced
- `stage1/compiler.kai:6857`

**Impact.** The bootstrap compiler crashes with no useful diagnostic. The failure is loud and confined to stage1.

**Cause.** tcrec_scan_stmts (stage1/compiler.kai:6854-6864) matches only SLet and SExprStmt, with no SAssert arm.

**First report.** tcrec_scan_stmts matches only SLet and SExprStmt, not SAssert. It runs on every fn body.

`fn f(x: Int) : Int { assert x > 0
 x }` makes kaic1 itself die with 'panic: non-exhaustive match' and emit nothing.

Evidence: Reproduced with a kaic1 built from this tree in scratch.

**Defence (confirmed-by-running).** Ran a kaic1 built from a scratch copy: an assert in a fn body gives 'panic: non-exhaustive match', rc 1, no C. tcrec_scan_stmts (6858-6861) lacks SAssert.

**Reproduction.**

```
p460a.kai: fn f(x: Int) : Int {\n assert x > 0\n x\n}\nfn main() : Unit {\n print(int_to_string(f(3)))\n}. `kaic1 p460a.kai` exits 1 with 'panic: non-exhaustive match' and writes 0 bytes of C. Expected C that prints 3, which is what kaic0 and `kai run` produce.
```


## [low, confirmed once] stage0/parser.c:197

kai_parse_expr_standalone does not require end of input, so trailing tokens inside a string interpolation are silently discarded.

`print("v=#{x y)}")` compiles with exit 0 and emits only `kai_to_string(kai_x)`; `y)` vanishes with no diagnostic.

Evidence: Reproduced with a scratch kaic0 build. Lines 196-199 call parse_expr and return without checking at(&p, TK_EOF). stage0 is frozen and only needs to compile stage1, so impact is limited.

Defence (confirmed-by-running): A scratch kaic0 build compiled `#{x y)}` with exit 0 and emitted only kai_to_string(kai_x). The emit.c callers only check for NULL, and there is no TK_EOF check. The installed full kai rejects it, so the impact is limited to stage0.


## [low, confirmed once] stage0/parser_expr.c:379

An uppercase constructor before a block brace is parsed as a record literal.

`if c == Red { print("y") } else { ... }` is rejected with 'error: expected `:` after field name'.

Evidence: Reproduced with a scratch kaic0 build. The only guard is is_uppercase_ident(id) && at(p, TK_LBRACE). This may be an accepted limitation of kaikai-minimal, but the comment claims it is avoided.

Defence (confirmed-by-running): Scratch kaic0 rejects `if c == Red {` with 'expected `:` after field name'. The installed full kai accepts the same program. This is a kaikai-minimal limitation with a misleading comment, relevant only to what stage1 source may write.


## [low, confirmed once] stage0/runtime.h:599

The per-tag RC tables have 16 entries but KaiTag goes up to KAI_VEC=17, so Foreign (16) and Vec (17) allocations and frees are silently left out of the trace breakdown. kai_rc_tag_name also lacks Fiber, Pid and Foreign.

A program that allocates many Vec values, run with KAI_TRACE_RC=1, shows no 'vec' row, so a Vec leak cannot be attributed by tag. Fiber and Pid rows print as '?'.

Evidence: Line 1728 increments only when tag < 16 (line 2698 does the same for frees). The report loops run i < 16. The 'vec' case at line 648 is therefore unreachable.

Defence (confirmed-by-reading): KaiTag has FOREIGN=16 and VEC=17, and the tables and loops are bounded at 16 (lines 599, 663, 738, 791, 1728, 2698). kai_rc_tag_name has no Fiber, Pid or Foreign case. One correction: the 'vec' case is still reachable through the history dump (kai_rc_tag_name(e->tag)). It affects only trace diagnostics of the stage0 runtime.


## [low, confirmed once] stage0/runtime.h:798

The DOUBLE (double free) flag in the strict RC report is unreachable, for the per-tag table and for the arena line (line 812).

With frees > allocs for a tag, live != 0 is tested first and the row is labelled ' LEAK' instead of ' DOUBLE'.

Evidence: live = a - f, so f > a implies live != 0. The comment at line 715 promises 'frees > allocs → double-free'.

Defence (confirmed-by-reading): live = a - f, so f > a implies live != 0 and the LEAK branch always wins, both per tag and for the arena line. The negative live value is still printed, so only the label is wrong.


## [low, confirmed once] stage0/runtime.h:4676

kai_to_string formats a Char with %c on (char)v->as.c, truncating any non-ASCII code point to one byte. The UTF-8 encoder written for this is never called.

A program built by kaic0 or kaic1 that interpolates "#{'é'}" emits the single byte 0xE9, which is invalid UTF-8. '€' (U+20AC) emits byte 0xAC.

Evidence: Lines 4675-4677 use %c. kai_utf8_encode (4621) has no caller. stage2/runtime/core_basic.h:320 uses kai_char_to_string instead. Not executed.

Defence (confirmed-by-running): Built kaic0 from a scratch copy: interpolating 'é' emitted the single byte e9, '€' emitted ac, and int_to_char(233) emitted e9. No guard exists. It affects only programs built by kaic0 or kaic1, since stage2 has its own runtime.


## [low, confirmed once] stage0/runtime.h:6723

kai_core_string_to_int does not check ERANGE, so an out-of-range literal returns a clamped Some value.

string_to_int("99999999999999999999") returns Some(9223372036854775807) instead of None.

Evidence: Lines 6723-6726 only test the end pointer. The stage2 copy (stage2/runtime/core_parse.h:19) also requires kai_errno() != ERANGE. Not executed.

Defence (confirmed-by-running): A kaic0-built program returned Some(9223372036854775807) for string_to_int("99999999999999999999"). The length < 64 guard does not prevent this and ERANGE is not checked.


## [low, confirmed once] stage0/runtime.h:6045

kai_core_write_file ignores the fclose result, so a failed flush is reported as success.

When writing to a full filesystem (for example /dev/full on Linux) with content smaller than the stdio buffer, fwrite reports the full count, fclose fails with ENOSPC, and the result is Ok(()).

Evidence: Lines 6044-6051 check only the fwrite count before building Ok. Not executed.

Defence (confirmed-by-running): With ulimit -f 0 and SIGXFSZ ignored, a kaic0-built write_file("out.txt", "hello") returned Ok and left a 0-byte file, because the fclose result is ignored. Limited to stage0/stage1-built programs.


## [low, confirmed once] stage0/emit.c:368

scan_interp_expr counts braces without skipping string or char literals.

"#{string_concat("}", "x")}" fails with '<interp>: expected expression'. "#{if c == 2 { '}' } else { 'a' }}" fails with 'expected `}` to close block'.

Evidence: Both reproduced. The lexer's lex_interp_block does skip strings.

Defence (confirmed-by-running): Both the '}' in a string and the '}' in a char literal inside an interpolation produce <interp> parse errors.


## [low, confirmed once] stage0/emit.c:1103

A list pattern with only a rest binder emits an empty parenthesized test.

match xs { [...r] -> 1 } generates `()` and cc fails with 'expected expression'.

Evidence: Reproduced.

Defence (confirmed-by-running): [...r] emits an empty test and cc fails with 'expected expression'.


## [low, confirmed once] stage0/emit.c:1105

Fixed char cur[512] buffers silently truncate deep list-pattern paths.

A 45-element list pattern yields C with truncated accessors ('no member named a in struct KaiValue').

Evidence: Reproduced. kaic0 exits 0.

Defence (confirmed-by-running): A 45-element list pattern: kaic0 exits 0 and cc reports truncated member names.


## [low, confirmed once] stage0/emit.c:993

Piping into a bare variant constructor (and emit_ident_callee returning 0 after already writing kai_<name>) produces garbage C.

let v = 1 |> Some emits `kai_Somekai_apply(...)` and cc fails.

Evidence: Reproduced. emit_ident_callee prints at line 583 before returning 0.

Defence (confirmed-by-running): 1 |> Some emits kai_Somekai_apply and cc fails.


## [low, confirmed once] stage0/emit.c:1817

User locals are emitted as kai_<name> and can shadow runtime functions.

fn show(int : Int) : Int = int + 1 makes kai_int(1LL) call the parameter: 'called object type KaiValue * is not a function'.

Evidence: Reproduced.

Defence (confirmed-by-running): A parameter named int shadows runtime kai_int and cc fails.


## [low, confirmed once] stage0/main.c:80

The specific lexer messages are computed and then dropped. The user only sees 'lex error in <slice>'.

An unterminated string or a malformed exponent gives no reason.

Evidence: push_error stores msg, kai_lex_error_message returns NULL, and main never calls it.

Defence (confirmed-by-running): An unterminated string reports only 'lex error in "abc)' with no reason; the stored message is never read.


## [low, confirmed once] stage0/main.c:31

read_file accepts a short fread as success, and the fseek, ftell and malloc failures return NULL with no message.

A read error mid-file compiles truncated source. A failing seek (for example on a pipe) exits 1 silently.

Evidence: got is used without comparing it to n or calling ferror (lines 25-35). Found by reading, not reproduced.

Defence (confirmed-by-running): Passing a pipe as input exits 1 with no message. The short-fread acceptance (no ferror check) is confirmed by reading only.


## [low, confirmed once] stage0/main.c:113

Write errors on stdout are never checked after emission.

kaic0 file.kai > out.c on a full disk exits 0 with truncated C.

Evidence: kai_emit returns only had_error and main does no fflush or ferror check. Found by reading, not reproduced.

Defence (confirmed-by-running): With stdout closed (>&-), kaic0 exits 0; main never checks fflush or ferror.


## [low, confirmed once] stage0/runtime.h:1763

kai_alloc_var skips the per-site, leak-site and history trace hooks and the profile timer that kai_alloc runs, so variant allocations are missing from those reports.

Build an emitted program with -DKAI_TRACE_RC or -DKAI_TRACE_RC_LEAKSITE and leak a non-nullary variant: it never appears in the per-site table. KAI_PROFILE_RC alloc time and count also exclude variants.

Evidence: Lines 1763-1773 only bump the global counters. alloc_site and scope_fn stay zero from calloc, and kai_rc_site_lookup returns NULL for a NULL site.

Defence (confirmed-by-running): With -DKAI_TRACE_RC, a leaked one-slot variant holding a string reported only the str site; the variant is absent. Correction: -DKAI_TRACE_RC_LEAKSITE alone does not compile even on the original header, so it needs KAI_TRACE_RC as well.


## [low, confirmed once] stage0/runtime.h:3231

kai_record allocates its fields and names arrays with unchecked malloc that is not charged to KAI_MAX_HEAP, contrary to the comment that no allocation path grows past the ceiling uncounted.

A record-heavy program under KAI_MAX_HEAP exceeds the cap by the size of all field and name arrays. On allocation failure it dereferences NULL at line 3236 instead of reporting out of memory.

Evidence: Lines 3231-3232 call malloc directly, while every other value payload here uses kai_heap_malloc. The claim is at lines 1569-1572.

Defence (confirmed-by-running): 20000 records of 1000 fields under KAI_MAX_HEAP=32m ran to completion with 800000 bytes charged and about 331 MB peak RSS. The malloc results are also unchecked.


## [low, confirmed once] stage0/runtime.h:1531

The tag-to-name and tag-to-slot-mask tables are grown with unchecked realloc.

If realloc returns NULL while growing, the loop at line 1532 (or 1551) writes through NULL and the program segfaults instead of printing an out-of-memory error.

Evidence: Lines 1531, 1549 and 1550 assign the realloc result and use it immediately.

Defence (confirmed-by-reading): The realloc results at 1531, 1549 and 1550 are assigned and written through with no check or wrapper. It only matters on out-of-memory.


## [low, confirmed once] stage0/runtime.h:3835

kai_reuse_or_alloc_variant tests (mask & (1 << i)) to decide whether a slot is a pointer, but the mask uses two bits per slot. This is latent in stage0 because nothing calls it. stage2/runtime/perceus_vec.h:158-161 has the same code.

Reuse with slot 0 REAL (mask = 2) gives mask & 1 == 0, so the old double bit pattern is passed to kai_decref. A pointer slot whose bit index is set by another slot's kind is not released.

Evidence: kai_var_slot_kind uses (mask >> (2*i)) & 3 (line 391), and lines 3835-3839 use 1 << i. All runtime_llvm call sites seen pass mask 0.

Defence (confirmed-by-running): Reusing a variant with mask=2 (slot 0 REAL) segfaults (rc=139) because the double is passed to kai_decref. Latent: stage0 has no caller, and the stage2 shim passes mask 0 to its identical copy, with a slot-mask equality guard.


## [low, confirmed once] stage1/compiler.kai:1075

decode_hex_loop treats a non-hex character in a \u{...} escape as 0, so a malformed char literal is accepted silently.

`print("#{char_to_int('\u{zz}')}")` compiles with no diagnostic and prints 0.

Evidence: Ran it with kaic1 built from the sources. kaic0 behaves the same way, so the frozen bootstrap pair agrees. Low severity.

Defence (confirmed-by-running): kaic1 and kaic0 both compile '\u{zz}' without a diagnostic and print 0; decode_hex_loop maps non-hex to 0. The installed kai (stage2) rejects it with "invalid hex digit 'z'", so only the frozen bootstrap compilers are affected.


## [low, confirmed once] stage0/check.c:87

kaic0 rejects prelude functions that its own emitter supports.

A program calling real_sqrt(4.0) fails with 'a.kai:2:24: error: undefined name `real_sqrt`'; flat_map, write_stdout and the other real_* names are missing from the list too.

Evidence: Reproduced with a kaic0 built from a scratch copy of stage0; the names are in stage0/emit.c's PRELUDE and absent from check.c:87-107. Latent only, since stage0 just needs to compile stage1.

Defence (confirmed-by-running): Built kaic0 from a scratch copy of stage0: a program calling real_sqrt fails with "b.kai:2:24: error: undefined name `real_sqrt`". Latent, since stage0 only has to compile stage1.


## [low, confirmed once] stage1/Makefile:34

build/stage1.c is written by shell redirection with no .DELETE_ON_ERROR, so a failed kaic0 run leaves a partial target.

kaic0 exits non-zero partway through compiler.kai. The first make fails; the next make sees build/stage1.c newer than its prerequisites, skips regeneration and hands the truncated file to cc.

Evidence: Lines 33-34 are `$(STAGE0) $(SRC) > $@`, and the Makefile declares no .DELETE_ON_ERROR. This follows from GNU make semantics; it was not run.

Defence (confirmed-by-running): Reproduced the make semantics with a scratch Makefile: a failing recipe with '> $@' left 'partial' on disk and the second make said nothing to be done. stage1/Makefile:33-34 has that shape with no .DELETE_ON_ERROR. The repo build itself was not run, and 'make clean' recovers.


## [low, confirmed once] stage1/compiler.kai:6612

For a zero-parameter fn the encoded sentinel ends in an empty field, so pnames decodes as [""] and a phantom rebind is emitted.

`fn spin() : Int = if false { 1 } else { spin() }` emits `kai_ = _t0;` with both identifiers undeclared, and cc fails.

Evidence: Reproduced.

Defence (confirmed-by-running): cc fails on undeclared 'kai_' and '_t0' for a zero-parameter self tail call. kaic0 compiles the same program.


## [low, confirmed once] stage1/compiler.kai:4553

Literal pieces of a triple-quoted string are wrapped in plain quotes without escaping newlines.

A `"""` string spanning lines with `#{1}` emits C with 'unterminated function-like macro invocation'.

Evidence: Reproduced.

Defence (confirmed-by-running): Multi-line triple-quoted string with interpolation emits C with an unterminated macro invocation.


## [low, confirmed once] stage1/compiler.kai:4314

A `_`-prefixed pattern binder is never declared in C, even when the body reads it.

`match Some(3) { Some(_x) -> print("#{_x}") None -> .. }` fails in cc with undeclared 'kai__x'. kaic0 prints 3.

Evidence: Reproduced, with kaic0 as oracle.

Defence (confirmed-by-running): cc fails with undeclared kai__x; kaic0 prints 3. The code treats _-prefixed names as unused by design, but still emits reads of them.
