# Bugs: low

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. "First report" is what the reader wrote, "defence" what the agent told to refute it answered, "reproduction" what an independent agent ran.


## x86-64 SysV: a two-eightbyte struct param is split between the last GPR and the stack

- id P52-B2, high, confirmed-by-reading
- `stage2/compiler/emit_native_abi.kai:214`

**Impact.** On x86-64 native, an extern "C" call with enough preceding arguments silently passes wrong values to C. docs/ffi.md lists struct-by-value as shipped for x86-64 SysV and states no such limitation.

**Cause.** sysv_classify (stage2/compiler/emit_native_abi.kai, around line 209) does not count the registers already used. nabi_coerce_type (emit_native_struct.kai) builds a literal {T0,T1} struct that ffi_marshal_struct_param (emit_native_ffi.kai, around line 471) pushes as one LLVM argument, which LLVM splits. The C ABI puts the whole struct on the stack.

**First report.** The x86-64 SysV classification ignores register exhaustion. A two-eightbyte struct is passed as one LLVM literal struct parameter, which LLVM splits between the last register and the stack, while the C ABI puts the whole struct on the stack.

On x86-64 native: an extern C fn(a,b,c,d,e: I64, p: P, z: I64) with P = { x: I64, y: I64 }. C reads p from the stack and z from r9, but kaikai passes p.x in r9 and p.y and z on the stack, so the callee gets wrong values.

Evidence: nabi_coerce_type (emit_native_struct.kai:97-104) builds a struct type for multiple non-array slots, and ffi_marshal_struct_param pushes it as one argument with no register count. Compiling the equivalent IR and C with clang -target x86_64-linux-gnu shows the split (movl $6,%r9d; pushq $7) against clang's whole-struct-on-stack call. Not run end to end on x86-64.

**Defence (confirmed-by-reading).** ffi_marshal_struct_param pushes a single literal-struct argument and nothing counts used registers. I compiled the equivalent IR and C with clang for x86_64-linux-gnu: the IR puts p.x in r9 and pushes p.y and z, while C puts the whole struct on the stack and z in r9. The values are silently wrong. No end-to-end kaikai run on x86-64.

**Reproduction.**

```
Model of the emitted call (hand-written IR, not kaikai output), run under Rosetta. c.c: typedef struct { long x, y; } P; void f(long a,long b,long c,long d,long e,P p,long z){ printf("a=%ld b=%ld c=%ld d=%ld e=%ld p={%ld,%ld} z=%ld\n",a,b,c,d,e,p.x,p.y,z); }  k.ll: declare void @f(i64,i64,i64,i64,i64,{i64,i64},i64) and main does call void @f(i64 1,i64 2,i64 3,i64 4,i64 5,{i64,i64} {i64 100,i64 200},i64 7). Command: clang -target x86_64-apple-macos13 c.c k.ll -o t && ./t. Expected: p={100,200} z=7. Actual: a=1 b=2 c=3 d=4 e=5 p={200,7} z=100.
```


## Fold fusion over a protocol container with two map stages gives two lambdas the same symbol: native crashes and the C build fails

- id P181-B1, high, reproduced
- `stage2/compiler/pipe_fusion.kai:420`

**Impact.** A valid, documented pipeline shape segfaults or aborts at run time on the default backend and cannot be built with C.

**Cause.** pipe_fusion_compose_stages (stage2/compiler/pipe_fusion.kai, around line 297) and pipe_fusion_compose_combiner (around line 410) both create an ELambda at the same (line, col). Lifted lambda symbols are derived from the enclosing fn, line and col (emit_shared_fv.kai, lam_symbol_at).

**First report.** Generic fold fusion over a protocol container with two or more map stages creates two lambdas at the same line and column: the composed stage (compose_stages, line 302) and the combiner (compose_combiner, line 420). The backends key lambda symbols by position.

Using the Sequence/Chain program from examples/sugars/shape_kind_fusion.kai, `xs | (x => x * 2) | (x => x + 1) |> foldl(0, (a, b) => a + b)` (expected 35): the C backend fails with `redefinition of '_kaiu_lam_main_31_47'`; the native binary aborts with `kai: type mismatch in *`. With named stages `xs | dbl | inc |> foldl(...)` the C build fails the same way and the native binary segfaults (exit 139).

Evidence: Reproduced with installed kai 0.210.2 (not built from the clone). The single-stage control prints 30 on both backends. Scratch programs are in <tmp> (m.kai, named.kai, one.kai). The clone's code at lines 297-303 and 410-425 still mints both at (line, col).

**Defence (confirmed-by-running).** Reproduced with installed kai 0.210.2 (not built from the clone, whose code is the same at these lines). Two map stages over the protocol Chain: the C backend fails with redefinition of _kaiu_lam_main_*; the native binary aborts with 'type mismatch in *' for lambdas and exits 139 for named functions.

**Reproduction.**

```
f2.kai:
'''
protocol Sequence[s: Shape] {
  map(xs: s[Int], f: (Int) -> Int) : s[Int]
  foldl(xs: s[Int], init: Int, f: (Int, Int) -> Int) : Int
}
type Chain[a] = Empty | Link(a, Chain[a])
impl Sequence for Chain {
  fn map(xs: Chain[Int], f: (Int) -> Int) : Chain[Int] = match xs {
    Empty -> Empty
    Link(h, t) -> Link(f(h), map(t, f))
  }
  fn foldl(xs: Chain[Int], init: Int, f: (Int, Int) -> Int) : Int = match xs {
    Empty -> init
    Link(h, t) -> foldl(t, f(init, h), f)
  }
}
fn build(n: Int, acc: Chain[Int]) : Chain[Int] =
  if n == 0 { acc } else { build(n - 1, Link(n, acc)) }
fn dbl(x: Int) : Int = x * 2
fn inc(x: Int) : Int = x + 1

pub fn main() : Unit / Console {
  let xs = build(5, Empty)
  let r = xs | (x => x * 2) | (x => x + 1) |> foldl(0, (a, b) => a + b)
  print(int_to_string(r))
}
'''
`kai build --backend=native f2.kai -o f2 && ./f2`
Expected: 35. Actual: `kai: type mismatch in *`, rc=1. With `--backend=c`: `error: redefinition of '_kaiu_lam_main_26_44'`.
Replacing the stages with named fns (`xs | dbl | inc |> foldl(...)`): native binary exits 139 (segfault); the C build fails with redefinition of '_kaiu_lam_main_26_26'.
Control: the single stage `xs | (x => x * 2) |> foldl(...)` prints 30 on both backends.
```


## derive(BinSerialize): a variant with 17 or more payloads collides with the next variant's lambdas, silently corrupting the native round trip

- id P187-B1, high, reproduced
- `stage2/compiler/protos_derive_binser.kai:500`

**Impact.** Silent data corruption in serialization on the default backend; the C backend fails to build.

**Cause.** Variant windows are col + idx*256 (stage2/compiler/protos_derive_binser.kai:500; the decoder uses col + idx*256 + 128) while payloads step by 16 columns (protos_derive_binser.kai:534, and s.idx*16 in protos_derive_binser_decode.kai), so payload index 16 overflows into the next window. Lambdas are keyed by enclosing fn, line and col. No payload limit is documented; only a 256-variant cap.

**First report.** `#[derive(BinSerialize)]` gives synthesised lambdas colliding (line, col) keys. A variant gets a 256-column window and each payload 16 columns, so payload 16 of variant v lands on payload 0 of variant v+1. The decoder windows (protos_derive_binser_decode.kai:489 and 294) collide the same way.

`type S = A([Int] x17) | B([String])` with #[derive(BinSerialize)]. Round-tripping A([0],[1],...,[16]) on the native backend prints x16 as [0] instead of [16], with no diagnostic. With --backend=c the build fails: redefinition of '_kaiu_lam___binser_put_S_2_258' and of '_kaiu_lam___pimpl_BinSerialize_S_from_bytes_2_391'.

Evidence: Reproduced with installed kai 0.210.2: program at <tmp> Columns come from `col + idx * 256` (line 500) and `col + i * 16` (line 534); the lifter names lambdas by enclosing fn, line and col (emit_shared_fv.kai:33).

**Defence (confirmed-by-running).** Ran a copy of wide.kai with kai 0.210.2 in a fresh scratch folder. Native printed 'A [0] [0]' where 'A [0] [16]' is expected, with no diagnostic; --backend=c failed with a redefinition of _kaiu_lam___binser_put_S_2_258. The 16-payload control was correct on both backends, so no arity guard exists and the trigger is 17 or more payloads in one variant. A record with [[[Int]]] followed by [String] was also correct on both backends, so nested-depth columns did not reproduce a collision.

**Reproduction.**

```
w17.kai:
'''
#[derive(BinSerialize)]
type S = A([Int],[Int],[Int],[Int],[Int],[Int],[Int],[Int],[Int],[Int],[Int],[Int],[Int],[Int],[Int],[Int],[Int]) | B([String])

fn show(s: S) : String = match s {
  A(x0,x1,x2,x3,x4,x5,x6,x7,x8,x9,x10,x11,x12,x13,x14,x15,x16) -> "#{x0} #{x1} #{x2} #{x3} #{x4} #{x5} #{x6} #{x7} #{x8} #{x9} #{x10} #{x11} #{x12} #{x13} #{x14} #{x15} #{x16} "
  B(_) -> "B"
}

fn main() : Unit / Stdout {
  let v = A([0],[1],[2],[3],[4],[5],[6],[7],[8],[9],[10],[11],[12],[13],[14],[15],[16])
  let bytes = to_bytes(v)
  Stdout.print(show(v))
  match s_from_bytes(bytes, 0) {
    Ok(c) -> Stdout.print(show(c.value))
    Err(_) -> Stdout.print("decode error")
  }
}
'''
`kai build --backend=native w17.kai -o w17 && ./w17`
Expected: two identical lines ending in [16]. Actual: the first ends `[15] [16]`, the second `[15] [0]`, rc=0 and no diagnostic.
With `--backend=c`: redefinition of '_kaiu_lam___pimpl_BinSerialize_S_from_bytes_2_391' and '_kaiu_lam___binser_put_S_2_258'.
Controls: 16 payloads plus B, and 17 payloads with no second variant, round-trip correctly on both backends.
```


## Same-named refinement aliases in two modules share one specialisation and dispatch to the wrong impl

- id P157-B1, high, reproduced
- `stage2/compiler/monomorph_mangle.kai:111`

**Impact.** Silent wrong protocol dispatch through generics, with the result depending on call order.

**Cause.** mono_mangle_ty's TyRefineT alias arm (stage2/compiler/monomorph_mangle.kai, around line 111) suffixes the bare written_text(decl_name(tab, a)), while the TyCon arm uses rt_name(tab, s), so a.Pos and b.Pos mangle identically.

**First report.** Two refinement aliases with the same name in different modules give the same specialisation name: the alias suffix uses the bare decl_name, while the TyCon arm uses rt_name. A generic then dispatches to the wrong impl.

Modules a and b each declare `pub type Pos = Int where self > 0`, `impl Show for Pos` (returning "a" and "b") and `mk()`. main has `fn tag[t: Show](x: t) : String = show(x)`. Direct show(a.mk()), show(b.mk()) prints a, b, but tag(a.mk()), tag(b.mk()) prints b, b.

Evidence: Reproduced with installed kai 0.210.2 (same version as the repo), native backend. Output was a, b, b, b. Renaming b's alias to Neg gives the correct a, b through the generic. Files in scratchpad/audit/tmp/p157alias.

**Defence (confirmed-by-running).** Reran the repro with installed kai 0.210.2 (matches the clone), native backend: output a, b, b, b, so the generic silently calls the wrong impl. Renaming b's alias to Neg gives a, b, a, b. The alias arm (monomorph_mangle.kai:109-113) uses the bare written decl_name.

**Reproduction.**

```
a.kai: pub type Pos = Int where self > 0

impl Show for Pos {
  fn show(x: Pos) : String = "a"
}

pub fn mk() : Pos = 1
b.kai: the same with "b".
main.kai: import a
import b

fn tag[t: Show](x: t) : String = show(x)

fn main() : Unit / Stdout = {
  print(show(a.mk()))
  print(show(b.mk()))
  print(tag(a.mk()))
  print(tag(b.mk()))
}
`kai run main.kai`. Expected: a b a b. Actual: a b b b. Swapping the two tag calls gives a b a a. Control: renaming b's alias to Neg gives a b a b.
```


## Fixed-width Vec match re-evaluates or drops the scrutinee

- id P226-B1, high, reproduced
- `stage2/compiler/vec_surface.kai:313`

**Impact.** Silent wrong behavior: side effects in the scrutinee run once per element bound, or not at all when the chosen arm binds nothing.

**Cause.** stage2/compiler/infer_match.kai passes `scr` straight to fixed_vec_arm_build; in stage2/compiler/vec_surface.kai, fvm_elem_read splices scr into every element read and VArmCatch(None) returns the body without it. No temporary is bound.

**First report.** The fixed-width Vec match rewrite splices the scrutinee expression into every element read and drops it when the selected arm binds nothing. It is never bound to a temporary.

With fn mk() : Vec[Int]<3> / Console that prints "mk": `match mk() { [a,b,c] -> a+b+c }` prints "mk" three times. `match mk() { [] -> 0  _ -> 7 }` prints only 7, so the scrutinee's effect is lost. Expected exactly one "mk" in both.

Evidence: Reproduced with installed kai 0.210.2 (scratch files in <tmp> stage2/compiler/infer_match.kai:213 passes `scr` straight to fixed_vec_arm_build. fvm_elem_read builds EIndex(scr, i) per element, and VArmCatch(None) returns the body without scr.

**Defence (confirmed-by-running).** Ran installed kai 0.210.2 (native) on a small program in audit/tmp/def226: 'match mk() { [a,b,c] -> a+b+c }' printed "mk" three times, and 'match mk() { [] -> 0  _ -> 7 }' printed no "mk" at all. infer_match.kai:213 passes the scrutinee expression unbound to fixed_vec_arm_build and no guard requires it to be a variable. Effects are silently duplicated or dropped.

**Reproduction.**

```
vec.kai:
fn mk() : Vec[Int]<3> / Console {
  print("mk")
  [1, 2, 3]
}
fn main() : Unit / Console {
  let a = match mk() { [a, b, c] -> a + b + c }
  print(int_to_string(a))
  let z = match mk() { [] -> 0  _ -> 7 }
  print(int_to_string(z))
}

`kai run vec.kai`. Expected: mk, 6, mk, 7. Actual: mk, mk, mk, 6, 7.
```


## Native backend truncates long Int128 literal text to 63 characters

- id P229-B1, high, reproduced
- `stage2/llvm/llvm_ctx.h:433`

**Impact.** Silent wrong constant on the default backend, diverging from the C backend.

**Cause.** stage2/llvm/llvm_ctx.h, kai_llvm_const_i128_str: `char buf[64]` with the copy loop stopping at sizeof buf - 1, and no error.

**First report.** kai_llvm_const_i128_str silently truncates literal text to 63 characters, so long binary Int128 literals produce a wrong constant in the native backend.

A suffixed literal written as `0b1` followed by 70 zeros and `i128` (value 2^70). Only the first 63 binary digits are copied into buf[64], so the constant becomes 2^62, with no diagnostic.

Evidence: `char buf[64]; ... for (; i < len && n < sizeof buf - 1; i++)` stops without an error. parse_lexical.kai fixed_lit keeps the raw source digits in EFixed, kir_lower passes them unchanged as KFixedV(span), and emit_native_fn.kai:779 calls llvm_const_i128_str(..., span). Binary i128 literals up to 127 digits are valid. Found by reading the code, not by running it.

**Defence (confirmed-by-running).** With installed kai 0.210.2, let x = 0b1 followed by 70 zeros and i128 prints 4611686018427387904 (2^62) natively and 1180591620717411303424 (2^70) with --backend=c. 0b1 plus 63 zeros also prints 2^62 natively against 2^63 in C. No diagnostic. The cause is buf[64] in kai_llvm_const_i128_str.

**Reproduction.**

```
i128.kai (the literal is 0b1 followed by 70 zeros and i128):
fn main() : Unit / Console {
  let a = 0b10000000000000000000000000000000000000000000000000000000000000000000000i128
  print("#{a}")
}

`kai run i128.kai`. Expected: 1180591620717411303424 (2^70). Actual: 4611686018427387904 (2^62). `kai run --backend=c i128.kai` prints 1180591620717411303424.
```


## Protocol operations with arity 4 or more do not compile on the C backend (no kaix_proto_dispatch4)

- id P454-B1, medium, reproduced
- `stage0/runtime_llvm.c:2761`

**Impact.** A valid program fails to build with --backend=c, with a raw cc error. Native works. No wrong results.

**Cause.** stage2/compiler/kir_lower_fns.kai:501 builds the shim name "kaix_proto_dispatch" + arity for any arity, but stage0/runtime_llvm.c (lines 2749-2765) defines only 1 to 3, and there is no guard or diagnostic.

**First report.** Protocol dispatch shims exist only for arity 1 to 3, while the lowering builds the name from any arity with no guard.

`protocol Mix { mix(a: Self, b: Int, c: Int, d: Int) : Int }` with `impl Mix for Int` and `mix(1,2,3,4)`: `kai run --backend=c` fails with "call to undeclared function 'kaix_proto_dispatch4'". The native backend printed 10 for this program.

Evidence: Reproduced with the installed kaikai 0.210.2 from a scratch file under audit/tmp/p454. kir_lower_fns.kai:501 does cat2("kaix_proto_dispatch", int_to_string(arity)); git grep finds no proto_dispatch4 or higher definition.

**Defence (confirmed-by-running).** Ran the arity-4 protocol op with installed kai 0.210.2 in audit/tmp/def454: --backend=c fails with 'call to undeclared function kaix_proto_dispatch4'; the default native backend printed 10. The runtime defines only dispatch1..3 and kir_lower_fns.kai:501 builds the name from any arity.

**Reproduction.**

```
p4.kai: protocol Mix {\n mix(a: Self, b: Int, c: Int, d: Int) : Int\n}\nimpl Mix for Int {\n fn mix(a: Int, b: Int, c: Int, d: Int) : Int = a + b + c + d\n}\nfn main() : Unit / Stdout = Stdout.print("#{mix(1, 2, 3, 4)}"). `kai run p4.kai` prints 10. `kai run --backend=c p4.kai` fails with "__root__.c:50:10: error: call to undeclared function 'kaix_proto_dispatch4'" and 'kai: error: modular compile failed'. Expected 10.
```


## Positional record literals are not lowered inside impl methods or #[unstable] fns

- id P37-B2, medium, reproduced
- `stage2/compiler/desugar_pos_records.kai:95`

**Impact.** Valid programs are rejected with misleading diagnostics. Nothing is miscompiled. No documented limitation found in the grep of docs and the pass sources.

**Cause.** desugar_pos_records_decl (stage2/compiler/desugar_pos_records.kai) handles only DFn, DTest, DBench, DCheck and DConst. `_` passes DImpl, DUnstable and the other wrappers through unchanged.

**First report.** desugar_pos_records_decl passes DImpl, DUnstable and the other wrapper decls through unchanged, so positional record literals inside them are never lowered.

`let p = P { 1 + self, 2 }` inside an impl method, or inside a `#[unstable] pub fn`, fails with "field '' given more than once in P literal", "no field '' on P" and "missing fields". The same literal in a plain fn prints 4.

Evidence: Reproduced with kai 0.210.2: impl.kai, posunst.kai and control ctl.kai in <tmp>

**Defence (confirmed-by-running).** impl.kai and posunst.kai fail with "field '' given more than once in P literal", while ctl.kai prints 4. desugar_pos_records_decl has no DImpl or DUnstable arm and no earlier step compensates.

**Reproduction.**

```
`kai run impl.kai`:
type P = { x: Int, y: Int }
protocol Mk {
  mk(self: Self) : Int
}
impl Mk for Int {
  fn mk(self: Int) : Int {
    let p = P { 1 + self, 2 }
    p.x + p.y
  }
}
fn main() : Int / Console {
  Stdout.print(int_to_string(mk(1)))
  0
}
Expected: 4. Actual: rc=1, "field '' given more than once in P literal", "no field '' on P", "missing fields 'x', 'y' in P literal". The same literal in `#[unstable] pub fn mk` gives the same three errors. Control with a plain fn prints 4.
```


## A doc-strip error in an imported module disappears on the second build (user parse cache)

- id P46-B1, medium, reproduced
- `stage2/compiler/driver_front.kai:575`

**Impact.** An identical rebuild turns a compile failure into a success. The variant with a theory or closed kind outside the catalog, where a declaration is dropped, was not run (by reading only).

**Cause.** uc_resolve_decls (stage2/compiler/driver_front.kai) calls uc_write without checking that im_docs.diags is empty, and UcHit returns an empty diagnostics list.

**First report.** The user parse cache stores an imported module even when doc_strip_all reported errors, and a cache hit returns no diagnostics, so the error disappears on the next build.

An imported module with two module-level #[doc] attributes (or a `theory` or closed `kind` outside the catalog). The first build with --user-cache fails; an identical second build hits the blob and succeeds, with the offending declaration already dropped.

Evidence: Lines 573-580: uc_write is guarded only by cache_dir, content_hex and legacy, not by im_docs.diags. Line 560: UcHit -> UCDcls(decls, rows, []). The errors come from dsc_error in doc_attr.kai. tools/kai/cli_compile.kai passes --user-cache. Found by reading; not run.

**Defence (confirmed-by-running).** Ran installed kai 0.210.2 (same version as the clone) with a fresh XDG_CACHE_HOME and an imported module carrying two module-level #[doc]. The first `kai build` exits 1 on the duplicate module doc; identical second and third builds exit 0 and link. No guard in uc_write or uc_lookup.

**Reproduction.**

```
With a fresh XDG_CACHE_HOME. dm.kai:
#[doc("one")]

#[doc("two")]

#[doc("f")]
pub fn f() : Int = 1
main.kai:
import dm

fn main() : Int / Console {
  Stdout.print(int_to_string(dm.f()))
  0
}
Run `kai run main.kai` three times. Expected: the same error each time. Actual: run 1 gives rc=1 "second module-level `#[doc(...)]`"; runs 2 and 3 give rc=0 and print 1.
```


## Native backend: boxing an Int32/UInt32 fixed-vector element fails module verification

- id P64-B1, medium, reproduced
- `stage2/compiler/emit_native_vec.kai:470`

**Impact.** Valid programs that use an Int32/UInt32 fixed-vector element as a boxed value do not compile on the default backend. It is a compile-time failure, not a wrong result.

**Cause.** nfixed_box (stage2/compiler/emit_native_vec.kai, lines 470-471) declares the kaix_int32/kaix_uint32 parameter as i64 but passes the i32 element from nfixed_elem_ty, with no sext or zext.

**First report.** nfixed_box passes the raw i32 element straight to kaix_int32 / kaix_uint32 (line 471) while declaring the parameter i64; no sext or zext is emitted, unlike nemit_box_ret and nemit_raw_fixed_box.

A program that reads an element of a fixed Int32 vector, e.g. 'let xs: Vec[Int32]<3> = [1i32, 2i32, 3i32]; let a: Int32 = xs[1]', fails to compile on the native backend with 'kai: native module verify failed: Call parameter type does not match function signature!'. UInt32 takes the same path.

Evidence: Reproduced with the installed kai 0.210.2 (matches the repo VERSION): the verifier reports 'invoke ptr @kaix_int32(i32 %16)'. nfixed_elem_ty returns i32 for RwInt32/RwUInt32, and lines 470-471 declare i64. kai run also exited with status 0 through the pipe to head, so the exit code was not checked. UInt32 was read from the code, not run.

**Defence (confirmed-by-running).** Ran installed kai 0.210.2 for both Int32 and UInt32. The claimed repro is wrong: 'let a: Int32 = xs[1]' on a local literal compiles and prints 2. The bug does reproduce when the fixed vec crosses a function boundary, e.g. 'fn get(xs: Vec[Int32]<3>) : Int32 = xs[1]' then printing get(xs). With --backend=native it fails with 'native module verify failed' on 'call ptr @kaix_int32(i32 %8)', which is nfixed_box declaring i64 for an i32 value. The control 'let ys = [2i32]' prints [2] on both backends. The same program on --backend=c exits 0 but prints garbage (8134528), so the C backend has a separate silent wrong-output defect worth filing. Unrelated note: the audit clone has untracked files stage2/compiler/g, g.kai and sc.kai that I did not create or touch.

**Reproduction.**

```
m2.kai:
fn main() : Unit / Stdout {
  let xs: Vec[Int32]<3> = [1i32, 2i32, 3i32]
  let ys = [xs[0]]
  Stdout.print("#{ys}")
}
Command: kai build m2.kai. Expected: builds and prints [1] (with --backend=c it does). Actual: 'kai: native module verify failed: Call parameter type does not match function signature!  %7 = call ptr @kaix_int32(i32 %6)'. The UInt32 version (m4) fails the same way on kaix_uint32. Correction to the report: its own example, 'let a: Int32 = xs[1]' followed by print, builds and prints 2. The failure needs a path where the element is boxed, such as the list literal above.
```


## Postfix `!` returning early from `region {}` never pops the arena

- id P142-B1, medium, reproduced
- `stage2/compiler/kir_lower_exits.kai:344`

**Impact.** A valid program aborts after 64 early exits from a region. No prohibition of `!` inside a region was found by a grep of docs.

**Cause.** kir_lower_exits.kai lower_bang_split emits KRet after lower_exit_drops, which releases handles, held locals and tcrec entries but no arena. The arena pop exists only at the block's join (kir_lower_stmts.kai lower_region_block). A fix must also copy the returned None/Err out of the arena.

**First report.** A postfix `!` that returns early from inside `region { }` emits KRet without popping the region's arena. The pop is emitted only at the block's join (kir_lower_stmts.kai:142-167). Each early return leaves one arena pushed. A fix also has to copy the returned None/Err out of the arena before popping.

`fn once() : Option[Int] { region { let v = none()!  Some(v) } }`, with `none()` returning None, called repeatedly from a loop of 1000 iterations, aborts with `kai: region nesting exceeds 64`.

Evidence: lower_exit_drops (kir_lower_exits.kai:364-371) releases open handles, held locals and tcrec entries, and no arena. Reproduced with installed kai 0.210.2, which matches the clone's VERSION, native backend; scratch file at <tmp>

**Defence (confirmed-by-running).** Could not refute it. With installed kai 0.210.2 (native), in <tmp> 200 calls of a function doing `None!` inside `region {}` abort with 'kai: region nesting exceeds 64'. Two controls exit 0: the same code with Some (no early return), and None with a plain block instead of region. In the code, lower_bang_split emits lower_exit_drops then KRet, and lower_exit_drops has no arena pop. The only pops are at the block join (kir_lower_stmts.kai:155 and 163). The comment there saying an early fork cannot skip the pop does not hold for `!`. I did not test the C backend.

**Reproduction.**

```
bang.kai:
fn none() : Option[Int] = None

fn once() : Option[Int] {
  region {
    let v = none()!
    Some(v)
  }
}

fn loop(i: Int) : Unit / Stdout =
  if i == 0 { println("done") } else {
    let _r = once()
    loop(i - 1)
  }

fn main() : Unit / Stdout { loop(1000) }

`kai run bang.kai` (native): expected `done`; actual `kai: region nesting exceeds 64`.
```


## Nested as-pattern over a list pattern makes the compiler panic

- id P136-B1, medium, reproduced
- `stage2/compiler/kir_lower_match.kai:440`

**Impact.** The compiler panics on syntax the parser accepts.

**Cause.** kir_lower_match.kai lm_emit_arm looks only one level into PAs; an inner PAs falls to lm_emit_catchall_arm, so there is no length test and the inner binders are not bound.

**First report.** lm_emit_arm looks only one level into PAs, so a nested as-pattern over a list pattern takes the catch-all path: no length test and the inner binders are never bound. match_is_list, pat_is_list and list_arm_is_catchall all recurse, and lit_emit_arm and rec_emit_arm recurse too.

`match xs { a as b as [x] -> "one:#{x}:#{length(a)}:#{length(b)}"; _ -> "other" }` makes the compiler panic: `identity: local ... (x) of kaiu_n__f is read outside its scope`. `a as b as [] -> ...` panics the same way for `b`.

Evidence: Reproduced with installed kai 0.210.2 (`kai run`, native backend) in scratchpad/audit/tmp/p136 (n.kai, m.kai). The single `a as [x]` control compiles and prints correctly. The clone's code at lines 440-455 matches this behaviour.

**Defence (confirmed-by-running).** With installed kai 0.210.2, 'a as b as [x]' and 'a as b as []' panic ('read outside its scope'); the single 'a as [x]' control works. It also panics when b is never read in the source. lm_emit_arm (kir_lower_match.kai:440-455) looks only one level into PAs. No guard found; the failure is loud, not a silent miscompile.

**Reproduction.**

```
as1.kai:
fn f(xs: [Int]) : String = match xs {
  a as b as [x] -> "one:#{x}:#{length(a)}:#{length(b)}"
  _ -> "other"
}
fn main() : Unit / Stdout {
  println(f([7]))
  println(f([1, 2]))
}
`kai run as1.kai`: expected `one:7:1:1` then `other`; actual `panic: identity: local ... (x) of kaiu_as1__f is read outside its scope`.
The same happens with `a as b as [] -> "nil"` (local b), even when no binder is used.
```


## A char literal containing `}` or `"` inside `#{...}` breaks string lexing

- id P148-B4, medium, reproduced
- `stage2/compiler/lex.kai:1132`

**Impact.** Valid code is rejected with a misleading diagnostic. The failure is loud and binding the char with let works around it, so it could also be rated low; kept at medium because a valid program is rejected.

**Cause.** lex.kai lex_skip_interp handles braces and double quotes but not char literals.

**First report.** lex_skip_interp does not recognise char literals, so a `}` or `"` inside one ends the interpolation early or opens a phantom string.

`"a #{'}'} b"` fails with 'cannot parse the interpolated expression'. `"a #{ '"' }"` fails with 'unterminated string (newline in single-line string)'.

Evidence: Both executed with kai 0.210.2.

**Defence (confirmed-by-running).** `#{'}'}` gives 'cannot parse the interpolated expression'. `#{ '"' }` gives 'unterminated interpolation in string' (a different message from the claimed one, same cause: lex_skip_interp has no char-literal arm).

**Reproduction.**

```
lc1.kai:
fn main() : Unit / Stdout {
  println("a #{'}'} b")
}
`kai run lc1.kai`: expected `a } b`; actual `cannot parse the interpolated expression `'`: expected expression`.
lc2.kai with `println("a #{ '"' } b")`: expected `a " b`; actual `unterminated string (newline in single-line string)`.
Control: `let c = '}'` followed by `println("a #{c} b")` prints `a } b`.
```


## Closure specialisation does not see inside region { }, and the compiler panics on a capturing lambda

- id P25-B1, medium, reproduced
- `stage2/compiler/closure_spec_emit.kai:107`

**Impact.** Compiler crash on a valid program, on both backends.

**Cause.** cspec_kids (closure_spec_ast section, reported at closure_spec_emit.kai) has no ERegionBlk arm and falls to `_ -> []`, so the lambda is judged capture-free, inlined, and `k` is left out of scope.

**First report.** cspec_kids has no ERegionBlk arm, so closure specialisation cannot see inside a `region { }` block. A lambda whose region body captures a local is judged env-free, inlined, and the captured read is left dangling.

`fn each(xs, f: (Int) -> Int) : [Int]` (recursive map); in main `let k = 10; each([1, 2], x => region { x + k })`. The compiler panics: 'identity: local ... () of kaiu_rg__each__cspec__... is read outside its scope'.

Evidence: Reproduced with installed kai 0.210.2 (the repo VERSION is also 0.210.2). Binding the same lambda with `let g = ...` and passing `g`, which skips specialisation, prints [11, 12]. expr_positions.kai:111 does list ERegionBlk's child; the `_ -> []` arm here drops it.

**Defence (confirmed-by-running).** With installed kai 0.210.2, the `region { x + k }` lambda panics the compiler ('identity: local ... is read outside its scope'). The same program with `x + k` and no region prints [11, 12]. cspec_kids has no ERegionBlk arm, while xp_positions does. It is a compiler panic on a valid program, not a silent miscompile.

**Reproduction.**

```
rg.kai:
fn each(xs: [Int], f: (Int) -> Int) : [Int] =
  match xs {
    [] -> []
    [x, ...rest] -> [f(x), ...each(rest, f)]
  }

fn main() : Unit / Stdout {
  let k = 10
  println("#{each([1, 2], x => region { x + k })}")
}
`kai run rg.kai` (also with --backend=c). Expected: [11, 12]. Actual: 'panic: identity: local N () of kaiu_rg__each__cspec__... is read outside its scope'. Control: `let g = x => region { x + k }` and then `each([1, 2], g)` prints [11, 12].
```


## Handler clause parameters inside a spawned thunk are treated as outer captures

- id P25-B2, medium, reproduced
- `stage2/compiler/cont_crossing.kai:293`

**Impact.** A valid program is rejected with a wrong diagnostic. The alias and return-binder variants are inferred from the code and were not run.

**Cause.** `binders` in cont_crossing.kai has no EHandle case, so clause parameters are not counted as binders declared inside the thunk, and own_ref reports them as outer captures.

**First report.** `binders` claims to collect every binder declared inside the thunk but has no EHandle case, so handler clause parameters (and by the same omission the alias and return binder) are taken for captures from outside.

Inside `Spawn.spawn(() => handle { Give.give(seq.range(1, 4, 1)); 0 } with Give { give(s, resume) -> { let n = list_length(seq.to_list(s)); resume(()); n } })` the compiler rejects the program with 'a thunk run on another fiber cannot capture a lazy sequence', although `s` is bound inside the thunk.

Evidence: Reproduced with installed kai 0.210.2 for a clause parameter; the alias and return binder cases follow from the code and were not run.

**Defence (confirmed-by-running).** A handler clause parameter `s` inside a Spawn thunk is rejected as a captured lazy sequence by 0.210.2. binders() has no EHandle case. The alias and return binder cases are by reading only.

**Reproduction.**

```
cc.kai:
import seq

effect Give {
  give(s: seq.Seq[Int]) : Unit
}

fn main() : Unit / Stdout + Spawn {
  let f = Spawn.spawn(() => handle {
    Give.give(seq.range(1, 4, 1))
    0
  } with Give {
    give(s, resume) -> {
      let n = list_length(seq.to_list(s))
      resume(())
      n
    }
  })
  println("#{Spawn.await(f)}")
}
`kai run cc.kai`. Expected: compiles and runs. Actual: 'error: a thunk run on another fiber cannot capture a lazy sequence' pointing at `s` in `seq.to_list(s)`. Control: the same thunk called directly on the current fiber prints 4.
```


## Nursery capability rewrite skips EIntrinsic and ERegionBlk, so n.spawn/n.await inside a while body panics the compiler

- id P37-B1, medium, reproduced
- `stage2/compiler/desugar_nursery.kai:625`

**Impact.** Compiler crash when using a nursery capability inside a loop body, a plausible valid program. The matching omission in check_brand_kind is confirmed by reading only; its effect is hidden by the panic.

**Cause.** rewrite_nursery_caps_kind in desugar_nursery.kai sends EIntrinsic (which loop bodies become in resolve) and ERegionBlk to the `_` leaf arm, so capability calls inside them are never rewritten. check_brand_kind also skips both forms.

**First report.** rewrite_nursery_caps_kind sends EIntrinsic and ERegionBlk to the '_' leaf arm, although both hold sub-expressions, so capability calls inside them are never rewritten. check_brand_kind (line 345) skips the same two forms, so a brand mismatch there would also go unchecked.

Inside nursery { n -> ... }, using n.spawn or n.await inside `region { }` or inside the body of `while { } { }` (import loop) panics the compiler: 'panic: identity: local N () of kaiu_main is read outside its scope'.

Evidence: Reproduced with installed kai 0.210.2 (equal to the repo VERSION). Scratch files region_ok.kai and nloop.kai in <tmp> The same while loop without n passes this stage differently only when the cap is unused; a string interpolation using n works. resolve.kai makes loop calls into EIntrinsic, and ast_map.kai maps both forms.

**Defence (confirmed-by-running).** With kai 0.210.2 (equal to VERSION), region_ok.kai and nloop.kai panic with 'identity: local N () of kaiu_main is read outside its scope'. The controls region_plain, nloop2 and interp run. The rewrite's '_' arm skips EIntrinsic and ERegionBlk. The check_brand_expr '_ -> errs' gap was confirmed by reading only: mism.kai panics in the rewrite stage problem before showing any brand diagnostic.

**Reproduction.**

```
nl.kai:
import spawn
import loop

fn task() : Int = 7

fn main() : Unit / Console + Spawn + Mutable {
  nursery { n ->
    var i := 0
    while { i < 2 } {
      let f = n.spawn(task)
      Stdout.print(int_to_string(n.await(f)))
      i := i + 1
    }
  }
}
`kai run nl.kai`. Expected: 7 and 7. Actual: 'panic: identity: local N () of kaiu_main is read outside its scope'. Control: the same program with Spawn.spawn/Spawn.await prints 7 7. `region { n.spawn(task) ... }` panics the same way, although there the program is invalid (Spawn inside region is rejected by design, shown with Spawn.await), so the panic replaces the proper diagnostic. `region { n2.await(f) }` with a fiber from n1 also panics, where without `region` it gives the sibling-nursery brand mismatch error.
```


## A handler with two return clauses is accepted and the first one is silently discarded

- id P166-B1, medium, reproduced
- `stage2/compiler/parse_control.kai:708`

**Impact.** A handler clause the user wrote is dropped without any diagnostic. It only happens with an already mistaken program.

**Cause.** op_clause_done (stage2/compiler/parse_control.kai, around line 708) sets `ret: Some(HR(...))` without checking whether a.ret is already Some. docs/effects.md describes a single optional return clause and documents no last-one-wins rule.

**First report.** A handler with two `return` clauses is accepted without a diagnostic. `op_clause_done` overwrites `a.ret`, so the earlier clause is silently discarded.

`handle { Ask.ask() } with Ask { ask(resume) -> resume(1)  return(x) -> x + 100  return(x) -> x + 200 }` compiles and prints 201. The first return clause is dropped, whereas duplicate lifecycle clauses are rejected with "duplicate `...` clause in handler".

Evidence: Line 708 sets `ret: Some(HR(...))` without checking `a.ret`. Reproduced with installed kai 0.210.2 (`kai run` in the scratch folder <tmp> with output 201.

**Defence (confirmed-by-running).** I ran the two-return program with installed kai 0.210.2 (native) in audit/tmp/def166/ret.kai; it compiled with no diagnostic and printed 201. op_clause_done (parse_control.kai:708) overwrites a.ret without checking it, and the AST holds one return clause, so later passes cannot see the dropped one. A grep of compiler, docs, examples, tests and stdlib found no documented last-one-wins rule and no duplicate-return diagnostic, only the one for lifecycle clauses (line 729).

**Reproduction.**

```
h1.kai:
'''
effect Ask { ask() : Int }
fn main() : Unit / Stdout {
  let r = handle { Ask.ask() } with Ask {
    ask(resume) -> resume(1)
    return(x) -> x + 100
    return(x) -> x + 200
  }
  Stdout.print("#{r}")
}
'''
`kai run h1.kai`
Expected: a compile error such as ``duplicate `return` clause in handler``. Actual: it compiles and prints 201 (rc=0). With only the first return clause it prints 101. A duplicated `initially` clause is rejected with ``duplicate `initially` clause in handler``.
```


## Polymorphic recursion at a growing unit hangs the compiler

- id P157-B2, medium, reproduced
- `stage2/compiler/monomorph_growth.kai:57`

**Impact.** The compiler never terminates and gives no diagnostic, in a rare kind of program.

**Cause.** grows_from (stage2/compiler/monomorph_growth.kai) ignores the unit list of MonoTuple, and ty_has_proper_sub/ty_children look only at types, so growth in units is never detected and monomorphisation keeps creating specialisations.

**First report.** The growing-type check ignores units (grows_from drops MT's unit list and ty_children drops the unit of TyDimT), so polymorphic recursion at a growing unit is never rejected and monomorphisation does not finish.

`fn grow[u: Measure](x: Real<u>, n: Int) : Int = if n == 0 { 0 } else { grow(x * x, n - 1) }` called as grow(1.0<m>, 3): kai build runs at 100% CPU with no diagnostic (killed after 55 s). The same program with grow(x, n - 1) builds and prints 0.

Evidence: Reproduced with installed kai 0.210.2. `sample` shows monomorphise -> generate_specs_iter -> emit_spec -> discover_new_tuples -> add_new_tuple -> units_concrete -> unit_canon. Files in scratchpad/audit/tmp/p157g.

**Defence (confirmed-by-running).** The growing-unit program gave no diagnostic and did not finish within 40 s (I killed it, rc=137); the non-growing control builds and prints 0. By reading, grows_from ignores the unit list, ty_children drops TyDimT's unit, and generate_specs_iter has no other cap. I did not check whether the exponent would eventually overflow.

**Reproduction.**

```
hang.kai: fn grow[u: Measure](x: Real<u>, n: Int) : Int = if n == 0 { 0 } else { grow(x * x, n - 1) }

unit m

fn main() : Unit / Stdout = print("#{grow(1.0<m>, 3)}")
`kai build hang.kai -o hang`. Expected: a 'polymorphic recursion at a growing type' error. Actual: no output, killed after 30 s. Controls: grow(x, n - 1) builds and prints 0; `fn grow[t](x: t, n: Int)` recursing on [x] gets the growth error.
```


## Modular runtime bitcode merge does not refuse a foreign-architecture bitcode

- id P229-B2, medium, reproduced
- `stage2/llvm/llvm_emit.h:271`

**Impact.** The safety check is missing on the default modular path; needs a mismatched install or KAI_INCLUDE. No miscompile was shown, since the foreign bitcode was a one-function stub.

**Cause.** stage2/llvm/llvm_emit.h: kai_llvm_bc_arch_clash is called only in kai_llvm_link_runtime_bc; kai_llvm_link_runtime_bc_modular (and kai_spare_parse) overwrites the triple and links without checking.

**First report.** The modular runtime-bitcode merge (and the pre-parsed spare module) skips kai_llvm_bc_arch_clash. It overwrites the triple and links bitcode built for any architecture.

A runtime_inline.bc built for x86_64 and found by an arm64 build (copied install tree, or KAI_INCLUDE pointing at it): native-modular relabels it to the host triple and links it. The whole-program path refuses the same input.

Evidence: Lines 88-89 say foreign-arch bitcode 'links without complaint once its triple is overwritten, and miscompiles; refuse it'. kai_llvm_bc_arch_clash is called only at line 126. Lines 270-274 overwrite the triple with no check, and kai_spare_parse does not check either.

**Defence (confirmed-by-running).** With an x86_64-unknown-linux-gnu bitcode as runtime_inline.bc in a scratch KAI_INCLUDE on arm64, kai build merged it (only LLVM 'unrecognized processor x86-64' warnings) and produced a binary. The same file as runtime_llvm.bc on the whole-program path (KAI_NATIVE_CORE_OBJ=0, MODULAR=0) is refused with 'is for x86_64-unknown-linux-gnu'. The probe bitcode was a one-function stub, so miscompilation itself was not observed. It takes a mismatched or copied install to trigger.

**Reproduction.**

```
On arm64: cp -R ~/.kaikai/share/kaikai/include inc; echo 'int kai_x86_probe(void){return 1;}' > e.c; clang -target x86_64-apple-macos14 -O2 -emit-llvm -c e.c -o inc/runtime_inline.bc; KAI_INCLUDE=$PWD/inc kai build hello.kai -o h1 (hello.kai: fn main() : Unit / Console = print("hi")).
Expected: refusal '... is for x86_64..., but this build targets arm64...'. Actual: rc=0 (only LLVM 'penryn is not a recognized processor' noise) and ./h1 prints hi.
Control: remove inc/runtime_inline.bc and put the x86_64 file at inc/runtime_llvm.bc: rc=1 with that exact arch message.
```


## [low, confirmed once] stage2/compiler/desugar_brand.kai:354

The nursery capability accepts cancel_all as an operation, but the Spawn effect has no such op or handler.

`nursery { n -> n.cancel_all() }` passes is_nursery_cap_op and is rewritten to Spawn.cancel_all, an operation that does not exist, so a call the capability and docs advertise cannot work. Not reproduced by compiling.

Evidence: nursery_cap_op_names lists cancel_all. stdlib/effects/concurrent.kai's Spawn effect does not declare it. docs/lane-experience-issue-959.md lists this as a known, unfixed follow-up.

Defence (confirmed-by-running): With installed kai 0.210.2 (not a build of the clone), `import spawn` plus `nursery { n -> n.cancel_all() }` fails with "unknown op `cancel_all` on effect `Spawn`". It is a compile error with a clear diagnostic, not a miscompile. In a control run, `n.bogus_op()` (not in the list) panics the compiler with 'identity: local ... is read outside its scope'. So just removing cancel_all from the list would probably turn the clean error into that panic. The fix needs a diagnostic for unknown capability ops, or a real cancel_all op.


## [low, confirmed once] stage2/compiler/ast_binders.kai:412

The naming-convention walk never checks the binder of a handler's return(x) clause: ret_binder_facts returns [] in both arms.

A handler clause 'return(Bad) -> Bad + 1' builds and runs (prints 2), while 'fn f(Bad: Int)' is rejected with 'parameter names must start with a lowercase letter'.

Evidence: Lines 412-415: Some(HR(_, _, _, _)) -> []. Reproduced with installed kai 0.210.2 (same as VERSION) in the audit tmp/p16r folder.

Defence (confirmed-by-running): Ran installed kai 0.210.2 (matches VERSION): a handler with 'return(Bad) -> Bad + 1' builds and prints 2, while 'fn f(Bad: Int)' is rejected for the lowercase rule. ret_binder_facts returns [] in both arms although HReturn is HR(Binder, Expr, Int, Int), and clause params are checked. I found no guard elsewhere.


## [low, confirmed once] stage2/compiler/cache_delta.kai:191

Scheme canonicalisation renumbers the quantified unit-variable list (dvs) but leaves the UVar ids inside TyDimT bodies unchanged

Two exported unit-generic schemes equal up to renaming, e.g. Scheme(dvs=[5], (Real<u5>) -> Real<u5>) and the same with u9, canonicalise to dvs=[rank] with bodies still holding u5 and u9. The interface hash differs, so importers miss the typed-module cache spuriously; the canonical scheme's quantifier no longer matches its body.

Evidence: canon_ty: TyDimT(inner, u) -> CT(TyDimT(ci, u), vr2) keeps u, while canon_scheme_dvs remaps dvs with canon_int_list (line 303). The doc at line 266 promises byte-identical output for schemes equal up to var renaming. Found by reading; not reproduced.

Defence (confirmed-by-reading): canon_scheme renumbers dvs through the shared VarRemap, but the canon_ty TyDimT arm keeps u unchanged, so body UVar ids are never remapped. Declared unit parameters do become UVar(id) (unit_resolve_tparams), and no earlier normalization was found before tyentry_pairs calls canon_scheme. This breaks the doc's byte-identical promise. The main effect is a spurious hash change and cache miss. Not run: canon_scheme is compiler-internal and reaching it would need a compiler build.


## [low, confirmed once] stage2/compiler/borrow_infer.kai:210

binf_lent_args_ok rejects a slot-0 local that is not the parameter under analysis.

A non-pub fn that only inspects parameter p (match p with arms that bind nothing) and also calls array_length(q) on another local q: for nm = p, head is local_eq(q, p) = false, so p is not inferred as borrowed. It is a missed borrow (conservative, not unsound).

Evidence: Line 209-212: `ELocal(u) -> local_eq(u, nm)`, while binf_args_ok for the same situation (line 299) is `not local_eq(u, nm)`. For a slot lent to the callee, any ELocal should be accepted. Reached via binf_lends_slot0 for array_get/array_length/vec_get/vec_length (core_builtins.kai:367-382). Found by reading; not reproduced by running.

Defence (confirmed-by-running): Installed kaic2 0.210.2 with --emit=kir: a function that matches on p and calls array_length(q) emits lent(p_0, &q_1), while the controls without that call emit &p_0. binf_lent_args_ok rejects any other local in slot 0. This is a missed borrow, not unsoundness.


## [low, confirmed once] stage2/compiler/borrow_infer.kai:120

Any string literal in a body disqualifies every parameter from borrow inference.

A non-pub fn that matches on p with no binders and has an arm returning or passing a literal such as "red": binf_uses_ok reaches EStr and returns false, so p is taken as owned.

Evidence: `EStr(_, _) -> false` under the comment 'Interpolation reads ... are owned'. EStr is a plain literal here (ast.kai:62); interpolation is SfInterp (ast.kai:255), a separate surface node that does not mention nm unless its holes do. Missed optimisation, found by reading; not reproduced by running.

Defence (confirmed-by-running): Same method: a function with a string literal bound by let emits lit_eq(p_0), while the control with an integer emits &p_0. EStr returns false in binf_owned_ok regardless of the parameter. Missed optimisation only.


## [low, confirmed once] stage2/compiler/driver_enclosing.kai:529

The signature-help call finder does not descend into many expression and statement forms: handle, record literal, list, range, `!`, region block, dispatch pipe, unit literal, match guards, assert, assignment and index assignment.

A library-mode `# @probe sig L:C` with the position inside `foo(1, 2)` written in a `handle { ... }` body, in `[foo(x)]`, or in `assert foo(x)` returns no signature, or the signature of an enclosing outer call instead of foo.

Evidence: find_enc_call_expr_kind ends in `_ -> acc` (line 529) and matches guards away with `Arm(_, _, body)` (544). find_enc_call_stmt handles only SLet, SExprStmt and SVar (556-561). lib_signature_at (driver_lib_query.kai:295) is its consumer. Found by reading the code; not reproduced by running.

Defence (confirmed-by-running): Ran installed kaic2 0.210.2 with --library-mode on scratch files. For `wrap([foo(1, 2)])` with the probe inside foo's arguments, the answer was wrap. For `assert foo(1, 2) == 3` it was also wrap, a call from an earlier declaration. A probe inside a handle body returned an unrelated `print` with type `?`, not foo. The control `= foo(1, 2)` returned foo. The `print` result suggests find_enc_call also picks calls from other modules' declarations, a separate issue I did not trace.


## [low, confirmed once] stage2/compiler/const_pattern.kai:373

A constant with a self-reference that also sits in a larger cycle is reported twice: once from the self-loop list and once from its SCC group.

`const A : Int = A + B` / `const B : Int = A` emits two 'constant `A` is defined in terms of itself' errors at the same position (notes 'runs through A' and 'runs through A, B').

Evidence: Reproduced with installed kai 0.210.2. scc_groups returns groups of two or more members, and line 373 appends self-loops without excluding members already in a group.

Defence (confirmed-by-running): `const A = A + B; const B = A` emits two errors for A at the same position (notes 'through A' and 'through A, B'). It is a duplicate diagnostic on a program that is already invalid.


## [low, confirmed once] stage2/compiler/driver_modes.kai:362

A malformed --batch-list line (no tab) is silently dropped, although the comment says it is reported.

A list file whose line is `a.kai out.c` (space instead of tab) yields no entry; if every line is like that, run_batch_list takes the `[] -> 0` arm and exits 0 having compiled nothing, with no message.

Evidence: parse_batch_entries_loop: `_ -> parse_batch_entries_loop(rest, acc)`; driver.kai run_batch_list: `match entries { [] -> 0`. Found by reading, not run.

Defence (confirmed-by-running): Ran the installed 0.210.2 kaic2 with --batch-list on a file whose only line was 'a.kai out.c': exit 0, no message, nothing compiled. The dropping arm is driver_modes.kai:361 and run_batch_list returns 0 on an empty list. The only in-repo user found is tools/batch-isolation.sh, and the flag is internal.


## [low, confirmed once] stage2/compiler/driver_policy.kai:333

--explain walks only unwrapped DFn and DTest bodies, so segment-running handles elsewhere get no note.

A root file with a `handle` that runs on a stack segment inside a `bench` or `check` block (or a const initialiser, or a declaration still under an annotation wrapper) produces no note under --explain.

Evidence: explain_decl uses the local decl_body, whose fallback is `_ -> None`; the shared decl_bodies.decl_body covers DBench, DCheck, DConst and unwraps wrappers. Found by reading, not run; whether wrappers survive into tp.decls was not verified.

Defence (confirmed-by-running): With installed 'kai build --explain' (0.210.2, matching the clone's VERSION), the same segment-running handle got a note in a fn and a test but none in a bench or a check, although docs/info/effects.md:378 promises one for each. Diagnostic only. A const initialiser case also printed nothing but had no control proving it is a segment handle there; the annotation-wrapper case was not run; and I did not verify that swapping decl_body alone fixes it.


## [low, confirmed once] stage2/compiler/cover.kai:81

Line coverage drops a `pub const` marked `#[unstable]`. `cv_decl` matches only a bare `DConst`; a `DUnstable(DConst)` falls to `cv_named_bodies`, where the body's owner is `fnid_none()` and is returned unprobed.

A file with `#[unstable]`, `#[doc("A.")]`, `pub const A : Int = 41 + 1`, a `main` and a `test` reading A, run with `kai test --coverage --json`: the coverage lines are `{}` and coverable is only the `main` line. Without `#[unstable]`, the const's line is both covered and coverable.

Evidence: Reproduced with installed kai 0.210.2, the same version as the repo. Without the attribute: coverage {"dp.kai":[2]}, coverable [2,4]. With it: coverage {}, coverable [5]. surface_lower.kai:121 keeps the DUnstable wrapper, and symtab.kai:615-616 passes `fnid_none()` for DConst, which cover.kai:100 skips.

Defence (confirmed-by-running): Ran installed kai 0.210.2 with kai test --coverage --json in a scratch folder. With #[unstable] on the pub const: coverage lines {} and coverable [5] (main only). Without it: covered [2] and coverable [2,4]. cv_decl matches only a bare DConst, so the wrapped form falls through to cv_named_bodies. It affects coverage reporting only; the program's behaviour is unchanged.


## [low, confirmed once] stage2/compiler/emit_native_fx.kai:820

nemit_perform_with never frees the argument buffer it gets from nemit_perform_argbuf.

Compiling any program with effect performs on the native backend leaks one KaiLlvmBuf per perform site.

Evidence: argbuf (line 820) is passed to nemit_perform_indirect, which only calls native_build_call. kai_native_build_call (llvm/llvm_ctx.h:748) does not free the buffer, and every other caller frees explicitly (ncall_finish, nemit_call_freeing). No llvm_buf_free follows before the function returns.

Defence (confirmed-by-reading): nemit_perform_argbuf returns a malloc'd KaiLlvmBuf. nemit_perform_indirect passes it to kai_native_build_call (llvm_ctx.h:748), which does not free it in either the call or invoke path, and nemit_perform_with never calls llvm_buf_free. The leak is compile-time only, one small buffer per perform site.


## [low, confirmed once] stage2/compiler/emit_native_fx.kai:257

The jmp_buf stack slot is four times larger than needed: sizeof(jmp_buf) in bytes is used as a count of i32 elements.

Each `handle` frame on the native backend reserves 4*sizeof(jmp_buf) bytes of stack. This wastes stack, noticeably with recursive handlers or small fiber stacks.

Evidence: llvm_build_array_alloca(b, native_ctx_i32t, jmpsz, ...) with jmpsz = kai_jmpbuf_size() = sizeof(jmp_buf) (stage0/runtime_llvm.c:1873). kai_llvm_build_array_alloca passes both straight to LLVMBuildArrayAlloca. The comment at 253-255 intends i8.

Defence (confirmed-by-running): Built a handle program with installed kai 0.210.2 (native) and disassembled it: kaiu_h__run does `bl kai_jmpbuf_size; lsl x9, x0, #2` before the dynamic stack allocation. sizeof(jmp_buf) is 192 here, so 768 bytes are reserved per handle frame. A fix to i8 should set alignment explicitly, because jmp_buf may need more than 1-byte alignment.


## [low, confirmed once] stage2/compiler/evidence.kai:309

obl_walk's catch-all `_ -> acc` swallows ELambda and ERegionBlk, so effect ops performed inside them are never recorded by --dump=evidence-obligations or in the local counts of --dump=evidence-arity.

`fn in_lambda() : Unit / Log = { let f = () => Log.note("x"); f() }` dumps `fn in_lambda` with no obligation, while `fn direct() : Unit / Log = Log.note("y")` dumps `Log (via note) -> forwarded-caller-param`.

Evidence: Reproduced for the lambda case with the installed kaic2 0.210.2 on a scratch file. ERegionBlk has no arm either (read from source, not run). infer_program.kai:126 and 149 walk both. Only the diagnostic dumps are affected, since the collision check uses the typer's resolution record.

Defence (confirmed-by-running): Ran the installed kaic2 (libexec, KAIKAI_STDLIB_PATH set) on scratch files: `fn in_lambda` and `fn rg() : Unit / Log = region { Log.note("z") }` list no obligation, while `fn direct` lists `Log (via note) -> forwarded-caller-param`. Only the diagnostic dumps are affected: obl_walk's callers are the two dumps, and the collision check reads the typer's resolution record.


## [low, confirmed once] stage2/compiler/driver_imports.kai:266

Lex errors and same-module name collisions in imported modules are counted but their diagnostics are not kept for --diags-json.

`--diags-json` on a root importing a module with a lex error, or with two `fn foo`: the JSON has a failing status with no diagnostic for the cause.

Evidence: Line 266 calls rs_bump_errs; report_errors (driver_core_load.kai:54) returns only 0 or 1. Lines 332-333 use rs_bump_errs_by with the int from validate_module_same_module_collisions, which discards the diagnostic lists. Only rs_report adds to rs.diags.

Defence (confirmed-by-running): `kai build --diags-json` on a root importing a module with an unterminated string, and another with a duplicate `fn foo`: both print {"status": 1, "diagnostics": []} while stderr shows the error.


## [low, confirmed once] stage2/compiler/driver_kinds.kai:392

The positional-record halt in stage_alias omits nominal_row_diags and extern_type_diags from the verdicts it emits.

A file with both an unbound row variable in a nominal type (or a non-C type in an extern signature) and a positional record arity error, run with --diags-json: the document lacks the first diagnostic.

Evidence: Lines 379-398 build kvds without either list, while stage_lower's front_vds includes vd_rendered(nominal_row_diags) and vd_rendered(extern_type_diags) (driver_lower.kai:286, 292). vd_exit writes only the verdicts passed to it.

Defence (confirmed-by-running): With an unbound row variable plus a positional record arity error, stderr shows both but the JSON has only the arity one. The row-variable file alone does list its diagnostic in the JSON. The extern_type_diags half was confirmed by reading only (absent from kvds).


## [low, confirmed once] stage2/compiler/driver_lib_query.kai:422

The `symbols` probe (LSP documentSymbol) omits axiom declarations.

A root file with a top-level `axiom` and a `# @probe symbols 1:1`: the axiom is missing from the symbols list.

Evidence: lib_collect_symbols walks the surface decls, taken before lower_axioms, and lib_decl_to_symbol has no DAxiom arm, so it falls to `_ -> None`; lib_decl_to_completion does handle DAxiom.

Defence (confirmed-by-running): `kai build --library-mode` with a root `axiom my_ax` and `# @probe symbols 1:1` lists only `main`. A `complete` probe on the same kind of file does include my_ax.


## [low, confirmed once] stage2/compiler/emit_c_shims.kai:84

write_ffi_header discards the Result of __file_write, so a failed write of kai_ffi.h is silent.

`kaic2 --ffi-header-out <unwritable or missing dir>/kai_ffi.h` on a program with an extern C struct reports no error; the later C compile of the shim then fails on a missing header or uses a stale one.

Evidence: tools/kai-builtins.txt:115 types __file_write as Result[Unit, String]; line 84 is `let _ = __file_write(...)`, and driver_mono.kai:395 binds the Unit result to _ffi_header.

Defence (confirmed-by-reading): write_ffi_header discards the Result of __file_write, and driver_mono binds the Unit. The kai driver mkdirs a scratch directory first, so failure needs an unusual condition (disk full, or a direct kaic2 --ffi-header-out to a bad path) and then surfaces later as a missing header in the C compile. write_ffi_check ignores its result the same way. My attempt to run kaic2 directly failed on a baked-in core path, so this was not run.


## [low, confirmed once] stage2/compiler/interp_check.kai:82

ic_kids has no ERegionBlk arm, so the `_ -> acc` catch-all skips interpolations inside `region { }`.

`region { println("a #{.}") }` does not get the interpolation diagnostic. It is rejected later with the generic '`.` placeholder used outside lambda-expected position'.

Evidence: Reproduced with kai 0.210.2. Outside the region the same line reports '`.` inside `#{...}` is not in a pipe stage'.

Defence (confirmed-by-running): Inside region { } the output is the generic '.' placeholder error; outside it is the interpolation-specific diagnostic. The program is still rejected, so only the message is worse.


## [low, confirmed once] stage2/compiler/kir_lower_match.kai:453

In a list match, an arm `a as b` whose inner pattern is a plain binder binds only the outer name: PAs falls to lm_emit_catchall_arm, and lm_bind_whole ignores the inner pattern.

`match xs { [] -> 0; a as b -> length(a) + length(b) }` makes the compiler panic: `identity: local ... (b) of kaiu_o__f is read outside its scope`.

Evidence: Reproduced with installed kai 0.210.2 (scratchpad/audit/tmp/p136/o.kai). lm_bind_whole's PAs(b, _) arm at line 494 discards the inner pattern.

Defence (confirmed-by-running): With installed kai 0.210.2, a list match arm 'a as b' panics ('local (b) is read outside its scope'). lm_bind_whole's PAs(b, _) arm drops the inner pattern. It is a loud compiler panic on an unusual pattern.


## [low, confirmed once] stage2/compiler/lint.kai:84

catchall_findings (and fx_labels via effect_findings) return source order, but prepend_tagged followed by the final list_reverse expects newest-first input, so several findings in one fn print in reverse.

A fn with catch-all matches on lines 8 and 9 reports 9:11 before 8:11.

Evidence: Executed `kai lint` 0.210.2 on a two-match fn. The effect-row ordering was traced, not executed.

Defence (confirmed-by-running): `kai lint` on a function with catch-all matches on lines 2 and 3 reports 3:11 before 2:11. Only output order is affected. The effect-row half was not run.


## [low, confirmed once] stage2/compiler/parse_state.kai:759

The nesting-depth check (nest_first_over) does not look at `#[json(default = <expr>)]` expressions of record fields: a DType falls into `_ -> acc`.

A record field default made of a left-nested chain of far more than 256 terms (1 + 1 + ... + 1) is not rejected with 'nesting exceeds 256 levels', unlike the same expression in a fn body or const, and later recursive passes walk it unbounded. Found by reading only, not reproduced.

Evidence: nd_decl covers only fn, test, bench, check, const and impl bodies. symtab.decl_exprs (symtab.kai:536) shows that record field json defaults are also evaluated expressions, and it is not the function used here.

Defence (confirmed-by-running): With installed kai 0.210.2, a const of 1000 `1 + ...` terms is rejected with 'nesting exceeds 256 levels'. The same chain in `#[json(default = ...)]` passes typecheck. With #[derive(Json)] it builds and runs at 300, 1000 and 100000 terms, printing the sum. So the limit is not enforced there, but no crash or miscompile appeared up to 100000 terms. nest_first_over runs at parse time, before derive expansion, and its walk skips DType.


## [low, confirmed once] stage2/compiler/parse_type_decls.kai:693

The diagnostic for a bad `extern "js" opaque` type name says it follows `extern "C" opaque`.

`extern "js" opaque foo` reports "expected an uppercase type name after `extern \"C\" opaque`".

Evidence: extern_js_decl (line 505) calls extern_opaque_decl(..., true), but the message at line 693 ignores the `js` flag.

Defence (confirmed-by-running): With installed kai 0.210.2, `extern "js" opaque foo` reports "expected an uppercase type name after `extern \"C\" opaque`". The message at line 693 ignores the js flag.


## [low, confirmed once] stage2/compiler/parse_type_decls.kai:600

Errors in an `extern "kai"` symbol are reported as `extern "C"` errors.

`extern "kai"(123) fn f() : Int` reports "expected a C-symbol string literal inside `extern \"C\"(...)`". An invalid symbol string likewise mentions `extern "C"("<symbol>")`.

Evidence: extern_kai_decl (line 567) reuses parse_optional_c_override, whose messages at lines 600 and 623 hardcode the "C" ABI. Found by reading the code, not run.

Defence (confirmed-by-running): `extern "kai"(123)` reports "expected a C-symbol string literal inside `extern \"C\"(...)`". `extern "kai"("a-b")` reports "invalid C symbol override", which does not itself name extern "C". By reading, only the missing-paren message at the end of c_symbol_override also hardcodes `extern "C"("<symbol>")`, so the claim's note about the invalid-symbol case is slightly off.


## [low, confirmed once] stage2/compiler/tail_report.kai:32

`tailreport_declared` strips everything up to the last `__` to remove a module prefix, which also truncates user function names that contain a double underscore.

A function declared `parse__head` that gets the non-guaranteed tail-call warning is reported as `head`.

Evidence: Line 32 is `unwrap_or(last(split(base, "__")), base)`. kir_tail_report.kai:61 passes `sym_name(kp.tab, s)`, the declared or specialised name. Found by reading the code, not reproduced.

Defence (confirmed-by-running): Installed kai 0.210.2: a copy of examples/tco/tail_ensures_self.kai with the function renamed to parse__head warns "`head` is called in tail position in `head`". No guard exists; the cause is last(split(base, "__")) at tail_report.kai:32. It only affects the wording of a diagnostic.


## [low, confirmed once] stage2/compiler/monomorph.kai:126

find_first_leak_in_kind's `_ -> None` also swallows ERegionBlk, EIntrinsic and ESurface, which the counting walker does visit. emit_spec records a leak only when first_spec_leak is Some, so such a leak is dropped silently.

A spec body whose only residual TyVarT/UVar is on a node inside a region block: count_spec_leaks > 0 but first_spec_leak = None, so no MLeakRec and no diagnostic.

Evidence: Code read only (latent; no program producing such a leak was built). Compare monomorph.kai:101-127 with monomorph_subst.kai:480-481 and the ERegionBlk arm of count_tyvar_in_kind; the gate is monomorph_pass.kai:199-213.

Defence (confirmed-by-reading): find_first_leak_in_kind falls to None for ERegionBlk, EIntrinsic and ESurface, which count_tyvar_in_kind visits. emit_spec computes the count only inside the Some branch, so such a leak is dropped. Latent: no program reaching it was built.


## [low, confirmed once] stage2/compiler/dump_decls.kai:205

The mono-out dump names specs with desugar_mangle.mangle_name, not the mono_mangle_name that monomorphisation uses, although its comment says it shows the names that mint the specialised decls.

An instantiation at Real<m> is emitted as ...__mono__Real_U_m but dumped as ...__mono__Real; refinement aliases lose the _A_ suffix and home-spelled types lose their suffix.

Evidence: Code read: desugar_mangle.kai TyDimT and TyRefineT arms drop the unit and alias, while monomorph_mangle.kai:101-113 keeps them. The dump was not run.

Defence (confirmed-by-running): For tagv[t: Show] at Real<m>, --dump-mono-out prints tagv__mono__Real while the emitted C symbol is tagv__mono__Real_U_m. The refinement-alias and home-suffix differences were checked by reading only.


## [low, confirmed once] stage2/compiler/pipe_fusion.kai:368

The sum/product/length arm of the generic fold rewrite calls map_foldl with only the source and stage, on a source that is not a list.

`Chain |> sum()` after a map stage, where Chain implements a protocol foldl, reports `wrong number of arguments to map_foldl ... expects 4 argument(s), got 2`, naming an internal function the user never wrote instead of saying that sum needs a list.

Evidence: Reproduced with kai check on installed kai 0.210.2 (<tmp> fuse_owner_mismatch (infer_head_dispatch.kai:604-611) returns false for non-foldl terminals, so the generic rewrite is reached from infer_ops.kai fuse_rewrite.

Defence (confirmed-by-running): kai check reports 'wrong number of arguments to map_foldl' for both sum() and length() after a map over Chain. The path is fuse_rewrite with is_seq, then the '_' arm at pipe_fusion.kai:368; fuse_owner_mismatch only guards explicit foldl.


## [low, confirmed once] stage2/compiler/purity_traps.kai:102

tf_node defaults to 'cannot trap', contrary to the header ('Anything else ... is taken to trap'). ETodo and EHole lower to a panic but are classed trap-free.

`fn f(n: Int) : Int = todo!("boom")` is put in trapfree_fns, so emit_native stamps it nounwind although it always panics.

Evidence: Code reading: there is no ETodo or EHole arm, and `_ -> Some(cs)`. kir_lower_walk.kai lowers both to lower_panic_stub (KpPanic), and emit_native.kai:394 stamps nounwind from this set. No crash was observed: a top-level panic exits normally, and unwinding through a fiber was not tested.

Defence (confirmed-by-running): In the native IR dump, a fn whose body is todo!("boom") is stamped nounwind, while the same program using panic("boom") is not. In a trap-exit fiber test both were still contained and the process survived, so no runtime misbehaviour was observed. The wrong attribute is real and contradicts the module header.


## [low, confirmed once] stage2/compiler/user_cache.kai:194

The temp path is derived from the content hash only, so two processes publishing the same blob share one temp file, contrary to the doc's claim that a reader never sees a torn entry.

A finishes writing tmp; B opens the same tmp for writing, truncating that inode; A renames it onto the final path. Until B finishes writing, a concurrent reader sees an empty or partial entry. Header-checked blobs read as a miss; consumers of plain cache_publish text entries may not detect it.

Evidence: cache_tmp_path(final, hash) has no pid or nonce, and cache_commit renames without coordination. Assumes __file_write truncates an existing file; not reproduced.

Defence (confirmed-by-reading): The temp path is final + content hash, with no pid or nonce. __file_write and file_write_bytes open with fopen "wb" (truncate). So B can truncate the inode A then renames onto final, leaving a short window with a partial entry until B finishes. The bytes end up identical and B's failed rename is ignored. The comment at lines 193-196 calls the interleaving harmless, which misses the truncation. uif memo entries are guarded by a trailing '.' line, and binary blobs by header check. Not reproduced.


## [low, confirmed once] stage2/compiler/unused_diag.kai:127

The unused-local warning is never emitted for the root file's own non-entry functions. report_unused_in_decl treats a DFn with `Some(mo)` as foreign, but driver_load tags every root DFn except the entry with the target module before typing (driver_exports.kai, tag_target_decl).

A file with `fn helper() : Int = { let zz = 1  2 }` and `fn main() : Unit / Stdout { let ww = helper()  Stdout.print("hi") }`: `kai check` prints no warning for `zz` or `ww`-style locals in helper. An unused `let qq = 3` in main does warn, as does one in a test block or impl method.

Evidence: Reproduced with installed kai 0.210.2 (matches the repo VERSION) in audit/tmp/p220: z.kai printed only '0/0 checks passed'; x.kai warned for main's `qq` but not helper's `zz`. The unused_let and unused_pattern fixtures in examples/typer that were read only bind inside main, so the gate misses it. This contradicts the comment at driver_solve.kai:448 ('the root file's fns').

Defence (confirmed-by-running): With installed kai 0.210.2 (x.kai in audit/tmp/def220), build and run warn for an unused local in main and in a test block, but never for `let zz` in a non-entry root fn. The cause is that tag_target_decl stamps Some(mod) on every root DFn except the entry, and report_unused_in_decl skips Some(_). One correction to the claim: under `kai check`, main's unused `qq` did not warn either, only the test-block binding did.


## [low, confirmed once] stage2/compiler/driver_def.kai:469

The library-mode `def` probe labels an imported declaration with the queried file's path (a documented limitation).

`kaic2 --path examples/library_mode --library-mode examples/library_mode/def_at_imports.kai`, probe def 4:11: answers def_at_imports.kai line 1 col 5, while `triple` is in helper_mod.kai. An editor's go-to-definition lands on `import helper_mod`.

Evidence: lib_json_def(file, ...) takes the queried file (driver_lib_query.kai:219) and DefLoc carries no file. The golden def_at_imports.out.expected records this; docs/library-mode.md:102-107 acknowledges it.

Defence (confirmed-by-reading): Not run. driver_lib_query.kai passes tm.tm_file to lib_json_def, and DL(kind, name, line, col) carries no file, so no guard can restore the import origin. The golden def_at_imports.out.expected shows the queried path with helper_mod's coordinates. It is a documented v1 limitation in docs/library-mode.md.


## [low, confirmed once] stage2/compiler/derive_reach.kai:86

The derive 'missing impl' diagnostic renders a path of type heads as if it were the field's type, dropping the other type arguments.

`#[derive(Eq)] type InList = A([(Int, NoEq)]) | B` reports that the field "has type `List[Pair[NoEq]]`"; the actual type is [(Int, NoEq)].

Evidence: path_type joins heads with `[`; protos_derive_check.kai:461 prints it after "has type"; derive_eq_tuple_in_list.err.expected pins that text.

Defence (confirmed-by-running): kai 0.210.2 on a scratch copy of the example prints "variant `A` field #0 has type `List[Pair[NoEq]]`" for [(Int, NoEq)]. The path rendering is deliberate per the path_type doc, but the words 'has type' make it false, and the golden derive_eq_tuple_in_list pins it.


## [low, confirmed once] stage2/compiler/effect_alias.kai:263

A cycle between plain type aliases is reported as `cyclic effect alias`, with notes about effects.

`type A = B` with `type B = A` prints `error: cyclic effect alias: ...` and `list each effect explicitly`, although no effects are involved.

Evidence: examples/negative/type_invariants/cyclic_type_alias.err.expected records `error: cyclic effect alias`, and ea_cycle emits that text unconditionally.

Defence (confirmed-by-running): `type A = B` / `type B = A` prints 'cyclic effect alias: A' with effect notes, although plain `type A = Int` aliases work. Rejection is correct; only the wording is wrong, since the form is ambiguous between type and effect alias.
