/*
 * LLVM-backend shim over the header-only kaikai-minimal runtime.
 *
 * `runtime.h` defines the whole runtime as `static inline` so the
 * stage 0 / stage 1 / stage 2 C backends can emit one big translation
 * unit and not worry about duplicate-symbol linkage. That trick does
 * not work for the LLVM backend: `llc` produces an object file that
 * needs externally linkable runtime symbols, and `static` functions
 * live inside a different TU with no visible name.
 *
 * This file is that visible name. It includes the header once, then
 * re-exports each runtime entry point the LLVM backend calls into as
 * a thin `kaix_*` wrapper. It also provides `main`, wired to the
 * `kai_main` symbol the LLVM output defines.
 *
 * Link line:
 *   clang -I stage0 foo.ll stage0/runtime_llvm.c -o foo
 */

/* Unified runtime (llvm-c-parity lane). The LLVM backend used to link
 * the stage0 heap-everything runtime (one malloc per Int, no slab, no
 * reuse-in-place), which left rb-tree at ~8x C wall / 4x C RSS while
 * the production C backend rides stage2/runtime.h (tagged-Int
 * immediates + Koka slab + reuse tokens). The two backends share the
 * SAME front-end (one perceus pass, identical RC/reuse decisions), so
 * the only asymmetry was the runtime each linked. We unify on ONE
 * runtime: this shim now resolves `runtime.h` to stage2/runtime.h,
 * inheriting Int tagging + slab + slab-reuse for free.
 *
 * Resolution mirrors the C backend exactly: the link lines put the
 * stage2 include dir AHEAD of stage0's (`-I ../stage2 -I ../stage0`
 * in stage2/Makefile; `-I "$RUNTIME_INC_C" -I "$RUNTIME_INC"` in
 * bin/kai; a single stage2 `runtime.h` under share/kaikai/include in
 * the installed tarball), so `#include "runtime.h"` below binds to the
 * Koka runtime while the trailing stage0 dir still supplies any header
 * the shim needs that stage2 lacks.
 *
 * Layout coupling: the emitted IR reads cell interiors directly (the
 * variant tag word and the inline slot array) through typed GEPs the
 * emitter lays against the VANILLA packed header — see
 * stage2/compiler/emit_native_fn.kai, the one module that owns that
 * layout. The static asserts below pin `struct KaiValue` to the exact
 * offsets the emitter hardcodes; a header change (or a build defining
 * KAI_TRACE_RC* for this TU, which grows the header) fails here at
 * compile time instead of miscompiling every slot read.
 *
 * Angle brackets, not quotes: this file LIVES in stage0/, next to the
 * old stage0/runtime.h. A quoted `#include "runtime.h"` searches the
 * including file's own directory FIRST, so it would always bind to the
 * sibling stage0 runtime regardless of `-I` order. `<runtime.h>` skips
 * the file's directory and obeys the `-I` search path, where the link
 * lines place stage2 ahead of stage0 — exactly the resolution the
 * C-backend already relies on.
 *
 * HOT/OWNER SPLIT (KAI_HOT_ONLY). The native backend links a clang-O2
 * copy of this TU as bitcode and MERGES it into the program module so O2
 * inlines the hot value/RC/arithmetic ops into emitted frames. Those frames
 * span parks, and a fiber can resume on another OS thread, so only leaf ops
 * that never switch context may be merged.
 *
 * So the runtime splits in two, along one macro:
 *   - KAI_HOT_ONLY (this file, compiled to bitcode): ONLY the leaf ops —
 *     value/RC/arithmetic/string/list/variant/record/bit + TRMC — that
 *     never reach swapcontext. Safe to inline via clang -O2.
 *   - the OWNER TU (this file, compiled by cc): the full runtime,
 *     including everything gated out below (effects, evidence,
 *     continuations, handlers, the scheduler, actors, `main`). Its
 *     functions reach scheduler state through kai_worker_here or the
 *     running fiber, never through a thread-local held across a switch.
 * Both native link paths (whole-program and modular) merge the hot
 * bitcode and link the cc owner object. The invariants are mechanical:
 * `llvm-nm` on the hot bitcode must show NO reference to swapcontext, and
 * `tools/tls-hoist-gate.sh` checks the thread-locals of both halves.
 * Over-gating an op is harmless (the owner TU still defines it; it just
 * is not inlined); under-gating a suspend-point op is unsound, which the
 * swapcontext check catches. */
#include <runtime.h>
#include <stddef.h>

/* The native emitter's layout module (emit_native_fn.kai) models the
 * cell as `{ i32 rc, i8 tag, i8 var_n_args, i16 variant_tag, [N x i64] }`
 * with the slot array at the union offset. These pins are that contract. */
_Static_assert(offsetof(KaiValue, rc) == 0, "native emitter layout: rc at 0");
_Static_assert(offsetof(KaiValue, tag) == 4, "native emitter layout: tag at 4");
_Static_assert(offsetof(KaiValue, var_n_args) == 5, "native emitter layout: var_n_args at 5");
_Static_assert(offsetof(KaiValue, variant_tag) == 6, "native emitter layout: variant_tag at 6");
/* The RC ledger widens the header; only the C backend builds with it. */
#ifndef KAI_TRACE_RC
_Static_assert(offsetof(KaiValue, as) == 8, "native emitter layout: slot array at 8");
#endif

/* ---------- value constructors ---------- */
KaiValue *kaix_str(const char *s)              { return kai_str(s); }
/* String literals carry an explicit length so an embedded NUL is a byte
 * like any other; `kaix_str` would `strlen` and truncate there. */
KaiValue *kaix_str_n(const char *s, int64_t n) { return kai_str_from_bytes(s, (size_t) n); }
KaiValue *kaix_int(int64_t i)                  { return kai_int(i); }
/* Box a `setjmp` i32 return (0 = body path, !=0 = longjmp landing) as a
 * BOOL the native walk's `KSetjmp` register feeds the boxed `condbr` —
 * which reads it through `kaix_truthy`/`kai_op_truthy`. A Bool is correct
 * (the truthy predicate checks `tag == KAI_BOOL`); boxing as an Int would
 * hand `kai_op_truthy` a tagged-immediate `0x1` it dereferences as a
 * pointer and segfaults on. `false` (setjmp==0) → condbr takes the body
 * arm; `true` (longjmp) → the discard arm, matching the C-direct
 * `setjmp(_jmp) == 0 ? body : landing`. */
KaiValue *kaix_bool_of_i32(int32_t i)          { return kai_bool(i != 0); }
/* Box a Byte literal. Takes i32 like `kaix_char` (the emitter has no i8
 * type handle); the value is already range-checked to 0..255. */
KaiValue *kaix_byte(uint32_t b)                { return kai_byte((uint8_t) b); }
KaiValue *kaix_bool(int b)                     { return kai_bool(b); }

/* Fixed-width integer literal constructors (numeric lane A). The native
 * backend boxes a fixed-width literal through these; arithmetic and
 * comparison ride the shared `kai_op_*` runtime, which dispatches on the
 * KAI_INT32/.../KAI_INT128 tags. Int32/UInt32/UInt64 take the value as a
 * 64-bit arg (the emitter sign/zero-extends the iN const); Int128 takes it
 * as a 128-bit arg (LLVM lowers `i128` to a register pair matching the C
 * `__int128` ABI) — `kai_int128` stores it through the alignment-safe
 * halves. The `_str` form remains for literals above the compiler's 64-bit
 * decode that the C backend materialises as a decimal span. */
KaiValue *kaix_int32(int64_t v)                { return kai_int32((int32_t) v); }
KaiValue *kaix_uint32(int64_t v)               { return kai_uint32((uint32_t) v); }
KaiValue *kaix_uint64(int64_t v)               { return kai_uint64((uint64_t) v); }
KaiValue *kaix_int128(__int128 v)              { return kai_int128(v); }
KaiValue *kaix_uint64_str(const char *s)       { return kai_uint64((uint64_t) kai_i128_parse(s)); }
KaiValue *kaix_int128_str(const char *s)       { return kai_int128(kai_i128_parse(s)); }

/* ---------- binops ---------- */
KaiValue *kaix_add(KaiValue *a, KaiValue *b)   { return kai_op_add(a, b); }
KaiValue *kaix_sub(KaiValue *a, KaiValue *b)   { return kai_op_sub(a, b); }
KaiValue *kaix_mul(KaiValue *a, KaiValue *b)   { return kai_op_mul(a, b); }
KaiValue *kaix_div(KaiValue *a, KaiValue *b)   { return kai_op_div(a, b); }
KaiValue *kaix_mod(KaiValue *a, KaiValue *b)   { return kai_op_mod(a, b); }
/* Raw i64 `/` `%` the native backend calls in place of a bare `sdiv`/`srem`,
   so div-by-zero and INT64_MIN/-1 trap instead of hitting hardware UB. */
int64_t kaix_idiv_chk(int64_t a, int64_t b)    { return kai_idiv_chk(a, b); }
int64_t kaix_imod_chk(int64_t a, int64_t b)    { return kai_imod_chk(a, b); }
/* Unsigned raw `/` `%` for the UInt32/UInt64 raw path — operands widen to
   u64 (zext), divide unsigned, truncate back. Zero divisor traps. */
double kaix_int_to_real_raw(int64_t n)         { return kai_int_to_real_raw(n); }
int64_t kaix_real_to_int_raw(double r)         { return kai_real_to_int_raw(r); }
uint64_t kaix_udiv_chk(uint64_t a, uint64_t b) { return kai_udiv_chk(a, b); }
uint64_t kaix_umod_chk(uint64_t a, uint64_t b) { return kai_umod_chk(a, b); }
/* Comparison shims carry the tagged-Int fast path INLINE: two immediates
   compare as one signed word compare (the n*2+1 encoding is monotonic, and
   two tagged words are numerically equal iff bit-equal), yielding the
   interned Bool singleton. Everything the generic kai_op_* would do for
   this shape — consume both operands (no-op on immediates), mint a Bool —
   is preserved. The point is fold visibility: these shims inline into the
   emitted module, so a comparison over inline-boxed slot reads reduces to
   load+cmp, where the out-of-line kai_op_* call froze the whole chain. */
static inline int kaix_both_tagged(KaiValue *a, KaiValue *b) {
    return (((intptr_t) a) & ((intptr_t) b) & KAI_INT_TAG_BIT) != 0;
}
KaiValue *kaix_eq(KaiValue *a, KaiValue *b) {
    if (kaix_both_tagged(a, b)) return kai_bool(a == b);
    return kai_op_eq_v(a, b);
}
KaiValue *kaix_ne(KaiValue *a, KaiValue *b) {
    if (kaix_both_tagged(a, b)) return kai_bool(a != b);
    return kai_op_ne_v(a, b);
}
KaiValue *kaix_lt(KaiValue *a, KaiValue *b) {
    if (kaix_both_tagged(a, b)) return kai_bool((intptr_t) a < (intptr_t) b);
    return kai_op_lt(a, b);
}
KaiValue *kaix_gt(KaiValue *a, KaiValue *b) {
    if (kaix_both_tagged(a, b)) return kai_bool((intptr_t) a > (intptr_t) b);
    return kai_op_gt(a, b);
}
KaiValue *kaix_le(KaiValue *a, KaiValue *b) {
    if (kaix_both_tagged(a, b)) return kai_bool((intptr_t) a <= (intptr_t) b);
    return kai_op_le(a, b);
}
KaiValue *kaix_ge(KaiValue *a, KaiValue *b) {
    if (kaix_both_tagged(a, b)) return kai_bool((intptr_t) a >= (intptr_t) b);
    return kai_op_ge(a, b);
}
KaiValue *kaix_neg(KaiValue *a)                { return kai_op_neg(a); }
KaiValue *kaix_pow_int(KaiValue *a, KaiValue *b) { return kai_op_pow_int(a, b); }
/* Route through kai_op_boolnot so the LLVM backend's `not` matches the
 * C backend's `!` operator: same type-check + consuming semantics. */
KaiValue *kaix_not(KaiValue *a)                { return kai_op_boolnot(a); }

/* KIR Lane 1.2 Parte B — STRICT boolean and/or. The KIR lowering
 * flattens `a and b` / `a or b` to `prim and(a, b)` / `prim or(a, b)`
 * with BOTH operands already evaluated (the short-circuit is lowered
 * away upstream), so the native backend needs a strict boxed form. Both
 * consume their args (mirroring the boxed-op refcount discipline) and
 * return a fresh `Bool`. Behaviourally identical to the C-direct oracle
 * whenever both operands are pure — which is every use in the core
 * (`c >= '0' and c <= '9'`, …). `kai_op_truthy` is non-consuming, so we
 * decref each operand explicitly after testing it. */
KaiValue *kaix_and(KaiValue *a, KaiValue *b) {
    int r = kai_op_truthy(a) && kai_op_truthy(b);
    kai_decref(a); kai_decref(b);
    return kai_bool(r);
}
KaiValue *kaix_or(KaiValue *a, KaiValue *b) {
    int r = kai_op_truthy(a) || kai_op_truthy(b);
    kai_decref(a); kai_decref(b);
    return kai_bool(r);
}

/* ---------- control helpers ---------- */
int kaix_truthy(KaiValue *v)                   { return kai_op_truthy(v); }

/* ---------- m13 bit ops ----------
 * The C backend (stage2/compiler.kai emit_call_expr ~line 12151)
 * lowers `bit_and(a, b)` etc. to an inline GNU statement-expression
 * that reads the operands' int payload, boxes via `kai_int`, and
 * decrefs the operands. The LLVM backend cannot use statement-
 * expressions, so these mirror wrappers do the same operation in a
 * stable external symbol callable from IR. Caller hands us owned refs
 * and must release them exactly once — we do that here, matching the C
 * path's refcount discipline.
 *
 * Reads go through `kai_intf` (not raw `->as.i`): under the unified
 * stage2 runtime an Int is a tagged immediate, so `->as.i` would
 * dereference the tag bits. `kai_intf` returns the payload for both
 * tagged and boxed Ints. `kai_decref` on a tagged immediate is a
 * no-op (it checks `kai_is_value` first), so the discipline holds. */
KaiValue *kaix_bit_and(KaiValue *a, KaiValue *b) {
    KaiValue *r = kai_int(kai_intf(a) & kai_intf(b));
    kai_decref(a); kai_decref(b);
    return r;
}
KaiValue *kaix_bit_or(KaiValue *a, KaiValue *b) {
    KaiValue *r = kai_int(kai_intf(a) | kai_intf(b));
    kai_decref(a); kai_decref(b);
    return r;
}
KaiValue *kaix_bit_xor(KaiValue *a, KaiValue *b) {
    KaiValue *r = kai_int(kai_intf(a) ^ kai_intf(b));
    kai_decref(a); kai_decref(b);
    return r;
}
KaiValue *kaix_bit_not(KaiValue *a) {
    KaiValue *r = kai_int(~ kai_intf(a));
    kai_decref(a);
    return r;
}
KaiValue *kaix_bit_shl(KaiValue *a, KaiValue *b) {
    /* Shifted-out bits wrap (uint64_t compute); count masked `& 63`. */
    KaiValue *r = kai_int((int64_t)((uint64_t) kai_intf(a) << (kai_intf(b) & 63)));
    kai_decref(a); kai_decref(b);
    return r;
}
KaiValue *kaix_bit_shr(KaiValue *a, KaiValue *b) {
    /* Arithmetic shift: signed `>>` preserves the sign bit. */
    KaiValue *r = kai_int(kai_intf(a) >> (kai_intf(b) & 63));
    kai_decref(a); kai_decref(b);
    return r;
}
KaiValue *kaix_bit_ushr(KaiValue *a, KaiValue *b) {
    /* Logical shift: cast through uint64_t to zero-fill. */
    KaiValue *r = kai_int((int64_t)(((uint64_t) kai_intf(a)) >> (kai_intf(b) & 63)));
    kai_decref(a); kai_decref(b);
    return r;
}
KaiValue *kaix_bit_count(KaiValue *a) {
    KaiValue *r = kai_int((int64_t) __builtin_popcountll((uint64_t) kai_intf(a)));
    kai_decref(a);
    return r;
}
KaiValue *kaix_bit_test(KaiValue *a, KaiValue *b) {
    KaiValue *r = kai_bool(((kai_intf(a) >> (kai_intf(b) & 63)) & 1) != 0);
    kai_decref(a); kai_decref(b);
    return r;
}
KaiValue *kaix_bit_set(KaiValue *a, KaiValue *b) {
    KaiValue *r = kai_int(kai_intf(a) | (int64_t)((uint64_t)1 << (kai_intf(b) & 63)));
    kai_decref(a); kai_decref(b);
    return r;
}
KaiValue *kaix_bit_clear(KaiValue *a, KaiValue *b) {
    KaiValue *r = kai_int(kai_intf(a) & ~(int64_t)((uint64_t)1 << (kai_intf(b) & 63)));
    kai_decref(a); kai_decref(b);
    return r;
}
KaiValue *kaix_bit_toggle(KaiValue *a, KaiValue *b) {
    KaiValue *r = kai_int(kai_intf(a) ^ (int64_t)((uint64_t)1 << (kai_intf(b) & 63)));
    kai_decref(a); kai_decref(b);
    return r;
}

/* ---------- issue #87 — Phase 2 unbox boundary readers ----------
 * Mirror of the C backend's `(boxed)->as.i` / `->as.b` / `->as.r` /
 * `->as.c` field reads used by `emit_expr_raw`'s MBoxed boundary
 * tactic (docs/unboxing-phase2-design.md §3). Borrowing readers —
 * they do NOT decref `v` — because the C backend's `->as.*` is also
 * a borrow. Caller is responsible for the boxed value's lifetime.
 * Used at the MBoxed → MUnboxed boundary inside the LLVM emitter
 * (raw operand of an MUnboxed binop, raw scrutinee of a switch). */
int64_t  kaix_to_int(KaiValue *v)              { return kai_intf(v); }
int      kaix_to_bool(KaiValue *v)             { return v->as.b; }
double   kaix_to_real(KaiValue *v)             { return v->as.r; }
/* m12.7.x FFI v1: read the raw C-string pointer out of a boxed
 * KaiValue. Used by the LLVM-side FFI shim to forward `String`
 * params straight to the extern. The pointer aliases the boxed
 * value's storage, so the caller must not free it. */
const char *kaix_to_str_data(KaiValue *v)      { return v->as.s.bytes; }
uint32_t kaix_to_char(KaiValue *v)             { return v->as.c; }

/* Bounds gate for a dynamic index into a fixed-width `Vec[t]<n>`; traps
 * out of range, returns the index so the GEP consumes it inline. */
int64_t kaix_fixed_vec_idx(int64_t i, int64_t n) { return kai_fixed_vec_idx(i, n); }

/* ---------- m5 #4 — Perceus dup/drop wrappers for LLVM backend ---------- */
KaiValue *kaix_internal_dup(KaiValue *v)       { return kai_internal_dup(v); }
KaiValue *kaix_internal_drop(KaiValue *v)      { return kai_internal_drop(v); }

/* ---------- core subset used by M3b ---------- */
KaiValue *kaix_core_print(KaiValue *v)          { return kai_core_print(v); }
KaiValue *kaix_core_eprint(KaiValue *v)         { return kai_core_eprint(v); }
KaiValue *kaix_core_write_stdout(KaiValue *v)   { return kai_core_write_stdout(v); }
KaiValue *kaix_core_int_to_string(KaiValue *v)  { return kai_core_int_to_string(v); }

/* ---------- M3c: strings, ranges, higher-order core ---------- */
KaiValue *kaix_string_concat(KaiValue *a, KaiValue *b)         { return kai_string_concat(a, b); }
KaiValue *kaix_to_string(KaiValue *v)                           { return kai_to_string(v); }

/* Issue #86: contract / plain asserts under the LLVM backend. The C
   backend has always lowered `SAssert` to `kai_assert_check`; the LLVM
   arm used to be a no-op (cond evaluated for effects, bool discarded),
   so contracts never fired under LLVM. These forwarders wire the same
   runtime entry points, with `kaix_assert_check_with_value` carrying
   the offending binding's runtime value (issue #86 piece 2).

   KAI_HOT_ONLY: owner-only. A failed assert consults the test-runner's
   fiber-local state (kai_test_current / kai_test_jmp) to longjmp back into
   `kai_test_run_one` (also owner-only) instead of panicking. That state is
   `static` in runtime.h, so it must NOT be duplicated: an assert compiled
   into the hot bitcode would read the program object's private copy —
   always NULL — and panic on a test failure the runner should have caught
   and reported. Keeping the assert entry points in the owner TU keeps every
   test-runner access on the one owner-side copy. */
#if !defined(KAI_HOT_ONLY)
void     *kaix_native_stack_call(void *fn, void **args) { return kai_native_stack_call(fn, args); }
void      kaix_assert_check(KaiValue *cond, const char *msg)    { kai_assert_check(cond, msg); }
void      kaix_cov_hit(const char *site)                       { kai_cov_hit(site); }
void      kaix_assert_check_with_value(KaiValue *cond, const char *base_msg,
                                       const char *ident_name, KaiValue *val) {
    kai_assert_check_with_value(cond, base_msg, ident_name, val);
}
#endif /* !KAI_HOT_ONLY */

KaiValue *kaix_range(KaiValue *from, KaiValue *to)              { return kai_range(from, to); }
KaiValue *kaix_range_step(KaiValue *f, KaiValue *t, KaiValue *s){ return kai_range_step(f, t, s); }

KaiValue *kaix_core_map(KaiValue *xs, KaiValue *f)          { return kai_core_map(xs, f); }
KaiValue *kaix_core_flat_map(KaiValue *xs, KaiValue *f)     { return kai_core_flat_map(xs, f); }
KaiValue *kaix_core_each(KaiValue *xs, KaiValue *f)         { return kai_core_each(xs, f); }
KaiValue *kaix_core_filter(KaiValue *xs, KaiValue *p)       { return kai_core_filter(xs, p); }
KaiValue *kaix_core_reduce(KaiValue *xs, KaiValue *i, KaiValue *f) { return kai_core_reduce(xs, i, f); }
KaiValue *kaix_core___deep_apply1(KaiValue *x, KaiValue *f)             { return kai_core___deep_apply1(x, f); }
KaiValue *kaix_core___deep_apply2(KaiValue *x, KaiValue *p, KaiValue *f) { return kai_core___deep_apply2(x, p, f); }

/* Closure construction. Accepts a KaiFn-compatible function pointer
   (passed as a void* from the LLVM IR for opaque-pointer mode). */
KaiValue *kaix_closure(KaiFn fn, int arity, int n_captures, KaiValue **captures) {
    return kai_closure(fn, arity, n_captures, captures);
}

KaiValue *kaix_static_closure(KaiValue **slot, KaiFn fn, int arity) {
    return kai_static_closure(slot, fn, arity);
}

/* Indirect call for a closure value held in a local binding. The LLVM
   backend emits this when a ECall's head is a fn-typed parameter or
   let binding — we can't lower it as a direct `call @kai_<name>`
   because the name resolves to no global symbol. kai_apply checks the
   tag and dispatches to clo->as.clo.fn(clo, args, n). */
KaiValue *kaix_apply(KaiValue *clo, int32_t n, KaiValue **args) {
    return kai_apply(clo, n, args);
}

/* Borrowing indirect call (issue #1130). The native backend emits this
   for a `^`-borrowed function-typed parameter: the closure is invoked
   WITHOUT being consumed, so the caller keeps the ref and drops it after
   its last use. Args keep the owned convention. */
KaiValue *kaix_apply_borrow(KaiValue *clo, int32_t n, KaiValue **args) {
    return kai_apply_borrow(clo, n, args);
}

/* Tail call through a closure: parks the call and returns the bounce token
   (kai_tail_apply); kaix_bounce_resolve runs a parked call to its value. */
KaiValue *kaix_tail_apply(KaiValue *clo, int32_t n, KaiValue **args) {
    return kai_tail_apply(clo, n, args);
}

KaiValue *kaix_bounce_resolve(KaiValue *r) {
    return kai_bounce_resolve(r);
}

KaiValue *kaix_bounce_post(KaiValue *post) {
    return kai_bounce_post(post);
}

/* Core thunks exported as regular symbols so LLVM IR can take
   their address to build closures passed into higher-order core
   calls. One per core entry we may reference as a value. */
KaiValue *kaix_print_thunk(KaiValue *s, KaiValue **a, int n)            { (void)s; (void)n; return kai_core_print(a[0]); }
KaiValue *kaix_eprint_thunk(KaiValue *s, KaiValue **a, int n)           { (void)s; (void)n; return kai_core_eprint(a[0]); }
KaiValue *kaix_write_stdout_thunk(KaiValue *s, KaiValue **a, int n)     { (void)s; (void)n; return kai_core_write_stdout(a[0]); }
KaiValue *kaix_int_to_string_thunk(KaiValue *s, KaiValue **a, int n)    { (void)s; (void)n; return kai_core_int_to_string(a[0]); }

/* The rest of the registry, by arity. Every `core_table()` entry
 * (compiler/core_prims.kai) needs a thunk here: a builtin named as a
 * value becomes a closure over it, and a missing one is an undefined
 * symbol at link time. */
#define KAIX_CORE_THUNK0(nm) \
    KaiValue *kaix_##nm##_thunk(KaiValue *s, KaiValue **a, int n) \
    { (void) s; (void) a; (void) n; return kai_core_##nm(); }
#define KAIX_CORE_THUNK1(nm) \
    KaiValue *kaix_##nm##_thunk(KaiValue *s, KaiValue **a, int n) \
    { (void) s; (void) n; return kai_core_##nm(a[0]); }
#define KAIX_CORE_THUNK2(nm) \
    KaiValue *kaix_##nm##_thunk(KaiValue *s, KaiValue **a, int n) \
    { (void) s; (void) n; return kai_core_##nm(a[0], a[1]); }
#define KAIX_CORE_THUNK3(nm) \
    KaiValue *kaix_##nm##_thunk(KaiValue *s, KaiValue **a, int n) \
    { (void) s; (void) n; return kai_core_##nm(a[0], a[1], a[2]); }
#define KAIX_CORE_THUNK4(nm) \
    KaiValue *kaix_##nm##_thunk(KaiValue *s, KaiValue **a, int n) \
    { (void) s; (void) n; return kai_core_##nm(a[0], a[1], a[2], a[3]); }
#define KAIX_CORE_THUNK5(nm) \
    KaiValue *kaix_##nm##_thunk(KaiValue *s, KaiValue **a, int n) \
    { (void) s; (void) n; return kai_core_##nm(a[0], a[1], a[2], a[3], a[4]); }
#define KAIX_CORE_THUNK6(nm) \
    KaiValue *kaix_##nm##_thunk(KaiValue *s, KaiValue **a, int n) \
    { (void) s; (void) n; return kai_core_##nm(a[0], a[1], a[2], a[3], a[4], a[5]); }

KAIX_CORE_THUNK1(panic)
KAIX_CORE_THUNK1(exit)
KAIX_CORE_THUNK1(real_to_string)
KAIX_CORE_THUNK1(int_to_real)
KAIX_CORE_THUNK1(real_to_int)
KAIX_CORE_THUNK1(real_sqrt)
KAIX_CORE_THUNK1(real_cbrt)
KAIX_CORE_THUNK1(real_exp)
KAIX_CORE_THUNK1(real_log)
KAIX_CORE_THUNK1(real_log2)
KAIX_CORE_THUNK1(real_log10)
KAIX_CORE_THUNK1(real_sin)
KAIX_CORE_THUNK1(real_cos)
KAIX_CORE_THUNK1(real_tan)
KAIX_CORE_THUNK1(real_asin)
KAIX_CORE_THUNK1(real_acos)
KAIX_CORE_THUNK1(real_atan)
KAIX_CORE_THUNK1(real_sinh)
KAIX_CORE_THUNK1(real_cosh)
KAIX_CORE_THUNK1(real_tanh)
KAIX_CORE_THUNK1(real_signum)
KAIX_CORE_THUNK1(real_is_nan)
KAIX_CORE_THUNK1(real_is_inf)
KAIX_CORE_THUNK2(real_pow)
KAIX_CORE_THUNK2(real_atan2)
KAIX_CORE_THUNK2(real_rem)
KAIX_CORE_THUNK1(string_length)
KAIX_CORE_THUNK2(string_concat)
KAIX_CORE_THUNK1(string_concat_all)
KAIX_CORE_THUNK2(string_join)
KAIX_CORE_THUNK1(list_length)
KAIX_CORE_THUNK2(list_append)
KAIX_CORE_THUNK1(list_reverse)
KAIX_CORE_THUNK2(map)
KAIX_CORE_THUNK2(flat_map)
KAIX_CORE_THUNK2(filter)
KAIX_CORE_THUNK3(reduce)
KAIX_CORE_THUNK2(__deep_apply1)
KAIX_CORE_THUNK3(__deep_apply2)
KAIX_CORE_THUNK2(each)
KAIX_CORE_THUNK0(args)
KAIX_CORE_THUNK0(program_name)
KaiValue *kaix_core_program_name_thunk(KaiValue *s, KaiValue **a, int n) { (void)s; (void)a; (void)n; return kai_core_program_name(); }
KAIX_CORE_THUNK0(stdlib_path)
KAIX_CORE_THUNK1(abspath)
#define KAIX_FILE_THUNK1(nm, rt) \
    KaiValue *kaix___file_##nm##_thunk(KaiValue *s, KaiValue **a, int n) \
    { (void) s; (void) n; return rt(a[0]); }
#define KAIX_FILE_THUNK2(nm, rt) \
    KaiValue *kaix___file_##nm##_thunk(KaiValue *s, KaiValue **a, int n) \
    { (void) s; (void) n; return rt(a[0], a[1]); }
KAIX_FILE_THUNK1(read, kai_core_read_file)
KAIX_FILE_THUNK2(write, kai_core_write_file)
KAIX_FILE_THUNK2(append, kai_core_file_append)
KAIX_FILE_THUNK2(set_mode, kai_core_file_set_mode)
KaiValue *kaix___file_create_new_thunk(KaiValue *s, KaiValue **a, int n)
    { (void) s; (void) n; return kai_core_file_create_new(a[0], a[1], a[2]); }
KAIX_FILE_THUNK1(exists, kai_core_file_exists)
KAIX_FILE_THUNK1(delete, kai_core_file_delete)
KAIX_FILE_THUNK2(rename, kai_core_file_rename)
KAIX_FILE_THUNK1(read_bytes, kai_core_file_read_bytes)
KAIX_FILE_THUNK2(write_bytes, kai_core_file_write_bytes)
KaiValue *kaix___file_read_range_thunk(KaiValue *s, KaiValue **a, int n)
    { (void) s; (void) n; return kai_core_file_read_range(a[0], a[1], a[2]); }
KAIX_CORE_THUNK1(dir_list_dir)
KAIX_CORE_THUNK1(dir_create_dir)
KAIX_CORE_THUNK1(dir_remove_dir)
KAIX_CORE_THUNK1(dir_remove_all)
KAIX_CORE_THUNK1(dir_walk)
KAIX_CORE_THUNK1(file_metadata)
KAIX_CORE_THUNK1(file_symlink_metadata)
KAIX_CORE_THUNK1(file_canonicalize)
KAIX_CORE_THUNK1(dir_list_entries)
KAIX_CORE_THUNK0(dir_current_dir)
KAIX_CORE_THUNK0(dir_temp_dir)
KAIX_CORE_THUNK0(read_line)
KAIX_CORE_THUNK1(read_bytes)
KAIX_CORE_THUNK1(string_to_int)
KAIX_CORE_THUNK1(string_to_real)
KAIX_CORE_THUNK2(char_at)
KAIX_CORE_THUNK2(string_split)
KAIX_CORE_THUNK2(string_contains)
KAIX_CORE_THUNK3(string_slice)
KAIX_CORE_THUNK1(char_to_int)
KAIX_CORE_THUNK1(int_to_char)
KAIX_CORE_THUNK1(char_to_string)
KAIX_CORE_THUNK1(int_to_byte_string)
KAIX_CORE_THUNK2(string_byte_at_int)
KAIX_CORE_THUNK2(string_cp_at)
KAIX_CORE_THUNK2(string_cp_len)
KAIX_CORE_THUNK1(string_reverse)
KAIX_CORE_THUNK1(string_to_lower_ascii)
KAIX_CORE_THUNK1(string_to_upper_ascii)
KAIX_CORE_THUNK1(string_hash)
KAIX_CORE_THUNK2(to_int_radix)
KAIX_CORE_THUNK2(int_to_string_radix)
KAIX_CORE_THUNK2(string_find)
KAIX_CORE_THUNK2(string_rfind)
KAIX_CORE_THUNK3(string_has_at)
KAIX_CORE_THUNK1(string_to_bytes)
KAIX_CORE_THUNK1(string_to_byte_list)
KAIX_CORE_THUNK1(string_is_utf8)
KAIX_CORE_THUNK1(int_to_le4)
KAIX_CORE_THUNK1(int_to_le8)
KAIX_CORE_THUNK5(bytes_blit)
KAIX_CORE_THUNK4(bytes_put_le)
KAIX_CORE_THUNK3(bytes_get_le)
KAIX_CORE_THUNK3(bytes_put_string)
KAIX_CORE_THUNK3(bytes_get_string)
KAIX_CORE_THUNK1(real_bits)
KAIX_CORE_THUNK4(pbkdf2_hmac_sha256)
KAIX_CORE_THUNK6(scrypt)
KAIX_CORE_THUNK1(int_to_byte)
KAIX_CORE_THUNK1(byte_to_int)
KAIX_CORE_THUNK2(byte_add)
KAIX_CORE_THUNK2(byte_sub)
KAIX_CORE_THUNK2(byte_eq)
KAIX_CORE_THUNK2(byte_lt)
KAIX_CORE_THUNK1(byte_to_string)
KAIX_CORE_THUNK1(int32_to_string)
KAIX_CORE_THUNK1(uint32_to_string)
KAIX_CORE_THUNK1(uint64_to_string)
KAIX_CORE_THUNK1(int128_to_string)
KAIX_CORE_THUNK1(int_to_int32)
KAIX_CORE_THUNK1(int_to_uint32)
KAIX_CORE_THUNK1(int_to_uint64)
KAIX_CORE_THUNK1(int_to_int128)
KAIX_CORE_THUNK1(int32_to_int)
KAIX_CORE_THUNK1(uint32_to_int)
KAIX_CORE_THUNK1(uint64_to_int)
KAIX_CORE_THUNK1(int128_to_int)
KAIX_CORE_THUNK2(array_make)
KAIX_CORE_THUNK0(array_empty)
KAIX_CORE_THUNK1(array_length)
KAIX_CORE_THUNK1(array_length_borrow)
KAIX_CORE_THUNK2(array_same)
KAIX_CORE_THUNK2(array_get)
KAIX_CORE_THUNK2(array_get_borrow)
KAIX_CORE_THUNK2(array_take)
KAIX_CORE_THUNK0(ref_take_ok)
KAIX_CORE_THUNK1(ref_take)
KAIX_CORE_THUNK1(ref_make)
KAIX_CORE_THUNK1(ref_get)
KAIX_CORE_THUNK2(ref_store)
KAIX_CORE_THUNK3(array_set)
KAIX_CORE_THUNK3(array_grow)
KAIX_CORE_THUNK2(vec_make)
KAIX_CORE_THUNK0(vec_empty)
KAIX_CORE_THUNK1(vec_length)
KAIX_CORE_THUNK2(vec_get)
KAIX_CORE_THUNK3(vec_set)
KAIX_CORE_THUNK2(vec_push)
KAIX_CORE_THUNK1(vec_length_borrow)
KAIX_CORE_THUNK2(vec_get_borrow)
KAIX_CORE_THUNK3(vec_slice)
KAIX_CORE_THUNK2(vec_tail_from)
KAIX_CORE_THUNK1(vec_reserve)
KAIX_CORE_THUNK1(vec_from_list)
KAIX_CORE_THUNK0(mailbox_alloc)
KAIX_CORE_THUNK2(mailbox_alloc_bounded)
KAIX_CORE_THUNK2(mailbox_send)
KAIX_CORE_THUNK1(mailbox_recv)
KAIX_CORE_THUNK2(mailbox_recv_timeout)
KAIX_CORE_THUNK1(mailbox_free)
KAIX_CORE_THUNK0(mailbox_alloc_unowned)
KAIX_CORE_THUNK2(mailbox_alloc_bounded_unowned)
KAIX_CORE_THUNK2(mailbox_assign_owner)
KAIX_CORE_THUNK2(spawn_actor_fiber)

/* ---------- M3d: variants + match ---------- */
KaiValue *kaix_variant(int32_t tag, const char *name, int32_t n, KaiValue **args) {
    /* LLVM backend still passes args as KaiValue **; bridge to the
     * slot-mask shape by stamping each as a pointer slot. mask==0
     * means "all slots boxed", which is what the legacy boxed path
     * always emitted. */
    if (n <= 0) return kai_variant_u(tag, name, 0, 0, NULL);
    KaiVarSlot stack_slots[16];
    KaiVarSlot *slots = stack_slots;
    KaiVarSlot *heap = NULL;
    if (n > (int)(sizeof(stack_slots) / sizeof(stack_slots[0]))) {
        heap = (KaiVarSlot *) malloc((size_t) n * sizeof(KaiVarSlot));
        slots = heap;
    }
    for (int i = 0; i < n; i++) slots[i].ptr = args[i];
    KaiValue *r = kai_variant_u(tag, name, n, 0, slots);
    if (heap) free(heap);
    return r;
}

__attribute__((noinline)) KaiValue *kaix_variant_interned(int32_t tag, const char *name, int32_t n, KaiValue **args) {
    KaiVarSlot slots[KAI_IMMORTAL_VAR_MAXN];
    for (int i = 0; i < n; i++) slots[i].ptr = args[i];
    return kai_variant_u(tag, name, n, 0, slots);
}

/* `kaix_variant` for the native backend: a cell whose slots cannot hit the
 * immortal-args cache is built straight from `args`, skipping the generic
 * constructor. */
KaiValue *kaix_variant_fresh(int32_t tag, const char *name, int32_t n, KaiValue **args) {
    if (n <= 0) return kai_variant_u(tag, name, 0, 0, NULL);
    if (n == 1 && !kai_slot_internable(args[0])) {
        KaiValue *v = kai_alloc_var_nz(1);
        v->variant_tag = tag;
        v->var_n_args = 1;
        kai_var_slots(v)[0].ptr = args[0];
        return v;
    }
    int internable = n <= KAI_IMMORTAL_VAR_MAXN;
    for (int i = 0; i < n && internable; i++) internable = kai_slot_internable(args[i]);
    if (!internable || kai_tag_is_reusable(tag)) {
        KaiValue *v = kai_alloc_var_nz(n);
        v->variant_tag = tag;
        v->var_n_args = (uint8_t) n;
        for (int i = 0; i < n; i++) kai_var_slots(v)[i].ptr = args[i];
        return v;
    }
    return kaix_variant_interned(tag, name, n, args);
}

/* i64-inline parity (#747) — typed-slot variant construction.
 *
 * The LLVM backend's all-boxed `kaix_variant` (above) round-trips every
 * `Int` field through `kaix_int` (box) at construction and `kaix_to_int`
 * (unbox) at every read, while the C backend keeps `Int` fields as raw
 * `int64_t` words inside the cell (Lane B i64-inline, kind-1 raw binders).
 * On the rb-tree that round-trip was the whole LLVM-vs-C wall gap
 * (`balance_left`: C emits 0 `kai_int`, LLVM emitted 21 `kaix_int` + 10
 * `kaix_to_int`).
 *
 * This entry mirrors the C backend's typed construction path: the IR
 * builds a `KaiVarSlot[]` (one machine word per slot) directly — raw
 * `i64`/`double`/enum-tag words for primitive slots, pointer words for
 * boxed slots — and the `slot_mask` (2 bits per slot, from the SAME
 * `variant_slot_kind` the C backend uses) tells the runtime which is
 * which. `kai_variant_u` registers tag→mask in its preamble
 * (runtime.h §kai_variant_u, `kai_slotmask_register(tag, mask)`), so the
 * generic drop walker reads the correct mask and skips RC on raw slots —
 * no separate payload-ctor startup table needed for correctness (that is
 * a `kai_variant_u_fast` perf optimisation, layered later if the wall
 * still lags).
 *
 * `slots` aliases the IR's `[n x i64]` buffer: `KaiVarSlot` is a union of
 * one word, binary-compatible with `i64`/`KaiValue *`, so the emitter's
 * `store i64` (raw) and `store i64 ptrtoint(ptr)` (boxed) land the right
 * bits in either slot kind. */
/* The mask is NOT an argument — it is read from the tag's startup-registered
 * slot mask (`kai_slot_mask_of`, stamped by `kaix_register_one_payload_ctor`).
 * Keeping the ctor at 4 args (no mask arg) means the stage1-built emitter never
 * widens the CallInst, so its RC pass cannot dup+scribble a reused-node handle
 * (the `<Invalid operator>` verify failure the 5-arg form hit in the TRMC
 * spine). One mask source for construction, read, and the drop walker.
 * `kai_variant_u_fast` reads `kai_slot_mask_of(tag)` for the slot layout. */
__attribute__((always_inline)) KaiValue *kaix_variant_masked(int32_t tag, const char *name, int32_t n,
                              KaiVarSlot *slots) {
    if (n <= 0) return kai_variant_u(tag, name, 0, 0, NULL);
    return kai_variant_u_fast(tag, n, slots);
}

/* Startup registration for the fast path: stamp tag→name and tag→mask so
 * `kaix_variant_masked` / `kaix_variant_at_masked` can skip the per-call
 * register. The LLVM `_kai_proto_init_llvm` emits one call per primitive-
 * slot ctor. Mirror of the C backend's `kai_register_payload_ctors` (run
 * from `_kai_register_proto_tables`), but one-at-a-time like the reusable-
 * tag registry. */
void kaix_register_one_payload_ctor(int32_t tag, const char *name, int32_t mask) {
    kai_varname_register(tag, name);
    kai_slotmask_register(tag, (uint32_t) mask);
}

/* i64-inline parity (#747) — fast nullary-ctor construction. Reads the
 * interned singleton straight from `kai_enum_by_tag[tag]` (an array load)
 * instead of `kai_variant_u`'s NOINLINE call + nullary-cache hash probe.
 * The LLVM backend emitted `kaix_variant(tag, name, 0, NULL)` for every
 * nullary ctor (Red / Black / RBLeaf on the rb-tree), each a cold
 * `kai_variant_u` — that path was ~23% of all instructions on the bench
 * (the RBLeaf-as-RBNode-arg site mints two singletons per insert just to
 * read back a cached pointer). Mirror of the C backend's `kai_nullary_fast`
 * (emit_c `emit_ident_value`). Every nullary is seeded into `kai_enum_by_tag`
 * at startup by `kaix_seed_nullary` (below), so the load always hits in
 * steady state; the `kai_nullary_fast` fallback self-installs otherwise. */
KaiValue *kaix_nullary_fast(int32_t tag, const char *name) {
    return kai_nullary_fast(tag, name);
}

/* Startup seed for `kaix_nullary_fast`: build + intern each nullary ctor's
 * singleton once (immortal, rc==INT32_MAX), so the steady-state array load
 * hits. Also makes a direct enum-slot tag store sound regardless of
 * construction order (the `kai_enum_slot_box` read needs the table
 * populated). Mirror of the C backend's `emit_nullary_enum_seed` (run at
 * main entry). The LLVM `_kai_proto_init_llvm` emits one call per nullary. */
void kaix_seed_nullary(int32_t tag, const char *name) {
    (void) kai_variant_u(tag, name, 0, 0, NULL);
}

/* 1 iff `v` is a KAI_VARIANT whose tag name matches `name`. Legacy
   match discriminator — kept as a fallback for emit paths that do
   not resolve a constructor name to a tag at compile time (synthetic
   AST nodes that slip past `evar_find_tag_opt`). The fast path is
   `kaix_is_variant_tag` below. */
int kaix_is_variant(KaiValue *v, const char *name) {
    return v && v->tag == KAI_VARIANT && strcmp(kai_variant_name_of(v->variant_tag), name) == 0;
}

/* 1 iff `v` is a KAI_VARIANT whose variant_tag equals `tag`. The
   primary match discriminator under issue #688 — the LLVM backend
   emits this when the constructor name resolves through the
   atom-style global table in docs/variant-tags.md. Constant-folds to
   a single i32 compare under -O2, eliminating the strcmp call that
   the legacy `kaix_is_variant` path retains for fallback. */
int kaix_is_variant_tag(KaiValue *v, int32_t tag) {
    return v && v->tag == KAI_VARIANT && v->variant_tag == tag;
}

/* KIR Lane 1.2 Parte B — the raw `i32 variant_tag` word a `KTagOf` reads
 * (the SInt32 slot). The native backend's `KSwitch` switches on this
 * integer, so it emits a real LLVM `switch` (one i32 compare / a jump
 * table under -O2) instead of the legacy `is_variant_tag` compare chain.
 * Borrowing: does NOT touch `v`'s refcount (the scrutinee's lifetime is
 * the match arm's, dropped at the arm exit), mirroring the C-direct
 * oracle's borrowing `scr->variant_tag` field read. */
int32_t kaix_variant_tag_of(KaiValue *v) {
    return v ? v->variant_tag : -1;
}

/* Read the i-th argument of a variant. #747 — return a BORROWED
   reference for pointer slots, matching the C backend's
   `_scr->slot[i].ptr` read (emit_c `sub_scr_expr`). The LLVM emitter
   now owns the full Perceus RC discipline: it increfs a survivor binder
   at bind-site exactly when it outlives the arm's match-exit
   `kaix_internal_drop(scr)` cascade, and the match-exit drop reclaims
   the scrutinee (cascading a decref into every pointer slot). Before
   #747 this accessor incref'd every read ("uniform ownership"), which
   forced per-destination accounting the bind-site could not do (a
   ctor-bound survivor needs +1 over the cascade, a TRMC recursive-child
   that br's to the loop needs a bare move) and leaked. Borrow collapses
   both to one rule, identical to the C backend. */
/* Int and Real slots may allocate a box; out of line, they keep
 * kaix_variant_arg cheap enough for the inliner to fold into every match arm. */
__attribute__((noinline, cold))
KAI_RT_SHARED KaiValue *kaix_variant_arg_scalar(KaiValue *v, int i) {
    return kai_variant_slot_box(v, i);
}

__attribute__((always_inline)) KaiValue *kaix_variant_arg(KaiValue *v, int i) {
    /* The slot mask discriminates the read: a typed slot (Int / Real /
     * enum) re-boxes exactly as `kai_variant_slot_box` does — the boxed-view
     * accessor the C backend uses (`slot_read_for_test`) — so a raw word
     * is never dereferenced as a pointer.
     *
     * Ownership: a pointer slot returns a BORROW (no incref — the cell
     * still owns the child; the bind-site dup covers a survivor). A typed
     * slot returns an owned view with no ref to balance: Int is a tagged
     * immediate, an enum slot re-interns its immortal singleton, and a
     * Real slot mints a fresh rc==1 box the bind consumes (the C
     * `is_alias=false` path — such binders are excluded from the
     * bind-site dup set). */
    uint32_t k = kai_var_slot_kind(kai_slot_mask_of(v->variant_tag), i);
    if (k == KAI_VAR_SLOT_PTR)  return kai_var_slots(v)[i].ptr;   /* borrow (no incref) */
    if (k == KAI_VAR_SLOT_ENUM) return kai_enum_slot_box(kai_var_slots(v)[i].i64);
    return kaix_variant_arg_scalar(v, i);
}

/* i64-inline parity (#747) — read a kind-1 Int (or kind-3 enum) slot as a
 * RAW `int64_t` word, with NO box round-trip. Mirrors the C backend's
 * `int64_t kair_<nm> = kai_var_slots(_scr)[i].i64;` field read. Used by the
 * LLVM match-arm bind walk for kind-1 slots now that the construction path
 * (`kaix_variant_masked`) stores the bare scalar in `.i64`. The pre-#747
 * read went `kaix_variant_arg` (which re-boxed the typed slot into a fresh
 * owning temporary via `kai_variant_slot_box`) then `kaix_to_int` to unbox
 * it — an alloc + free per read. Reading `.i64` straight kills that
 * round-trip, the last piece of the LLVM-vs-C wall gap on the rb-tree. No
 * RC: a raw word carries no refcount, exactly like the C backend's raw
 * binder. */
int64_t kaix_variant_arg_i64(KaiValue *v, int i) {
    return kai_var_slots(v)[i].i64;
}

/* i64-inline parity (#747) — read a kind-2 Real slot as a raw `double`.
 * Same rationale as `kaix_variant_arg_i64` for the `.r` word. */
double kaix_variant_arg_f64(KaiValue *v, int i) {
    return kai_var_slots(v)[i].r;
}

/* kai_op_eq returns an int; wrap for direct use from the IR in match
   guards or literal patterns that want a KaiValue* Bool. */
KaiValue *kaix_eq_raw(KaiValue *a, KaiValue *b) { return kai_bool(kai_op_eq(a, b)); }

/* Variant-tag equality test for the native match decision tree
   (kir_lower_variant.kai). A `match` arm that shares its top-level tag
   with a sibling but discriminates on a nullary CONSTRUCTOR sub-pattern
   (`Branch(Red, ..)` vs `Branch(Black, ..)`, `Some(None)` vs `Some(_)`)
   tests the sub-slot's variant_tag against the expected ctor tag — the
   mirror of the C-direct oracle's `emit_enum_slot_test` /
   `emit_variant_tag_test` (`slot->variant_tag == t`). It compares ONLY
   the immediate tag: unlike `kaix_eq_raw` it never recurses into fields
   nor routes through a custom `Eq` impl (which would panic on a type
   whose Eq is an unimplemented proto-dispatch). Borrowing — does NOT
   touch `v`'s refcount; the immortal Bool singleton needs no drop. */
KaiValue *kaix_tag_eq(KaiValue *v, int32_t tag) {
    return kai_bool(v && v->variant_tag == tag);
}

/* Panic with a message. The LLVM match lowering calls this in the
   fall-through block of the last arm when no pattern matches, so the
   generated IR then drops into `unreachable`. Named distinctly from
   `kaix_core_panic` below to keep the core-dispatch symbol
   free for user calls to the `panic` core fn. */
KaiValue *kaix_match_panic(KaiValue *msg) { return kai_core_panic(msg); }

KaiValue *kaix_core_panic(KaiValue *msg) { return kai_core_panic(msg); }

/* ---------- refcounting ---------- */
/* Used by the LLVM backend's tail-spread fast path: `[x, ...xs]` emits
   kai_cons(x, kaix_incref(xs)) instead of the quadratic
   list_append(xs, nil()). */
KaiValue *kaix_incref(KaiValue *v)                        { return kai_incref(v); }

/* m5 #3 LLVM mirror: drop unused fresh-alloc let-bindings. The IR
   emits `call void @kaix_decref(%KaiValue* <reg>)` immediately after
   the binding when last-use analysis proves the name is unread. */
void      kaix_decref(KaiValue *v)                        { kai_decref(v); }

/* ---------- Perceus regions: arena forwarders ----------
 * A region-branded constructor lowered by the native backend routes to
 * kaix_arena_* instead of kaix_variant/kaix_cons/kaix_record; the region
 * block brackets its body with kaix_arena_push / kaix_arena_pop and
 * deep-copies escaping values out before the pop. These forward to the
 * SAME C arena helpers the C backend calls inline (one helper, both
 * backends, no separate LLVM bump-alloc). The arena stack is a runtime
 * global, so push/pop/alloc need no KaiArena* across the IR boundary.
 * Each forwarder falls back to the RC heap when no arena is live, so a
 * branded ctor reached outside any region stays sound. */
void      kaix_arena_push(void)                          { (void) kai_arena_push(); }
void      kaix_arena_pop(void)                           { kai_arena_pop(); }
KaiValue *kaix_arena_alloc(KaiTag tag) {
    KaiArena *a = kai_arena_current();
    return a ? kai_arena_alloc(a, tag) : kai_alloc(tag);
}

KaiValue *kaix_arena_cons(KaiValue *h, KaiValue *t)                       { return kai_arena_cons(h, t); }
KaiValue *kaix_arena_record(int n, KaiValue **fields, const char **names) { return kai_arena_record(n, fields, names); }
KaiValue *kaix_arena_variant(int32_t tag, const char *name, int n, KaiValue **args) {
    /* Same boxed-args bridge as kaix_variant: stamp into slot-mask shape
     * with mask 0 and forward to the arena variant ctor. */
    if (n <= 0) return kai_arena_variant(tag, name, 0, 0, NULL);
    KaiVarSlot stack_slots[16];
    KaiVarSlot *slots = stack_slots;
    KaiVarSlot *heap = NULL;
    if (n > (int)(sizeof(stack_slots) / sizeof(stack_slots[0]))) {
        heap = (KaiVarSlot *) malloc((size_t) n * sizeof(KaiVarSlot));
        slots = heap;
    }
    for (int i = 0; i < n; i++) slots[i].ptr = args[i];
    KaiValue *r = kai_arena_variant(tag, name, n, 0, slots);
    if (heap) free(heap);
    return r;
}
/* Arena mirror of kaix_variant_masked: `slots` aliases the IR's [n x i64]
 * word buffer (a KaiVarSlot* — the union is one machine word). The mask is
 * the tag's startup-registered slot layout, the same source the drop walker
 * reads, so a raw Int slot bump-allocated here drops correctly at the pop. */
KaiValue *kaix_arena_variant_masked(int32_t tag, const char *name, int32_t n, KaiVarSlot *slots) {
    if (n <= 0) return kai_arena_variant(tag, name, 0, 0, NULL);
    return kai_arena_variant(tag, name, n, kai_slot_mask_of(tag), slots);
}
/* The region exit's value is an owned call arg: copied out, then released
 * (a no-op on an arena cell). */
KaiValue *kaix_deep_copy_out(KaiValue *v) {
    KaiValue *r = kai_deep_copy_out(v);
    kai_decref(v);
    return r;
}

/* ---------- M3e: lists + closures-with-captures ---------- */
KaiValue *kaix_cons(KaiValue *h, KaiValue *t)            { return kai_cons(h, t); }
KaiValue *kaix_nil(void)                                  { return kai_nil(); }
__attribute__((always_inline)) int kaix_is_cons(KaiValue *v)                       { return kai_seq_norm(v) && v->tag == KAI_CONS; }
__attribute__((always_inline)) int kaix_is_nil(KaiValue *v)                        { return !kai_seq_norm(v) || v->tag == KAI_NIL; }
/* Boxed-Bool list-cell predicates for the in-process native walk's
 * KIR list-match decision tree. The walk lowers a `kai_is_cons_b` /
 * `kai_is_nil_b` prim through its uniform boxed-prim path (a
 * `%KaiValue* (%KaiValue*)` call) and feeds the result to `KCondBr`'s
 * `kaix_truthy`, so the predicate must return a boxed Bool — unlike the
 * `i32` `kaix_is_cons`/`kaix_is_nil` the .ll-text emitter compares
 * inline. Reads the runtime `->tag` (the cons/nil discriminant); the
 * variant `variant_tag` field is meaningless for a list cell. Borrowing
 * (no incref/decref of `v`). The kai_seq_norm behind every test is the
 * range border: it rewrites a lazy KAI_RANGE into one real cell in
 * place, so the KProj slot reads that follow see cons fields, never
 * raw generator ints. */
__attribute__((always_inline)) KaiValue *kaix_is_cons_b(KaiValue *v)                     { return kai_bool(kai_seq_norm(v) && v->tag == KAI_CONS); }
__attribute__((always_inline)) KaiValue *kaix_is_nil_b(KaiValue *v)                      { return kai_bool(!kai_seq_norm(v) || v->tag == KAI_NIL); }
KaiValue *kaix_cons_head(KaiValue *v)                     { return kai_incref(kai_seq_norm(v)->as.cons.head); }
KaiValue *kaix_cons_tail(KaiValue *v)                     { return kai_incref(kai_seq_norm(v)->as.cons.tail); }

/* issue #118 — LLVM mirror of the C-side reuse-in-place runtime.
 * Stage 2's recogniser emits `__perceus_reuse_cons` calls inside
 * match arms; both backends lower to the same `kai_reuse_or_alloc_cons`
 * helper, so the shape mirrors the existing `kaix_cons` thin wrapper. */
KaiValue *kaix_reuse_or_alloc_cons(KaiValue *scr, KaiValue *h, KaiValue *t) {
  return kai_reuse_or_alloc_cons(scr, h, t);
}

/* Dual-branch cons reuse (mirrors emit_c's emit_match_arm_reuse_cons). The
 * lowering forks on `kaix_check_unique(scr)`; the UNIQUE arm binds head/tail
 * BORROW (no incref) and rebuilds, then hands the fresh slots here to write
 * RAW — no decref of the old slots, since a borrow gave up no ownership. The
 * reused cell survives the match-exit decref via the incref below. Pairs with
 * borrow binds; `kai_reuse_or_alloc_cons`'s decref-if-differs is the OTHER
 * model (owned binds) and must not be mixed with borrow binds. */
KaiValue *kaix_cons_reuse_move(KaiValue *scr, KaiValue *h, KaiValue *t) {
  scr->as.cons.head = h;
  scr->as.cons.tail = t;
  kai_rc_count_reuse();
  return kai_incref(scr);
}

/* A reuse arm whose scrutinee is registered with the unwinder takes each
 * child the rebuild embeds. A unique cell gives the slot up, so releasing
 * the registered cell never reaches a child its binder now owns; a shared
 * cell keeps the slot and the binder takes a reference of its own. */
KaiValue *kaix_take_slot(KaiValue *cell, KaiValue *child) {
  if (!kai_is_ptr(child)) return child;
  if (!kai_check_unique(cell)) { kai_incref(child); return child; }
  if (cell->tag == KAI_CONS) {
    if (cell->as.cons.head == child) cell->as.cons.head = NULL;
    else if (cell->as.cons.tail == child) cell->as.cons.tail = NULL;
    return child;
  }
  uint32_t mask = kai_slot_mask_of(cell->variant_tag);
  for (int i = 0; i < cell->var_n_args; ++i) {
    if ((mask == 0 || kai_var_slot_kind(mask, i) == KAI_VAR_SLOT_PTR) && kai_var_slots(cell)[i].ptr == child) {
      kai_var_slots(cell)[i].ptr = NULL;
      break;
    }
  }
  return child;
}

/* Boxed uniqueness test for the dual-branch condbr guard. KCondBr consumes a
 * boxed Bool; `kai_check_unique` returns a raw int. */
KaiValue *kaix_check_unique(KaiValue *scr) {
  return kai_bool(kai_check_unique(scr));
}

/* issue #210 — record + variant reuse-in-place. Same shape as the
 * cons wrapper: the LLVM emit synthesises a call with the same
 * argument layout as `kai_record` / `kai_variant`, with the consumed
 * scrutinee as the leading parameter. */
KaiValue *kaix_reuse_or_alloc_record(KaiValue *scr, int n,
                                     KaiValue **fields, const char **names,
                                     uint64_t kept_mask) {
  return kai_reuse_or_alloc_record(scr, n, fields, names, kept_mask);
}
KaiValue *kaix_reuse_or_alloc_record_s(KaiValue *scr, int n, int32_t mask, KaiVarSlot *slots,
                                       const char **names, uint64_t kept_mask,
                                       const char ***site) {
  return kai_reuse_or_alloc_record_site(scr, n, (uint32_t) mask, slots, names, kept_mask, site);
}
KaiValue *kaix_reuse_or_alloc_variant(KaiValue *scr, int32_t tag,
                                      const char *name, int n, KaiValue **args) {
  /* Same bridge as kaix_variant: LLVM's emit path still hands us
   * KaiValue ** for boxed args. Stamp into the slot-mask shape with
   * mask==0 and forward to the unified entry point. */
  if (n <= 0) return kai_reuse_or_alloc_variant(scr, tag, name, 0, 0, NULL);
  KaiVarSlot stack_slots[16];
  KaiVarSlot *slots = stack_slots;
  KaiVarSlot *heap = NULL;
  if (n > (int)(sizeof(stack_slots) / sizeof(stack_slots[0]))) {
    heap = (KaiVarSlot *) malloc((size_t) n * sizeof(KaiVarSlot));
    slots = heap;
  }
  for (int i = 0; i < n; i++) slots[i].ptr = args[i];
  KaiValue *r = kai_reuse_or_alloc_variant(scr, tag, name, n, 0, slots);
  if (heap) free(heap);
  return r;
}

/* native-reuse-token lane — the MOVE-semantics variant reuse, mirroring
 * the C backend's `kai_variant_reuse_at` (the helper emit_c emits for a
 * `__perceus_reuse_variant`). Unlike `kaix_reuse_or_alloc_variant` above
 * — which eager-decrefs each old slot 1:1 and so DOUBLE-FREES on a
 * non-bijective rb-tree rotation (a child migrating cross-slot is decref'd
 * here while it stays live in the rebuilt node) — this writes the new slot
 * words WITHOUT decref'ing the donor's old children. Perceus already
 * balanced the RC assuming move semantics (the deconstructing arm extracted
 * /owns the children; the reuse constructor consumes the donor shell), so
 * the eager decref is a double count. The uniqueness gate is INTACT: a
 * shared donor falls through to a fresh `kai_variant_u`, leaving the cell
 * for the match exit to reclaim — only the spurious child-decref is dropped.
 * Same boxed-args bridge as the wrapper above (mask==0, the native backend
 * lays every variant slot as a boxed `.ptr`; tagged-Int immediates ride a
 * `.ptr` slot untouched by move semantics). */
KaiValue *kaix_variant_reuse_at(KaiValue *scr, int32_t tag,
                                const char *name, int n, KaiValue **args) {
  if (n <= 0) return kai_variant_reuse_at(scr, tag, name, 0, 0, NULL);
  KaiVarSlot stack_slots[16];
  KaiVarSlot *slots = stack_slots;
  KaiVarSlot *heap = NULL;
  if (n > (int)(sizeof(stack_slots) / sizeof(stack_slots[0]))) {
    heap = (KaiVarSlot *) malloc((size_t) n * sizeof(KaiVarSlot));
    slots = heap;
  }
  for (int i = 0; i < n; i++) slots[i].ptr = args[i];
  KaiValue *r = kai_variant_reuse_at(scr, tag, name, n, 0, slots);
  if (heap) free(heap);
  return r;
}

/* native variant reuse leak (#872) — incref a kept child only when the reuse
 * donor is SHARED. The native reuse lowering fresh-allocs on a shared donor and
 * keeps borrowed references to the donor's kept children; the match-exit decref
 * would cascade-free them, so each embedded child needs its own ref. Unique
 * donors reuse in place and MOVE their children — no incref. Emitted once per
 * embedded borrowed child by the reuse lowering (multiset). Returns the child
 * so the LLVM emitter can route it through the boxed-call helper. */
KaiValue *kaix_incref_if_shared(KaiValue *donor, KaiValue *child) {
  kai_incref_if_shared(donor, child);
  return child;
}

/* ---------- token-model reuse-in-place (llvm-c-parity lane) ----------
 *
 * The simple `kaix_reuse_or_alloc_variant` above eager-decrefs each old
 * slot 1:1, which double-frees on a non-bijective rebuild (a recolor /
 * rotation that moves a subtree between slots). The C backend reaches the
 * rb-tree's reuse via a DIFFERENT, Koka-faithful protocol — the drop-
 * reuse-token model — which the LLVM bind-site now mirrors:
 *
 *   1. bind the consumed variant's pointer children BORROW (no incref)
 *      via `kaix_variant_arg_borrow`,
 *   2. capture a reuse token once at the arm top with
 *      `kaix_drop_reuse_token(scr, n)` — UNIQUE hands back the shell (its
 *      children having MOVED into the borrow binds), SHARED/MISMATCH
 *      decrefs non-recursively and returns NULL,
 *   3. rebuild with `kaix_variant_at(token, …)` — writes the new ctor
 *      into the donated cell IN PLACE (move semantics, no slot decref) or
 *      falls back to a fresh alloc when the token is NULL,
 *   4. on a tail that never consumes the token, free the bare shell with
 *      `kaix_reuse_free(token)` (no cascade into the moved children).
 *
 * These are thin forwarders over the stage2 statics; all the RC subtlety
 * lives there. `KaiReuse` is `KaiValue*` (runtime.h §reuse-token). */
__attribute__((always_inline)) KaiReuse kaix_drop_reuse_token(KaiValue *v, int n) { return kai_drop_reuse_token(v, n); }
void      kaix_reuse_free(KaiReuse at)                   { kai_reuse_free(at); }

/* The arm-top capture of a scrutinee its pattern matched: the tag test already
 * proved a variant cell of the rebuild's arity, so only uniqueness is tested. */
__attribute__((always_inline)) KaiReuse kaix_arm_top_token(KaiValue *v) {
  if (kai_check_unique(v)) {
#ifdef KAI_TRACE_RC
    kai_rc_tok_unique++;
#endif
    return v;
  }
  if (v->rc != INT32_MAX) v->rc -= 1;
#ifdef KAI_TRACE_RC
  kai_rc_tok_null_shared++;
#endif
  return kai_reuse_null;
}

/* Arm-top reuse token capture (#872). When `kaix_drop_reuse_token` returned
 * NULL the donor was SHARED — `kai_drop_reuse_token` already did the non-
 * recursive rc-- and the kept children did NOT move, so each kept pointer
 * child the rebuild embeds needs its own ref (the shell stays live for its
 * other owners). When the token is non-null (unique) the children MOVED, so no
 * incref. Emitted once per kept ptr binder by the arm-top lowering; returns the
 * child so the LLVM emitter routes it through the boxed-call helper. */
__attribute__((always_inline)) KaiValue *kaix_incref_if_token_null(KaiReuse token, KaiValue *child) {
  if (token == kai_reuse_null) kai_incref(child);
  return child;
}

/* Arm-top reuse, unique donor: release pointer slot `i`, a child no binder
 * moved out of the stolen shell. A null token (shared donor) keeps it. */
KaiReuse kaix_drop_slot_if_token(KaiReuse token, int32_t i) {
  if (token != kai_reuse_null) kai_decref(kai_var_slots(token)[i].ptr);
  return token;
}

/* A flat arm takes its scrutinee apart (`kai_arm_take`). On a cell it could
 * not take, each bound child gets its own reference. */
int32_t kaix_arm_take(KaiValue *v, int32_t unbound)   { return kai_arm_take(v, (uint32_t) unbound); }
void    kaix_arm_share(int32_t took, KaiValue *child) { if (!took) kai_incref(child); }

/* Borrow read of a variant pointer slot — the bind-site uses this in the
 * UNIQUE branch so the child is moved (not duplicated) into the rebuild.
 * Unlike `kaix_variant_arg` (which boxes typed slots and is borrow for
 * pointer slots per #747), this is the plain pointer-slot borrow the
 * token model needs; the LLVM backend only ever lays mask==0 pointer
 * slots, so the raw `.ptr` read is the borrow. */
KaiValue *kaix_variant_arg_borrow(KaiValue *v, int i)   { return kai_var_slots(v)[i].ptr; }

/* Rebuild-in-place over a donated token. Same boxed-args bridge as
 * `kaix_variant`: the LLVM emit hands KaiValue** for boxed args (Ints are
 * tagged immediates stored straight into mask==0 `.ptr` slots), stamp the
 * slot-mask shape with mask==0 and forward. A NULL token falls through to
 * a fresh `kai_variant_u` inside `kai_variant_at`. */
KaiValue *kaix_variant_at(KaiReuse at, int32_t tag, const char *name,
                          int n, KaiValue **args) {
  if (n <= 0) return kai_variant_at(at, tag, name, 0, 0, NULL);
  KaiVarSlot stack_slots[16];
  KaiVarSlot *slots = stack_slots;
  KaiVarSlot *heap = NULL;
  if (n > (int)(sizeof(stack_slots) / sizeof(stack_slots[0]))) {
    heap = (KaiVarSlot *) malloc((size_t) n * sizeof(KaiVarSlot));
    slots = heap;
  }
  for (int i = 0; i < n; i++) slots[i].ptr = args[i];
  KaiValue *r = kai_variant_at(at, tag, name, n, 0, slots);
  if (heap) free(heap);
  return r;
}

/* `kaix_variant_at` behind the plain 4-arg ctor call shape: `args[0]`
 * carries the arm-top reuse token, `args[1..n-1]` the slots. The TRMC
 * variant step rides this instead of a widened 5-arg call, which the
 * stage1-built emitter miscompiles (its RC pass wraps the node handle in
 * a dup that scribbles on the LLVM CallInst). */
KaiValue *kaix_variant_at_argv(int32_t tag, const char *name, int n,
                               KaiValue **args) {
  return kaix_variant_at((KaiReuse) args[0], tag, name, n - 1, args + 1);
}

/* i64-inline parity (#747) — reuse-in-place rebuild with a `slot_mask`.
 * The TRMC step (`llvm_emit_trmc_goto`) rebuilds a ctor INTO the donated
 * unique cell. It must write the SAME word kinds the typed construction
 * path (`kaix_variant_masked`) wrote, else a kind-1 Int slot the read side
 * fetches via `kaix_variant_arg_i64` (`.i64`) would hold a boxed pointer
 * (corruption: the LLVM rb-tree's `height` diverged from C until this
 * landed). `slots` aliases the IR's `[n x i64]` buffer: raw i64 for Int
 * slots, ptrtoint(ptr) for the rest. `kai_variant_at` re-registers
 * tag→mask, so a token-donated rebuild and a fresh alloc carry the same
 * mask. */
__attribute__((always_inline)) KaiValue *kaix_variant_at_masked(KaiReuse at, int32_t tag, const char *name,
                                 int n, int32_t mask, KaiVarSlot *slots) {
  if (n <= 0) return kai_variant_at(at, tag, name, 0, 0, NULL);
  return kai_variant_at(at, tag, name, n, (uint32_t) mask, slots);
}

/* i64-inline twin of `kaix_variant_at_argv`, KEPT AT 4 ARGS (tag,name,n,slots)
 * so the TRMC spine step's CallInst is not widened to a 5th `mask` arg — the
 * stage1-built emitter's RC pass dups a widened reused-node handle and
 * scribbles the CallInst (the `<Invalid operator>` verify failure). The mask is
 * NOT an argument: it is read from the tag's startup-registered slot mask
 * (`kai_slot_mask_of`, stamped by `kaix_register_one_payload_ctor` in tarea C),
 * so a token-donated rebuild lays the SAME word kinds a fresh
 * `kaix_variant_masked` cell does — the 3-routes-or-none invariant.
 * `slots[0].ptr` carries the arm-top reuse token, `slots[1..n-1]` the real
 * payload words (raw i64 for a kind-1 Int slot, ptrtoint(ptr) for boxed). */
__attribute__((always_inline)) KaiValue *kaix_variant_at_argv_i64(int32_t tag, const char *name, int n,
                                   KaiVarSlot *slots) {
  return kaix_variant_at_masked((KaiReuse) slots[0].ptr, tag, name, n - 1,
                                (int32_t) kai_slot_mask_of(tag), slots + 1);
}

/* i64-inline twin of `kaix_variant_reuse_at`: rebuild-in-place laying the SAME
 * kind-1 raw words a fresh `kaix_variant_masked` cell does. The mask is NOT an
 * argument — read from the tag's startup-registered slot mask
 * (`kai_slot_mask_of`), so the reuse and fresh routes share one mask source and
 * the CallInst stays at 4 args (no widening → no kaic1 dup-scribble). Mirror of
 * the C backend's `emit_reuse_variant_body` (`kai_variant_reuse_at` with the
 * real mask). Without the raw layout the reuse route wrote `.ptr` for a slot
 * the drop-walker (reading the tag's mask) treats as `.i64` — a tagged pointer
 * read as an integer (the rb-tree height divergence). */
__attribute__((always_inline)) KaiValue *kaix_variant_reuse_at_i64(KaiValue *scr, int32_t tag,
                                    const char *name, int n, KaiVarSlot *slots) {
  if (n <= 0) return kai_variant_reuse_at(scr, tag, name, 0, 0, NULL);
  return kai_variant_reuse_at(scr, tag, name, n,
                              (uint32_t) kai_slot_mask_of(tag), slots);
}

/* A rebuild whose token cannot host it, for a tag whose slot mask is
 * registered at startup: the token's block is recycled, then a fresh cell is
 * built inline, so the slot words never round-trip through the stack. */
__attribute__((always_inline)) KaiValue *kaix_variant_fresh_at(KaiReuse at, int32_t tag, int32_t n,
                                                                KaiVarSlot *slots) {
  kai_reuse_free(at);
  return kai_variant_u_fast(tag, n, slots);
}

/* Prefetch a cell the caller is about to visit; returns it unchanged. */
__attribute__((always_inline)) KaiValue *kaix_prefetch(KaiValue *p) {
  __builtin_prefetch(p, 0, 3);
  return p;
}

/* The reuse token can host the rebuild in place (kai_variant_at's test). */
__attribute__((always_inline)) int32_t kaix_reuse_fits(KaiValue *at, int32_t n) {
  return at != NULL && at->tag == KAI_VARIANT && at->var_n_args == n;
}

/* A unique token rebuilt as its own constructor keeps its tag and its rc of 1. */
__attribute__((always_inline)) KaiValue *kaix_reuse_keep(KaiValue *at) {
#ifdef KAI_TRACE_RC
  kai_rc_count_reuse();
#endif
  return at;
}

/* An in-place move of a unique cell rebuilt as its own constructor: the header
 * stays, and the reuse is counted. */
__attribute__((always_inline)) KaiValue *kaix_reuse_move_keep(KaiValue *at) {
  kai_rc_count_reuse();
  return at;
}

/* Retag a fitting token whose slots the caller already wrote. */
__attribute__((always_inline)) KaiValue *kaix_reuse_commit(KaiValue *at, int32_t tag) {
  at->variant_tag = tag;
  at->rc = 1;
#ifdef KAI_TRACE_RC
  kai_rc_count_reuse();
#endif
  return at;
}

/* Retag the unique scrutinee of a same-arity rebuild whose slots the caller
 * already wrote. */
__attribute__((always_inline)) KaiValue *kaix_reuse_move_commit(KaiValue *scr, int32_t tag) {
  scr->variant_tag = tag;
  kai_rc_count_reuse();
  return scr;
}

/* `kaix_variant_at_argv_i64` with the slot mask given by the caller. */
KaiValue *kaix_variant_at_argv_k(int32_t tag, const char *name, int n,
                                   int32_t mask, KaiVarSlot *slots) {
  return kaix_variant_at_masked((KaiReuse) slots[0].ptr, tag, name, n - 1, mask, slots + 1);
}

/* The two reuse rebuilds above with the slot mask given by the caller, a
 * compile-time constant in C-printed code, so the slot copy folds. */
KaiValue *kaix_variant_reuse_at_k(KaiValue *scr, int32_t tag,
                                    const char *name, int n, int32_t mask, KaiVarSlot *slots) {
  if (n <= 0) return kai_variant_reuse_at(scr, tag, name, 0, 0, NULL);
  return kai_variant_reuse_at(scr, tag, name, n, (uint32_t) mask, slots);
}

KaiValue *kaix_variant_reuse_move_k(KaiValue *scr, int32_t tag,
                                    const char *name, int n, int32_t mask, KaiVarSlot *slots) {
  if (scr != NULL && !kai_is_value(scr) && scr->tag == KAI_VARIANT &&
      scr->var_n_args == n && kai_check_unique(scr)) {
    for (int i = 0; i < n; ++i) kai_var_slots(scr)[i] = slots[i];
    scr->variant_tag = tag;
    kai_rc_count_reuse();
    return scr;
  }
  return kai_variant_u(tag, name, n, (uint32_t) mask, slots);
}

/* A lambda thunk's read of capture i. Borrowed: the closure owns its
   captures and releases them when it dies. */
KaiValue *kaix_capture(KaiValue *self, int i)             { return self->as.clo.captures[i]; }

KaiValue *kaix_core_list_length(KaiValue *xs)          { return kai_core_list_length(xs); }
KaiValue *kaix_core_list_append(KaiValue *a, KaiValue *b) { return kai_core_list_append(a, b); }
KaiValue *kaix_core_list_reverse(KaiValue *xs)         { return kai_core_list_reverse(xs); }

/* ---------- M12: chars, reals, records, fields ---------- */
KaiValue *kaix_char(uint32_t c)                           { return kai_char(c); }
KaiValue *kaix_real(double r)                             { return kai_real(r); }
KaiValue *kaix_unit(void)                                 { return kai_unit(); }

/* Record construction: fields[i] carries the value for names[i].
   `names` must point to string literals with program lifetime —
   the runtime stores them by reference and does not free them. */
KaiValue *kaix_record(int n, KaiValue **fields, const char **names) {
    return kai_record(n, fields, names);
}

/* Record construction from slot words read at the kinds `mask` names;
   `names` is a transient array canonicalised once per `site`. */
KaiValue *kaix_record_s(int n, int32_t mask, KaiVarSlot *slots, const char **names, const char ***site) {
    return kai_record_s(n, (uint32_t) mask, slots, names, site);
}
KaiValue *kaix_arena_record_s(int n, int32_t mask, KaiVarSlot *slots, const char **names, const char ***site) {
    return kai_arena_record_s(n, (uint32_t) mask, slots, names, site);
}

KaiValue *kaix_record_p(int n, KaiValue **fields, const char **names, const char ***site) {
    return kai_record_p(n, fields, names, site);
}
KaiValue *kaix_arena_record_p(int n, KaiValue **fields, const char **names, const char ***site) {
    return kai_arena_record_p(n, fields, names, site);
}

KaiValue *kaix_record_w4(int n, int32_t mask, const char **names, const char ***site,
                         uint64_t a, uint64_t b, uint64_t c, uint64_t d) {
    return kai_record_w4(n, (uint32_t) mask, names, site, a, b, c, d);
}
KaiValue *kaix_arena_record_w4(int n, int32_t mask, const char **names, const char ***site,
                               uint64_t a, uint64_t b, uint64_t c, uint64_t d) {
    return kai_arena_record_w4(n, (uint32_t) mask, names, site, a, b, c, d);
}

KaiValue *kaix_rec_stamp(KaiValue *rec, int32_t head_tag)   { return kai_rec_stamp(rec, head_tag); }

KaiValue *kaix_field_take_at(KaiValue *rec, int32_t i)       { return kai_op_field_take_at(rec, i); }
KaiValue *kaix_field_take_dup_at(KaiValue *rec, int32_t i)   { return kai_op_field_take_dup_at(rec, i); }
KaiValue *kaix_field_untake_at(KaiValue *rec, int32_t i)     { kai_op_field_untake_at(rec, i); return kai_unit(); }
KaiValue *kaix_field_at(KaiValue *rec, int32_t i)            { return kai_op_field_at(rec, i); }
KaiValue *kaix_field_borrow_at(KaiValue *rec, int32_t i)     { return kai_op_field_borrow_at(rec, i); }

/* Raw-Real box/unbox borders for the unboxed-Real native path (KIR
   mode-slave to the unbox pass). `kaix_real` (above) is the raw→boxed box.
   `kaix_real_field` is the box→raw BORROW: read the `double` payload of a
   boxed Real WITHOUT decref'ing it, mirroring the C-direct oracle's bare
   `(boxed)->as.r` in `unbox_boxed_scalar` (the box stays live for its
   owner's later drop). `kaix_take_real` is the box→raw CONSUME (last use):
   read the payload and decref, mirroring `kai_take_real`. The lowering
   picks borrow vs take from perceus's ownership verdict, exactly as the C
   oracle does. */
double kaix_real_field(KaiValue *v) { return v->as.r; }
double kaix_take_real(KaiValue *v)  { return kai_take_real(v); }
/* Enum-slot pack: read the variant_tag of a (nullary, interned) enum value
   and release the box — the word a kind-3 slot stores. Mirror of the C
   backend's `kai_take_enum` at construction (`{.i64 = kai_take_enum(...)}`);
   the decref is a no-op on the immortal singleton. */
int64_t kaix_take_enum(KaiValue *v)  { return kai_take_enum(v); }
/* Enum-slot unpack: re-box a kind-3 slot's immediate tag word into its
   interned immortal singleton — the read half of `kaix_take_enum`. The
   emitter's static-kind slot read (`KProjKind`) loads the raw word inline
   and calls this instead of the mask-consulting `kaix_variant_arg`. */
KaiValue *kaix_enum_slot_box(int64_t tag) { return kai_enum_slot_box(tag); }
/* Borrow-read a boxed Bool's raw i32 payload (0/1) without decref'ing —
   the box→raw border for a boxed Bool reaching the raw i1 path. */
/* Every boxed Bool is one of the two shared singletons, so the read is an
 * identity test the optimiser folds through a join of literal Bools. */
int32_t kaix_bool_field(KaiValue *v) { return (int32_t) (v == &kai_singleton_true); }
/* Borrow-read a boxed Char's raw codepoint without decref'ing — the
   box→raw border for a boxed Char reaching the raw u32 path. */
int32_t kaix_char_field(KaiValue *v) { return (int32_t) v->as.c; }
/* Borrow-read a boxed Byte's raw value without decref'ing — the box→raw
   border for a boxed Byte reaching the raw u8 path. */
int32_t kaix_byte_field(KaiValue *v) { return (int32_t) v->as.byte_val; }
/* Borrow-read a boxed fixed-width integer's raw payload without decref'ing
   — the box→raw border for a boxed Int32/UInt32/UInt64 reaching its raw
   register. Int32/UInt32 ride an i32 register; UInt64 an i64. */
int32_t kaix_int32_field(KaiValue *v)  { return v->as.i32; }
int32_t kaix_uint32_field(KaiValue *v) { return (int32_t) v->as.u32; }
int64_t kaix_uint64_field(KaiValue *v) { return (int64_t) v->as.u64; }
/* Int128 rides an i128 register; its payload spans two 8-byte halves, so
   the borrow reads through the alignment-safe load — never a bare
   `->as.i128`, whose 16-byte alignment the 8-byte KaiValue does not meet. */
__int128 kaix_int128_field(KaiValue *v) { return kai_i128_load(v); }

/* FFI v1 (issue #260) box→raw borrows for the native `extern "C" fn`
   shim. A shim unboxes each boxed param to its raw C scalar, calls the
   extern symbol, then decref's the boxed inputs — mirror of emit_c's
   `ffi_emit_arg_setup` + `ffi_emit_arg_decrefs`. These are BORROWS (no
   decref here): the shim's trailing `kaix_decref` releases the input.
   `kaix_int_field` reads the (possibly tagged/bignum) Int payload via the
   canonical `kai_intf`; `kaix_str_bytes` borrows the NUL-terminated byte
   buffer (`kai_str_from_bytes` always allocates `len + 1` and writes the
   terminator, so the `char *` is a valid C string for the extern). The
   pointer aliases inside the boxed String cell — load-bearing ordering:
   the shim must read it AND finish the extern call BEFORE the input decref,
   or the buffer is freed under the extern. */
int64_t     kaix_int_field(KaiValue *v) { return kai_intf(v); }
/* Read an honest fixed-width value box as i64 (numeric lane A): the
 * native FFI shim truncates it back to the exact C width. Sign/zero
 * extension follows the box tag so a uint32_t 0xFFFFFFFF stays positive. */
int64_t     kaix_fixed_val_field(KaiValue *v) {
    if (!v) return 0;
    switch ((KaiTag) v->tag) {
        case KAI_INT32:  return (int64_t) v->as.i32;
        case KAI_UINT32: return (int64_t) v->as.u32;
        case KAI_UINT64: return (int64_t) v->as.u64;
        default:         return kai_intf(v);
    }
}
const char *kaix_str_bytes(KaiValue *v) { return v->as.s.bytes; }
uint32_t kaix_str_len32(KaiValue *v) { return (uint32_t) v->as.s.len; }
#if KAI_HOST_JS
KaiValue *kaix_js_take_str(uint32_t n) { return kai_js_take_str(n); }
KaiValue *kaix_foreign_js(void *p) { return kai_foreign_js(p); }
#endif

/* Opaque-handle marshalling for the native backend. `kaix_foreign_ptr` is
   the box→raw BORROW (read the parked `void *`); `kaix_foreign` re-boxes a
   returned `void *` into a fresh KAI_FOREIGN value, which frees the parked
   pointer only once `kaix_ffi_own` gives it a destructor. */
void      *kaix_foreign_ptr(KaiValue *v) { return kai_foreign_ptr(v); }
KaiValue  *kaix_foreign(void *p)         { return kai_foreign(p); }

/* Pointer-mediated FFI boundary values (runtime/ffi_marshal.h). */
void     *kaix_ffi_arg(const char *d, KaiValue *v, const char *sym) { return kai_ffi_arg(d, v, sym); }
void      kaix_ffi_arg_check(const char *d, void *p, const char *sym) { kai_ffi_arg_check(d, p, sym); }
void      kaix_ffi_arg_done(const char *d, void *p) { kai_ffi_arg_done(d, p); }
KaiValue *kaix_ffi_ret(const char *d, void *raw, const char *sym) { return kai_ffi_ret(d, raw, sym); }
void     *kaix_ffi_out(const char *d) { return kai_ffi_out(d); }
void      kaix_ffi_out_check(void *cell, const char *sym) { kai_ffi_out_check(cell, sym); }
KaiValue *kaix_ffi_out_load(const char *d, void *cell, const char *sym) { return kai_ffi_out_load(d, cell, sym); }
void      kaix_ffi_out_done(void *cell) { kai_ffi_out_done(cell); }
KaiValue *kaix_ffi_results(int32_t n, KaiValue **xs) { return kai_ffi_results(n, xs); }
void      kaix_ffi_own(KaiValue *v, void (*drop)(void *)) { kai_ffi_own(v, drop); }
void     *kaix_ffi_callback(KaiValue *fn, void *const *pairs, int32_t n, const char *sym) { return kai_ffi_callback(fn, pairs, n, sym); }

/* ---------- m13: bit operations (compiler intrinsics) ----------
   The C-direct oracle (emit_c.kai) lowers each `bit_*` call INLINE to
   the matching C operator. The native backend routes a core callee
   to `kaix_core_<nm>`, so it needs a linkable shim per bit op — there
   is no `kai_core_bit_*` static body to forward to (the oracle never
   created one). These reproduce the oracle's operator + refcount shape
   exactly: read both KaiInts (`kai_intf`), apply the operator, box the
   result, then decref each input once (the caller hands us values we own,
   mirroring `kai_op_add` in runtime.h). Slot/repr identical to the oracle
   keeps native byte-identical with the C path. */
KaiValue *kaix_core_bit_and(KaiValue *a, KaiValue *b)  { KaiValue *r = kai_int(kai_intf(a) & kai_intf(b)); kai_decref(a); kai_decref(b); return r; }
KaiValue *kaix_core_bit_or(KaiValue *a, KaiValue *b)   { KaiValue *r = kai_int(kai_intf(a) | kai_intf(b)); kai_decref(a); kai_decref(b); return r; }
KaiValue *kaix_core_bit_xor(KaiValue *a, KaiValue *b)  { KaiValue *r = kai_int(kai_intf(a) ^ kai_intf(b)); kai_decref(a); kai_decref(b); return r; }
KaiValue *kaix_core_bit_not(KaiValue *a)               { KaiValue *r = kai_int(~ kai_intf(a)); kai_decref(a); return r; }
/* Shift family: shifted-out bits wrap (uint64_t compute, the Int
   wrapping discipline) and the count is masked `& 63`, so every shift
   is defined C — mirrors the C backend's inline lowering exactly. */
KaiValue *kaix_core_bit_shl(KaiValue *a, KaiValue *b)  { KaiValue *r = kai_int((int64_t)((uint64_t) kai_intf(a) << (kai_intf(b) & 63))); kai_decref(a); kai_decref(b); return r; }
/* Arithmetic shift: signed `>>` preserves the sign bit. */
KaiValue *kaix_core_bit_shr(KaiValue *a, KaiValue *b)  { KaiValue *r = kai_int(kai_intf(a) >> (kai_intf(b) & 63)); kai_decref(a); kai_decref(b); return r; }
/* Logical shift: cast through uint64_t to zero-fill, back to int64_t. */
KaiValue *kaix_core_bit_ushr(KaiValue *a, KaiValue *b) { KaiValue *r = kai_int((int64_t)(((uint64_t) kai_intf(a)) >> (kai_intf(b) & 63))); kai_decref(a); kai_decref(b); return r; }
KaiValue *kaix_core_bit_count(KaiValue *a)             { KaiValue *r = kai_int((int64_t) __builtin_popcountll((uint64_t) kai_intf(a))); kai_decref(a); return r; }
KaiValue *kaix_core_bit_test(KaiValue *a, KaiValue *b) { KaiValue *r = kai_bool(((kai_intf(a) >> (kai_intf(b) & 63)) & 1) != 0); kai_decref(a); kai_decref(b); return r; }
KaiValue *kaix_core_bit_set(KaiValue *a, KaiValue *b)    { KaiValue *r = kai_int(kai_intf(a) | (int64_t)((uint64_t)1 << (kai_intf(b) & 63))); kai_decref(a); kai_decref(b); return r; }
KaiValue *kaix_core_bit_clear(KaiValue *a, KaiValue *b)  { KaiValue *r = kai_int(kai_intf(a) & ~(int64_t)((uint64_t)1 << (kai_intf(b) & 63))); kai_decref(a); kai_decref(b); return r; }
KaiValue *kaix_core_bit_toggle(KaiValue *a, KaiValue *b) { KaiValue *r = kai_int(kai_intf(a) ^ (int64_t)((uint64_t)1 << (kai_intf(b) & 63))); kai_decref(a); kai_decref(b); return r; }

/* Full core set — anything the compiler (stage 2's own source)
   calls directly when compiled through the LLVM backend. */
KaiValue *kaix_core_args(void)                           { return kai_core_args(); }
KaiValue *kaix_core_program_name(void)                   { return kai_core_program_name(); }
/* Second spelling of the same entry point: a stdlib wrapper named like the
   builtin it forwards to cannot reach it under its own name. */
KaiValue *kaix_core_core_program_name(void)              { return kai_core_program_name(); }
KaiValue *kaix_core_stdlib_path(void)                    { return kai_core_stdlib_path(); }
KaiValue *kaix_core_abspath(KaiValue *p)                 { return kai_core_abspath(p); }
KaiValue *kaix_core_exit(KaiValue *v)                    { return kai_core_exit(v); }
/* kaix_core_panic is defined above near kaix_match_panic. */
/* Issue #513: Array[Byte] file round-trip. Same shape as the
 * exists/delete/rename wrappers above — the C-side statics live
 * in runtime.h; the LLVM emit references the `kaix_` names. */
KaiValue *kaix_core___file_read(KaiValue *p)               { return kai_core_read_file(p); }
KaiValue *kaix_core___file_write(KaiValue *p, KaiValue *c) { return kai_core_write_file(p, c); }
KaiValue *kaix_core___file_append(KaiValue *p, KaiValue *c){ return kai_core_file_append(p, c); }
KaiValue *kaix_core___file_create_new(KaiValue *p, KaiValue *c, KaiValue *m) { return kai_core_file_create_new(p, c, m); }
KaiValue *kaix_core___file_set_mode(KaiValue *p, KaiValue *m) { return kai_core_file_set_mode(p, m); }
KaiValue *kaix_core___file_exists(KaiValue *p)             { return kai_core_file_exists(p); }
KaiValue *kaix_core___file_delete(KaiValue *p)             { return kai_core_file_delete(p); }
KaiValue *kaix_core___file_rename(KaiValue *f, KaiValue *t){ return kai_core_file_rename(f, t); }
KaiValue *kaix_core___file_read_range(KaiValue *p, KaiValue *o, KaiValue *l) { return kai_core_file_read_range(p, o, l); }
KaiValue *kaix_core___file_read_bytes(KaiValue *p)              { return kai_core_file_read_bytes(p); }
KaiValue *kaix_core___file_write_bytes(KaiValue *p, KaiValue *b){ return kai_core_file_write_bytes(p, b); }
KaiValue *kaix_core_dir_list_dir(KaiValue *p)            { return kai_core_dir_list_dir(p); }
KaiValue *kaix_core_dir_create_dir(KaiValue *p)          { return kai_core_dir_create_dir(p); }
KaiValue *kaix_core_dir_remove_dir(KaiValue *p)          { return kai_core_dir_remove_dir(p); }
KaiValue *kaix_core_dir_remove_all(KaiValue *p)          { return kai_core_dir_remove_all(p); }
KaiValue *kaix_core_dir_walk(KaiValue *p)                { return kai_core_dir_walk(p); }
KaiValue *kaix_core_file_metadata(KaiValue *p)            { return kai_core_file_metadata(p); }
KaiValue *kaix_core_file_symlink_metadata(KaiValue *p)    { return kai_core_file_symlink_metadata(p); }
KaiValue *kaix_core_file_canonicalize(KaiValue *p)      { return kai_core_file_canonicalize(p); }
KaiValue *kaix_core_dir_list_entries(KaiValue *p)         { return kai_core_dir_list_entries(p); }
KaiValue *kaix_core_dir_current_dir(void)                { return kai_core_dir_current_dir(); }
KaiValue *kaix_core_dir_temp_dir(void)                   { return kai_core_dir_temp_dir(); }
KaiValue *kaix_core_read_line(void)                      { return kai_core_read_line(); }
KaiValue *kaix_core_read_bytes(KaiValue *n)              { return kai_core_read_bytes(n); }
KaiValue *kaix_core_real_to_string(KaiValue *v)          { return kai_core_real_to_string(v); }
KaiValue *kaix_core_int_to_real(KaiValue *v)             { return kai_core_int_to_real(v); }
KaiValue *kaix_core_real_to_int(KaiValue *v)             { return kai_core_real_to_int(v); }
KaiValue *kaix_core_string_to_int(KaiValue *s)           { return kai_core_string_to_int(s); }
KaiValue *kaix_core_string_to_real(KaiValue *s)          { return kai_core_string_to_real(s); }
KaiValue *kaix_core_string_length(KaiValue *s)           { return kai_core_string_length(s); }
int64_t kaix_core_string_length_raw(KaiValue *s)         { return kai_core_string_length_raw(s); }
KaiValue *kaix_core_string_concat(KaiValue *a, KaiValue *b) { return kai_core_string_concat(a, b); }
KaiValue *kaix_core_string_concat_all(KaiValue *xs)         { return kai_core_string_concat_all(xs); }
KaiValue *kaix_core_string_join(KaiValue *xs, KaiValue *sep){ return kai_core_string_join(xs, sep); }
KaiValue *kaix_core_string_slice(KaiValue *s, KaiValue *i, KaiValue *n) { return kai_core_string_slice(s, i, n); }
KaiValue *kaix_core_string_split(KaiValue *s, KaiValue *d)  { return kai_core_string_split(s, d); }
KaiValue *kaix_core_string_contains(KaiValue *s, KaiValue *sub) { return kai_core_string_contains(s, sub); }
KaiValue *kaix_core_string_find(KaiValue *s, KaiValue *sub)     { return kai_core_string_find(s, sub); }
KaiValue *kaix_core_string_rfind(KaiValue *s, KaiValue *sub)    { return kai_core_string_rfind(s, sub); }
KaiValue *kaix_core_string_has_at(KaiValue *s, KaiValue *sub, KaiValue *off) { return kai_core_string_has_at(s, sub, off); }
KaiValue *kaix_core_string_to_bytes(KaiValue *s)          { return kai_core_string_to_bytes(s); }
KaiValue *kaix_core_string_to_byte_list(KaiValue *s)      { return kai_core_string_to_byte_list(s); }
KaiValue *kaix_core_string_is_utf8(KaiValue *s)           { return kai_core_string_is_utf8(s); }
KaiValue *kaix_core_to_int_radix(KaiValue *s, KaiValue *r)     { return kai_core_to_int_radix(s, r); }
KaiValue *kaix_core_int_to_string_radix(KaiValue *v, KaiValue *r) { return kai_core_int_to_string_radix(v, r); }
KaiValue *kaix_core_char_at(KaiValue *s, KaiValue *i)       { return kai_core_char_at(s, i); }
KaiValue *kaix_core_char_to_int(KaiValue *c)                { return kai_core_char_to_int(c); }
KaiValue *kaix_core_int_to_char(KaiValue *i)                { return kai_core_int_to_char(i); }
KaiValue *kaix_core_char_to_string(KaiValue *c)             { return kai_core_char_to_string(c); }
KaiValue *kaix_core_int_to_byte_string(KaiValue *i)         { return kai_core_int_to_byte_string(i); }
KaiValue *kaix_core_string_byte_at_int(KaiValue *s, KaiValue *i) { return kai_core_string_byte_at_int(s, i); }
int64_t kaix_core_string_byte_at_int_raw(KaiValue *s, int64_t i) { return kai_core_string_byte_at_int_raw(s, i); }
KaiValue *kaix_core_string_cp_at(KaiValue *s, KaiValue *off)  { return kai_core_string_cp_at(s, off); }
KaiValue *kaix_core_string_cp_len(KaiValue *s, KaiValue *off) { return kai_core_string_cp_len(s, off); }
KaiValue *kaix_core_string_reverse(KaiValue *s)            { return kai_core_string_reverse(s); }
KaiValue *kaix_core_string_to_lower_ascii(KaiValue *s)   { return kai_core_string_to_lower_ascii(s); }
KaiValue *kaix_core_string_to_upper_ascii(KaiValue *s)   { return kai_core_string_to_upper_ascii(s); }
KaiValue *kaix_core_string_hash(KaiValue *s)                { return kai_core_string_hash(s); }
KaiValue *kaix_core_int_to_le4(KaiValue *n)                 { return kai_core_int_to_le4(n); }
KaiValue *kaix_core_int_to_le8(KaiValue *n)                 { return kai_core_int_to_le8(n); }
KaiValue *kaix_core_bytes_blit(KaiValue *d, KaiValue *o, KaiValue *s, KaiValue *so, KaiValue *n) { return kai_core_bytes_blit(d, o, s, so, n); }
KaiValue *kaix_core_bytes_put_le(KaiValue *d, KaiValue *o, KaiValue *v, KaiValue *w) { return kai_core_bytes_put_le(d, o, v, w); }
KaiValue *kaix_core_bytes_get_le(KaiValue *s, KaiValue *o, KaiValue *w)       { return kai_core_bytes_get_le(s, o, w); }
KaiValue *kaix_core_bytes_put_string(KaiValue *d, KaiValue *o, KaiValue *s)   { return kai_core_bytes_put_string(d, o, s); }
KaiValue *kaix_core_bytes_get_string(KaiValue *s, KaiValue *o, KaiValue *n)   { return kai_core_bytes_get_string(s, o, n); }
KaiValue *kaix_core_pbkdf2_hmac_sha256(KaiValue *pw, KaiValue *salt, KaiValue *c, KaiValue *len) { return kai_core_pbkdf2_hmac_sha256(pw, salt, c, len); }
KaiValue *kaix_core_scrypt(KaiValue *pw, KaiValue *salt, KaiValue *n, KaiValue *r, KaiValue *p, KaiValue *len) { return kai_core_scrypt(pw, salt, n, r, p, len); }
KaiValue *kaix_core_real_bits(KaiValue *v)                  { return kai_core_real_bits(v); }
KaiValue *kaix_core_array_make(KaiValue *n, KaiValue *init)           { return kai_core_array_make(n, init); }
KaiValue *kaix_core_array_empty(void)                                 { return kai_core_array_empty(); }
KaiValue *kaix_core_array_length(KaiValue *a)                         { return kai_core_array_length(a); }
KaiValue *kaix_core_array_length_borrow(KaiValue *a)                  { return kai_core_array_length_borrow(a); }
KaiValue *kaix_core_array_same(KaiValue *a, KaiValue *b)              { return kai_core_array_same(a, b); }
KaiValue *kaix_core_array_get(KaiValue *a, KaiValue *i)               { return kai_core_array_get(a, i); }
KaiValue *kaix_core_array_get_borrow(KaiValue *a, KaiValue *i)        { return kai_core_array_get_borrow(a, i); }
KaiValue *kaix_core_array_take(KaiValue *a, KaiValue *i)              { return kai_core_array_take(a, i); }
KaiValue *kaix_core_array_set(KaiValue *a, KaiValue *i, KaiValue *v)  { return kai_core_array_set(a, i, v); }
KaiValue *kaix_core_array_grow(KaiValue *a, KaiValue *n, KaiValue *init) { return kai_core_array_grow(a, n, init); }
KaiValue *kaix_core_vec_make(KaiValue *n, KaiValue *init)             { return kai_core_vec_make(n, init); }
KaiValue *kaix_core_vec_empty(void)                                   { return kai_core_vec_empty(); }
KaiValue *kaix_core_vec_length(KaiValue *v)                           { return kai_core_vec_length(v); }
KaiValue *kaix_core_vec_get(KaiValue *v, KaiValue *i)                 { return kai_core_vec_get(v, i); }
KaiValue *kaix_core_vec_set(KaiValue *v, KaiValue *i, KaiValue *x)    { return kai_core_vec_set(v, i, x); }
KaiValue *kaix_core_vec_push(KaiValue *v, KaiValue *x)                { return kai_core_vec_push(v, x); }
KaiValue *kaix_core_vec_length_borrow(KaiValue *v)                    { return kai_core_vec_length_borrow(v); }
KaiValue *kaix_core_vec_get_borrow(KaiValue *v, KaiValue *i)          { return kai_core_vec_get_borrow(v, i); }
const void *kaix_vec_raw_slot(KaiValue *v, int64_t i)                 { return kai_vec_raw_slot(v, i); }
KaiValue *kaix_core_vec_slice(KaiValue *v, KaiValue *s, KaiValue *n)  { return kai_core_vec_slice(v, s, n); }
KaiValue *kaix_core_vec_tail_from(KaiValue *v, KaiValue *s)           { return kai_core_vec_tail_from(v, s); }
KaiValue *kaix_core_vec_reserve(KaiValue *n)                          { return kai_core_vec_reserve(n); }
KaiValue *kaix_core_vec_from_list(KaiValue *xs)                       { return kai_core_vec_from_list(xs); }
/* Vec raw element paths (compiler-fused): field read without record
 * rebuild, push/set of an unpacked record literal. */
KaiValue *kaix_vec_field_boxed(KaiValue *v, int64_t i, int32_t fidx, int32_t owned) { return kai_vec_field_boxed(v, i, fidx, owned); }
KaiValue *kaix_vec_push_rec_raw(KaiValue *v, int64_t n, KaiValue **xs, const char **names, int32_t mask) { return kai_vec_push_rec_raw(v, n, xs, names, (uint32_t) mask); }
KaiValue *kaix_vec_set_rec_raw(KaiValue *v, KaiValue *i, int64_t n, KaiValue **xs) { return kai_vec_set_rec_raw(v, i, n, xs); }
/* Vec raw scalar paths: always inlined, so a loop over a read keeps its
 * guards hoistable and a write keeps its in-place store in the caller. */
__attribute__((always_inline)) int64_t kaix_vec_field_i64(KaiValue *v, int64_t i, int32_t fidx, int32_t n, int32_t owned) { return kai_vec_field_i64(v, i, fidx, n, owned); }
__attribute__((always_inline)) double kaix_vec_field_f64(KaiValue *v, int64_t i, int32_t fidx, int32_t n, int32_t owned) { return kai_vec_field_f64(v, i, fidx, n, owned); }
__attribute__((always_inline)) int64_t kaix_vec_get_i64(KaiValue *v, int64_t i, int32_t owned) { return kai_vec_get_i64(v, i, owned); }
__attribute__((always_inline)) double kaix_vec_get_f64(KaiValue *v, int64_t i, int32_t owned) { return kai_vec_get_f64(v, i, owned); }
__attribute__((always_inline)) KaiValue *kaix_vec_push_rec_bits(KaiValue *v, int64_t n, const int64_t *bits, const char *kinds, const char **names, int32_t mask) { return kai_vec_push_rec_bits(v, n, bits, kinds, names, (uint32_t) mask); }
__attribute__((always_inline)) KaiValue *kaix_vec_set_rec_bits(KaiValue *v, int64_t i, int64_t n, const int64_t *bits, const char *kinds) { return kai_vec_set_rec_bits(v, i, n, bits, kinds); }
__attribute__((always_inline)) KaiValue *kaix_vec_push_i64(KaiValue *v, int64_t x) { return kai_vec_push_bits(v, x, KAI_INT); }
__attribute__((always_inline)) KaiValue *kaix_vec_push_f64(KaiValue *v, double x) { return kai_vec_push_bits(v, kai_real_bits(x), KAI_REAL); }
__attribute__((always_inline)) KaiValue *kaix_vec_set_i64(KaiValue *v, int64_t i, int64_t x) { return kai_vec_set_bits(v, i, x, KAI_INT); }
__attribute__((always_inline)) KaiValue *kaix_vec_set_f64(KaiValue *v, int64_t i, double x) { return kai_vec_set_bits(v, i, kai_real_bits(x), KAI_REAL); }
/* Issue #364: `impl Rem for Real` in stdlib/protocols.kai delegates
 * to this libm fmod binding. Listed in the LLVM core table so the
 * monomorphised __pimpl_Rem_Real_rem body resolves a real symbol. */
KaiValue *kaix_core_real_rem(KaiValue *a, KaiValue *b)                { return kai_core_real_rem(a, b); }
/* Issue #522: stdlib/math/real libm bindings. Mirrors the C-side
 * core table libm block; needed at link time when the LLVM emit
 * references @kaix_core_real_<libm-op>. */
KaiValue *kaix_core_real_sqrt(KaiValue *x)                            { return kai_core_real_sqrt(x); }
KaiValue *kaix_core_real_cbrt(KaiValue *x)                            { return kai_core_real_cbrt(x); }
KaiValue *kaix_core_real_exp(KaiValue *x)                             { return kai_core_real_exp(x); }
KaiValue *kaix_core_real_log(KaiValue *x)                             { return kai_core_real_log(x); }
KaiValue *kaix_core_real_log2(KaiValue *x)                            { return kai_core_real_log2(x); }
KaiValue *kaix_core_real_log10(KaiValue *x)                           { return kai_core_real_log10(x); }
KaiValue *kaix_core_real_sin(KaiValue *x)                             { return kai_core_real_sin(x); }
KaiValue *kaix_core_real_cos(KaiValue *x)                             { return kai_core_real_cos(x); }
KaiValue *kaix_core_real_tan(KaiValue *x)                             { return kai_core_real_tan(x); }
KaiValue *kaix_core_real_asin(KaiValue *x)                            { return kai_core_real_asin(x); }
KaiValue *kaix_core_real_acos(KaiValue *x)                            { return kai_core_real_acos(x); }
KaiValue *kaix_core_real_atan(KaiValue *x)                            { return kai_core_real_atan(x); }
KaiValue *kaix_core_real_sinh(KaiValue *x)                            { return kai_core_real_sinh(x); }
KaiValue *kaix_core_real_cosh(KaiValue *x)                            { return kai_core_real_cosh(x); }
KaiValue *kaix_core_real_tanh(KaiValue *x)                            { return kai_core_real_tanh(x); }
KaiValue *kaix_core_real_signum(KaiValue *x)                          { return kai_core_real_signum(x); }
KaiValue *kaix_core_real_is_nan(KaiValue *x)                          { return kai_core_real_is_nan(x); }
KaiValue *kaix_core_real_is_inf(KaiValue *x)                          { return kai_core_real_is_inf(x); }
KaiValue *kaix_core_real_pow(KaiValue *a, KaiValue *b)                { return kai_core_real_pow(a, b); }
KaiValue *kaix_core_real_atan2(KaiValue *a, KaiValue *b)              { return kai_core_real_atan2(a, b); }
/* Issue #523: m8 mailbox runtime bindings. Mirrors the C-side
 * core table mailbox block; needed at link time when the LLVM
 * emit references @kaix_core_mailbox_* (e.g. via
 * stdlib/actor.kai's spawn_actor / send / receive surface). */
KaiValue *kaix_core_mailbox_alloc(void)                               { return kai_core_mailbox_alloc(); }
KaiValue *kaix_core_mailbox_alloc_bounded(KaiValue *cap, KaiValue *overflow) { return kai_core_mailbox_alloc_bounded(cap, overflow); }
KaiValue *kaix_core_mailbox_alloc_unowned(void)                       { return kai_core_mailbox_alloc_unowned(); }
KaiValue *kaix_core_mailbox_alloc_bounded_unowned(KaiValue *cap, KaiValue *overflow) { return kai_core_mailbox_alloc_bounded_unowned(cap, overflow); }
/* KAI_HOT_ONLY: these mailbox/actor ops reach the scheduler (recv parks
 * through swapcontext, spawn_actor_fiber schedules a fiber). They must
 * NOT be compiled into the inlinable hot bitcode — see the header note on
 * the hot/owner split. The owner TU (cc, not clang) carries them. */
#if !defined(KAI_HOT_ONLY)
KaiValue *kaix_core_mailbox_assign_owner(KaiValue *pid, KaiValue *fiber) { return kai_core_mailbox_assign_owner(pid, fiber); }
KaiValue *kaix_core_spawn_actor_fiber(KaiValue *pid, KaiValue *thunk) { return kai_core_spawn_actor_fiber(pid, thunk); }
KaiValue *kaix_core_mailbox_send(KaiValue *pid, KaiValue *msg)        { return kai_core_mailbox_send(pid, msg); }
KaiValue *kaix_core_mailbox_recv(KaiValue *pid)                       { return kai_core_mailbox_recv(pid); }
KaiValue *kaix_core_mailbox_recv_timeout(KaiValue *pid, KaiValue *ns) { return kai_core_mailbox_recv_timeout(pid, ns); }
KaiValue *kaix_core_mailbox_free(KaiValue *pid)                       { return kai_core_mailbox_free(pid); }
#endif /* !KAI_HOT_ONLY */
/* Lane 4 (#473) Byte primitive ops. Mirrors the C-side core
 * table; needed at link time when the LLVM emit references
 * @kaix_core_byte_* (e.g. via stdlib/protocols.kai's
 * BinSerialize impls calling byte_to_int / int_to_byte). */
KaiValue *kaix_core_int_to_byte(KaiValue *v)                          { return kai_core_int_to_byte(v); }
KaiValue *kaix_core_byte_to_int(KaiValue *v)                          { return kai_core_byte_to_int(v); }
KaiValue *kaix_core_byte_add(KaiValue *a, KaiValue *b)                { return kai_core_byte_add(a, b); }
KaiValue *kaix_core_byte_sub(KaiValue *a, KaiValue *b)                { return kai_core_byte_sub(a, b); }
KaiValue *kaix_core_byte_eq(KaiValue *a, KaiValue *b)                 { return kai_core_byte_eq(a, b); }
KaiValue *kaix_core_byte_lt(KaiValue *a, KaiValue *b)                 { return kai_core_byte_lt(a, b); }
KaiValue *kaix_core_byte_to_string(KaiValue *v)                       { return kai_core_byte_to_string(v); }

/* Fixed-width integer prims (numeric lane A). */
KaiValue *kaix_core_int32_to_string(KaiValue *v)   { return kai_core_int32_to_string(v); }
KaiValue *kaix_core_uint32_to_string(KaiValue *v)  { return kai_core_uint32_to_string(v); }
KaiValue *kaix_core_uint64_to_string(KaiValue *v)  { return kai_core_uint64_to_string(v); }
KaiValue *kaix_core_int128_to_string(KaiValue *v)  { return kai_core_int128_to_string(v); }
KaiValue *kaix_core_int_to_int32(KaiValue *v)      { return kai_core_int_to_int32(v); }
KaiValue *kaix_core_int_to_uint32(KaiValue *v)     { return kai_core_int_to_uint32(v); }
KaiValue *kaix_core_int_to_uint64(KaiValue *v)     { return kai_core_int_to_uint64(v); }
KaiValue *kaix_core_int_to_int128(KaiValue *v)     { return kai_core_int_to_int128(v); }
KaiValue *kaix_core_int32_to_int(KaiValue *v)      { return kai_core_int32_to_int(v); }
KaiValue *kaix_core_uint32_to_int(KaiValue *v)     { return kai_core_uint32_to_int(v); }
KaiValue *kaix_core_uint64_to_int(KaiValue *v)     { return kai_core_uint64_to_int(v); }
KaiValue *kaix_core_int128_to_int(KaiValue *v)     { return kai_core_int128_to_int(v); }
KaiValue *kaix_core_ref_make(KaiValue *init)                          { return kai_core_ref_make(init); }
KaiValue *kaix_core_ref_get(KaiValue *r)                              { return kai_core_ref_get(r); }
KaiValue *kaix_const_once(KaiValue **slot, KaiValue *init)             { return kai_const_once(slot, init); }
KaiValue *kaix_core_ref_set(KaiValue *r, KaiValue *v)                 { return kai_core_ref_set(r, v); }
KaiValue *kaix_core_ref_take(KaiValue *r)                             { return kai_core_ref_take(r); }
KaiValue *kaix_core_ref_take_ok(void)                                 { return kai_core_ref_take_ok(); }
KaiValue *kaix_core_ref_store(KaiValue *r, KaiValue *v)               { return kai_core_ref_store(r, v); }
KaiValue *kaix_core_defer(KaiValue *thunk)                            { return kai_seq_defer(thunk); }
KaiValue *kaix_core_force(KaiValue *s)                                { return kai_seq_force(s); }
KaiValue *kaix_core_filter_cell(KaiValue *s, KaiValue *p)             { return kai_seq_filter(s, p); }
KaiValue *kaix_core_once(KaiValue *init)                              { return kai_seq_once(init); }
KaiValue *kaix_core_retain_userdata(KaiValue *v)                      { return kai_ffi_retain(v); }
KaiValue *kaix_core_copy_bytes(KaiValue *b, KaiValue *n)             { return kai_ffi_copy_bytes(b, n); }
KaiValue *kaix_core_take_userdata(KaiValue *u)                        { return kai_ffi_take(u); }
KaiValue *kaix_core_release_userdata(KaiValue *u)                     { return kai_ffi_release(u); }
/* `unit_name(x)` is a COMPILE-TIME intrinsic in the C-direct backend
 * (emit_c resolves it to the value's unit-of-measure name as a string
 * literal). The native backend lowers it as a plain call, so it needs a
 * runtime symbol. A value without a unit-of-measure (the only shape the
 * current native subset reaches — e.g. `Show[Real]`) yields the empty
 * string, matching the C-direct constant. A UoM-carrying value would need
 * the static resolution; that lands when the native walk grows UoM. */
KaiValue *kaix_core_unit_name(KaiValue *x)                            { if (x) kai_decref(x); return kai_str(""); }

/* Unwind-stack pop: a leaf store on the fiber the push returned, so it is
 * safe to inline. The push reads the active fiber and stays owner-side. */
void kaix_unw_pop(KaiFiber *f) { kai_unw_pop(f); }
KaiFiber *kaix_unw_push_f(KaiFiber **cache, KaiValue **base, int64_t n) { return kai_unw_push_c(cache, base, (intptr_t) n); }
/* The Ev blob the emitter builds follows the C struct convention: handler_id, env, state, then the op pointers. */
typedef struct { KaiHandlerId handler_id; void *env; KaiValue *state; void *ops[1]; } KaixEvBlob;
#define KAIX_EV_FIELD(ev, member) ((char *) (ev) + offsetof(KaixEvBlob, member))
#define KAIX_EV_OP(ev, idx) ((void **) (KAIX_EV_FIELD(ev, ops)) + ((idx) - 3))

KaiFiber *kaix_unw_push_ev_state_f(KaiFiber **cache, void *ev) { return kai_unw_push_c(cache, (KaiValue **) KAIX_EV_FIELD(ev, state), 1); }

/* ---------- op dispatch fast path ----------
 * The leaf steps of a perform, inlined into the perform site. The rare
 * paths reach a context switch, so they stay in the owner: delivering a
 * pending cancel (`kaix_cancel_deliver`) and unwinding to the handle a
 * clause abandoned (`kaix_op_discard`). A frame never changes fiber, so
 * the fiber read once serves the whole perform. */
void kaix_cancel_deliver(KaiFiber *f);
__attribute__((noreturn)) void kaix_op_discard(KaiEvidence *node, KaiValue *op_r);

KaiFiber *kaix_dispatch_fiber(void) { return kai_current_fiber(); }

void kaix_cancel_poll(KaiFiber *f) {
    if (__builtin_expect(atomic_load_explicit(&f->cancel_requested, memory_order_relaxed), 0))
        kaix_cancel_deliver(f);
}

void *kaix_evidence_node_handler(void *node_v) {
    KaiEvidence *node = (KaiEvidence *) node_v;
    return node == NULL ? NULL : node->handler;
}

/* Marks `node` in dispatch across the clause call, so a perform of the
 * same effect inside the clause resolves past it; returns the previous
 * mark for `kaix_disp_leave`. */
void *kaix_disp_enter(KaiFiber *f, void *node_v) {
    KaiEvidence *prev = f->in_dispatch_node;
    f->in_dispatch_node = (KaiEvidence *) node_v;
    return (void *) prev;
}

void kaix_disp_leave(KaiFiber *f, void *prev_v) { f->in_dispatch_node = (KaiEvidence *) prev_v; }

void kaix_cont_init_identity(KaiCont *k, KaiHandlerId hid) { kai_cont_init_identity(k, hid); }

KaiValue *kaix_cont_resume(KaiCont *k, KaiValue *v) { return kai_cont_resume(k, v); }

/* An Ev blob starts with `handler_id`, `env`, `state`, then one op fn-ptr
 * per op in declaration order: op `i` is field `3 + i`. */
void *kaix_ev_op_at(void *ev, int64_t idx) { return *KAIX_EV_OP(ev, idx); }

KaiHandlerId kaix_ev_handler_id(void *ev) { return ((KaiHandlerId *) ev)[0]; }

/* The op's value when its clause resumed; otherwise the clause's value
 * leaves through the handle it abandoned. */
KaiValue *kaix_op_finish(void *node_v, void *k_v, KaiValue *op_r) {
    KaiEvidence *node = (KaiEvidence *) node_v;
    KaiCont *k = (KaiCont *) k_v;
    if (__builtin_expect(node != NULL && k != NULL && k->status == KAI_CONT_UNRESUMED &&
                         node->handle_jmp != NULL, 0))
        kaix_op_discard(node, op_r);
    return op_r;
}

/* m7c-d — clause-body helper for the 2-arg `resume(v, ns)` form.
 * Every Ev<Eff> struct begins with `KaiHandlerId` (8 bytes) +
 * `void *env` (8 bytes), so `state` lives at byte offset 16. */
void kaix_clause_state_set(void *self, KaiValue *v) {
    *((KaiValue **) KAIX_EV_FIELD(self, state)) = v;
}

/* Stateful-clause prologue helper (native walk, subset 2b): read the
 * `state` slot of the clause's `self` (the dispatched Ev blob) so the
 * body's free `state` / `log` registers resolve. Same byte-16 offset as
 * `kaix_clause_state_set` — the layout's KaiHandlerId(8) + void*env(8)
 * prefix is invariant across every Ev<Eff>. The native backend binds the
 * result under `state` (and the legacy alias `log`) in the entry block,
 * mirroring emit_c's `clause_state_prologue`. */
KaiValue *kaix_clause_state_take(void *self) { KaiValue **s = (KaiValue **) KAIX_EV_FIELD(self, state); KaiValue *v = *s; *s = kai_unit(); return v; }
KaiValue *kaix_clause_state_get(void *self) {
    return *((KaiValue **) KAIX_EV_FIELD(self, state));
}

/* m7c-c / m7c-d — kaix_* wrappers around the static runtime
 * helpers in runtime.h. The LLVM IR can only see externally-
 * linkable symbols, so these thin shims expose every helper the
 * effects ABI needs (push/pop, lookup, cont init/resume,
 * default-handler clauses for the catalog builtins).
 *
 * KAI_HOT_ONLY: this whole effects/evidence/continuation/handler block
 * (down to the TRMC section) is the runtime's suspend surface — its
 * functions hold fiber-local scheduler state across calls that reach
 * swapcontext. Under work-stealing a fiber resumes on a different OS
 * thread, and clang -O2 caches the thread pointer across the switch, so
 * this code MUST be compiled by cc (the owner TU), never into the
 * inlinable hot bitcode. Gated out here; the owner TU carries it. */
#if !defined(KAI_HOT_ONLY)
KaiHandlerId kaix_fresh_handler_id(void) { return kai_fresh_handler_id(); }

void kaix_evidence_init_default_l(KaiEvidence *node, const char *eff_label, void *handler) {
    kai_evidence_init_default_l(node, eff_label, handler);
}

KaiEvidence *kaix_evidence_lookup_or_default_l(const char *eff_label, KaiEvidence *def) {
    return kai_evidence_lookup_or_default_l(eff_label, def);
}

void kaix_cancel_deliver(KaiFiber *f) { kai_cancel_deliver(f); }

void kaix_op_discard(KaiEvidence *node, KaiValue *op_r) {
    *node->discard_slot = op_r;
    kai_evidence_unwind_to(node);
    _longjmp(*node->handle_jmp, 1);
}

void kaix_evidence_pop(void) { kai_evidence_pop(); }


/* The Ev's state slot (byte 16, as kaix_clause_state_get reads it). */

void *kaix_evidence_lookup_node_l(const char *eff_label) {
    return (void *) kai_evidence_lookup_node_l(eff_label);
}

void *kaix_evidence_require(void *node_v, const char *eff_label) {
    return (void *) kai_evidence_require((KaiEvidence *) node_v, eff_label);
}

void *kaix_evidence_fill_frame_l(void *out, int64_t n, const char *const *texts, const char **labels, KaiEvidence *const *defs, int64_t unchecked) {
    return (void *) kai_evidence_fill_frame_l((KaiEvidence **) out, (int) n, texts, labels, defs, (uint64_t) unchecked);
}

const char *kaix_eff_label(const char **slot, const char *text) {
    return kai_eff_cached(slot, text);
}

void *kaix_evidence_require_reachable(void *node_v, const char *cap_name) {
    return (void *) kai_evidence_require_reachable((KaiEvidence *) node_v, cap_name);
}

/* m7c-c (LLVM per-instance dispatch) — mirror of the C emit's
 * `kai_evidence_lookup_node_by_id`. An aliased `with State[T](init)
 * as name` handler captures its `handler_id` at install time; a
 * `@name` read (`name.get()`) must resolve to *that* instance's
 * node, not the innermost State node by name. Without this the LLVM
 * backend collapsed every nested `var` cell to the top-of-stack
 * State handler, so e.g. `@top` read the value of the last-pushed
 * cell. The C backend has always resolved aliased ops by id; this
 * brings the LLVM mirror to parity. (refs #622) */
void *kaix_evidence_lookup_node_by_id(KaiHandlerId id) {
    return (void *) kai_evidence_lookup_node_by_id(id);
}

/* ---------- Ev<Eff> struct field access (KIR native walk) ----------
 *
 * Every Ev<Eff> begins with a THREE-field header — `KaiHandlerId handler_id`
 * (field 0), `void *env` (field 1), `KaiValue *state` (field 2) — then one
 * `KaiValue *(*op)(...)` fn-ptr per op, starting at field index 3 (byte
 * offset 24), in effect-declaration order. See the C-direct emit's
 * `struct EvX` typedef (e.g. `EvCancel { handler_id; env; state; raise; }`).
 * The native walk builds the Ev as an `[K x ptr]` alloca (K = 3 + nops) on
 * the handle frame and reaches the fields by field index (each slot is one
 * pointer-sized cell), so the layout knowledge lives HERE in C, never as a
 * struct-nominal type baked into the IR (opaque pointers make those
 * unnecessary, and the C-API has no struct-type builder). This mirrors the
 * `kai_jmpbuf_size` / `kaix_handle_discard_unwind` discipline (the subtle
 * layout bits stay on the C side). The op at KIR index `i` lives at field
 * `3 + i`; the `state` slot stays NULL for stateless handlers. */

/* Write the op fn-ptr at field index `idx` of an Ev blob under
 * construction (the install side stamps each clause-thunk address). */
void kaix_ev_set_op(void *ev, int64_t idx, void *fn) {
    *KAIX_EV_OP(ev, idx) = fn;
}

/* Write the `handler_id` (field 0) when constructing an Ev blob. */
void kaix_ev_set_handler_id(void *ev, KaiHandlerId hid) {
    ((KaiHandlerId *) ev)[0] = hid;
}

/* ---------- continuation-discard unwind (parity lane, refs #622) ----------
 *
 * The C backend's `handle` lowering (emit_c.kai ~4025) wraps the body
 * in `if (setjmp(_jmp)==0) { push_with_jmp(...); body; pop; } else {
 * body_result = _discard; }`, and the op-call site (emit_c.kai ~1684)
 * longjmps to that pad when a clause discards `resume` (status stays
 * UNRESUMED). The runtime carries `handle_jmp` + `discard_slot` on the
 * `KaiEvidence` node (runtime.h ~8796) and exposes
 * `kai_evidence_push_with_jmp`.
 *
 * The LLVM backend emits the `setjmp` in the handle frame directly (it
 * MUST run there — a `longjmp` into a returned frame is UB), but the
 * subtle bits — the `jmp_buf` size, the status/handle_jmp read, and the
 * store+pop+longjmp triple — live here so the emitted IR stays
 * straight-line and the one place that knows `sizeof(jmp_buf)` is the C
 * side, never an N hardcoded in IR. */

/* Size + alignment of the platform `jmp_buf`, fetched by the emitter so
 * the handle pad `alloca`s `i8, i64 %size, align 16` without baking a
 * platform-specific N into the IR. macOS arm64's `jmp_buf` is large
 * (sigjmp-capable); glibc's smaller — both fit a generous, 16-aligned
 * runtime-sized buffer. */
int64_t kai_jmpbuf_size(void) { return (int64_t) sizeof(jmp_buf); }

/* Mirror of `kai_evidence_push_with_jmp` (runtime.h) for the LLVM
 * install path: stamps the node's `handle_jmp` + `discard_slot` so the
 * op site can find the landing pad on a discard. `jmp` is the `i8*`
 * cast of the handle's `alloca`'d `jmp_buf`; `discard_slot` is the
 * `i8*` cast of the handle's `%KaiValue*` discard alloca. */
/* The native backend reserves the evidence node as `[9 x ptr]` and the
 * continuation as `[8 x i32]` (emit_native_fx.kai). */
typedef char kaix_evidence_fits_node[(sizeof(KaiEvidence) <= 11 * 8) ? 1 : -1];
typedef char kaix_cont_fits_slot[(sizeof(KaiCont) <= 8 * sizeof(int32_t)) ? 1 : -1];

void kaix_evidence_push_with_jmp_l(KaiEvidence *node, const char *eff_label,
                                   void *handler, void *jmp, void *discard_slot) {
    kai_evidence_push_with_jmp_l(node, eff_label, handler,
                                 (jmp_buf *) jmp, (KaiValue **) discard_slot);
}

/* `finally { }` — arm the node's cleanup, and run it on the normal exit.
 * Every unwind path runs it through the evidence walk instead; the node's
 * `cleanup_done` flag makes the two idempotent. */
void kaix_evidence_set_cleanup(KaiEvidence *node, void *fn, void *env) {
    kai_evidence_set_cleanup(node, (KaiValue *(*)(void *)) fn, env);
}

void kaix_evidence_run_cleanup(KaiEvidence *node) {
    kai_evidence_run_cleanup(node);
}

/* Non-tail `resume`: a clause defers its tail; the handle runs it on exit. */
KaiValue *kaix_resume_frame_push(KaiValue *clo) {
    return kai_resume_frame_push(clo);
}

KaiValue *kaix_resume_frames_run(KaiEvidence *node, KaiValue *v) {
    return kai_resume_frames_run(node, v);
}

void kaix_resume_frames_drop(KaiEvidence *node) {
    kai_resume_frames_drop(kai_current_fiber(), node);
}

/* Stack segments: a body on its own stack, suspended and resumed through a
 * one-shot continuation box. */
KaiValue *kaix_seg_start(KaiValue *body, KaiValue **k) {
    return kai_seg_start(body, k);
}

/* A handle on a segment. A return that is not a closure stands for a missing
 * return clause. */
KaiValue *kaix_seg_handle(KaiValue *body, KaiValue *ret, int32_t n, KaiValue **clauses) {
    if (!kai_is_ptr(ret) || ret->tag != KAI_CLOSURE) { kai_decref(ret); ret = NULL; }
    return kai_seg_handle(body, ret, n, clauses);
}

KaiValue *kaix_seg_request(int32_t op, int32_t n, KaiValue **args) {
    return kai_seg_request(op, n, args);
}

KaiValue *kaix_seg_resume(KaiValue *k, KaiValue *v, KaiValue **k_out) {
    return kai_seg_resume(k, v, k_out);
}

/* Op-site discard test, mirroring the C branch condition
 * `_k.status == KAI_CONT_UNRESUMED && _node_op->handle_jmp != NULL`.
 * Returns 1 when the clause discarded `resume` AND a handle pad is in
 * scope to unwind to. `node_v` is the looked-up `KaiEvidence*`; `k_v`
 * is the `KaiCont*` the dispatch passed to the clause. */
int kaix_op_discarded(void *node_v, void *k_v) {
    KaiEvidence *node = (KaiEvidence *) node_v;
    KaiCont *k = (KaiCont *) k_v;
    if (node == NULL || k == NULL) { return 0; }
    return (k->status == KAI_CONT_UNRESUMED && node->handle_jmp != NULL) ? 1 : 0;
}

/* Op-site discard unwind: deposit the discarded value, drop the evidence
 * the jump is about to invalidate, and land on the handle's pad. Only
 * called when `kaix_op_discarded` returned 1, so `handle_jmp` and
 * `discard_slot` are both live. Does not return. */
void kaix_handle_discard_unwind(void *node_v, KaiValue *op_r) {
    KaiEvidence *node = (KaiEvidence *) node_v;
    *node->discard_slot = op_r;
    kai_evidence_unwind_to(node);
    _longjmp(*node->handle_jmp, 1);
}


/* ---------- clause-capture env (native walk, clause-capture ABI) ----------
 *
 * Enclosing-scope captures of a handler clause travel through the Ev `env`
 * slot (byte 8), the C-direct backend's `EvE.env` channel. The install
 * site allocates a stack env array — one `KaiValue*` slot per cross-clause
 * capture, in `handle_captures_at` (= KHandlerDecl.env_caps) order — fills
 * it from its in-scope locals, and points `self->env` at it. Each clause
 * body indexes that array by the capture's union position (`PEnvCapture(j)`,
 * resolved once at lowering). These helpers keep the byte-8 offset + the
 * dup discipline on the C side, the same way the byte-16 state helpers do.
 *
 * The whole channel is stack-local to the install stmt-expr and sound only
 * under one-shot resume: the clauses run inside the handle's frame, which
 * does not return until the body unwinds. A multi-shot or fiber-escaping
 * resume would dangle `env`; the compile-time `check_resume_one_shot`
 * (kir_lower_fns.kai) is the structural guard that keeps that impossible. */

/* Write the env array pointer into Ev field 1 (byte 8) during install. */
void kaix_ev_set_env(void *ev, void *env) {
    *((void **) KAIX_EV_FIELD(ev, env)) = env;
}

/* Stamp one capture into the install's env array at union slot `j`. */
void kaix_env_set(void *env, int64_t j, KaiValue *v) {
    ((KaiValue **) env)[j] = v;
}

/* Clause prologue read: capture `j` from `self->env` (byte 8), borrowed.
 * Perceus dups every read of a capture, as emit_c's prologue assumes. */
KaiValue *kaix_clause_env_get(void *self, int j) {
    KaiValue **env = *((KaiValue ***) KAIX_EV_FIELD(self, env));
    return env[j];
}

/* m7c-d — non-static wrappers for the default-handler clause
 * functions defined static in runtime.h. The LLVM emit's
 * `kai_main_install_defaults` references these. Untyped i8*
 * self-args mirror the IR-level signature; the underlying
 * statics use the typed Ev<Eff> *self but the layout is the
 * same KaiHandlerId-leading prefix so the cast is safe. */
KaiValue *kaix_default_stdout_print(void *self, KaiValue *s, KaiCont *k) {
    KaiValue *_op_r = kai_default_stdout_print(self, s, k);
    kai_decref(s);
    return _op_r;
}
KaiValue *kaix_default_stderr_eprint(void *self, KaiValue *s, KaiCont *k) {
    KaiValue *_op_r = kai_default_stderr_eprint(self, s, k);
    kai_decref(s);
    return _op_r;
}
KaiValue *kaix_default_mutable_array_make(void *self, KaiValue *n, KaiValue *init, KaiCont *k) {
    KaiValue *_op_r = kai_default_mutable_array_make(self, n, init, k);
    kai_decref(n);
    kai_decref(init);
    return _op_r;
}
KaiValue *kaix_default_mutable_array_length(void *self, KaiValue *a, KaiCont *k) {
    KaiValue *_op_r = kai_default_mutable_array_length(self, a, k);
    kai_decref(a);
    return _op_r;
}
KaiValue *kaix_default_mutable_array_get(void *self, KaiValue *a, KaiValue *i, KaiCont *k) {
    KaiValue *_op_r = kai_default_mutable_array_get(self, a, i, k);
    kai_decref(a);
    kai_decref(i);
    return _op_r;
}
KaiValue *kaix_default_mutable_array_set(void *self, KaiValue *a, KaiValue *i, KaiValue *v, KaiCont *k) {
    KaiValue *_op_r = kai_default_mutable_array_set(self, a, i, v, k);
    kai_decref(a);
    kai_decref(i);
    kai_decref(v);
    return _op_r;
}
KaiValue *kaix_default_mutable_array_grow(void *self, KaiValue *a, KaiValue *n, KaiValue *init, KaiCont *k) {
    KaiValue *_op_r = kai_default_mutable_array_grow(self, a, n, init, k);
    kai_decref(a);
    kai_decref(n);
    kai_decref(init);
    return _op_r;
}
KaiValue *kaix_default_mutable_ref_make(void *self, KaiValue *init, KaiCont *k) {
    KaiValue *_op_r = kai_default_mutable_ref_make(self, init, k);
    kai_decref(init);
    return _op_r;
}
KaiValue *kaix_default_mutable_ref_get(void *self, KaiValue *r, KaiCont *k) {
    KaiValue *_op_r = kai_default_mutable_ref_get(self, r, k);
    kai_decref(r);
    return _op_r;
}
KaiValue *kaix_default_mutable_ref_set(void *self, KaiValue *r, KaiValue *v, KaiCont *k) {
    KaiValue *_op_r = kai_default_mutable_ref_set(self, r, v, k);
    kai_decref(r);
    kai_decref(v);
    return _op_r;
}
KaiValue *kaix_default_random_int_range(void *self, KaiValue *lo, KaiValue *hi, KaiCont *k) {
    KaiValue *_op_r = kai_default_random_int_range(self, lo, hi, k);
    kai_decref(lo);
    kai_decref(hi);
    return _op_r;
}

/* Clock default handler — LLVM-visible wrappers around the static
 * Clock default handlers in runtime.h. */
KaiValue *kaix_default_clock_wall_now(void *self, KaiCont *k) {
    return kai_default_clock_wall_now(self, k);
}
KaiValue *kaix_default_clock_monotonic_now(void *self, KaiCont *k) {
    return kai_default_clock_monotonic_now(self, k);
}
KaiValue *kaix_default_clock_sleep_ns(void *self, KaiValue *ns, KaiCont *k) {
    KaiValue *_op_r = kai_default_clock_sleep_ns(self, ns, k);
    kai_decref(ns);
    return _op_r;
}

/* net-tcp-v1 — LLVM-visible wrappers around the static NetTcp
 * default handlers in runtime.h. The LLVM emitter installs these
 * by name from `kai_main_install_defaults`. */
KaiValue *kaix_default_nettcp_connect(void *self, KaiValue *host, KaiValue *port, KaiCont *k) {
    KaiValue *_op_r = kai_default_nettcp_connect(self, host, port, k);
    kai_decref(host);
    kai_decref(port);
    return _op_r;
}
KaiValue *kaix_default_nettcp_listen(void *self, KaiValue *host, KaiValue *port, KaiCont *k) {
    KaiValue *_op_r = kai_default_nettcp_listen(self, host, port, k);
    kai_decref(host);
    kai_decref(port);
    return _op_r;
}
KaiValue *kaix_default_nettcp_accept(void *self, KaiValue *l, KaiCont *k) {
    KaiValue *_op_r = kai_default_nettcp_accept(self, l, k);
    kai_decref(l);
    return _op_r;
}
KaiValue *kaix_default_nettcp_send(void *self, KaiValue *c, KaiValue *data, KaiCont *k) {
    KaiValue *_op_r = kai_default_nettcp_send(self, c, data, k);
    kai_decref(c);
    kai_decref(data);
    return _op_r;
}
KaiValue *kaix_default_nettcp_recv(void *self, KaiValue *c, KaiValue *max, KaiCont *k) {
    KaiValue *_op_r = kai_default_nettcp_recv(self, c, max, k);
    kai_decref(c);
    kai_decref(max);
    return _op_r;
}
KaiValue *kaix_default_nettcp_recv_timeout(void *self, KaiValue *c, KaiValue *max, KaiValue *ns, KaiCont *k) {
    KaiValue *_op_r = kai_default_nettcp_recv_timeout(self, c, max, ns, k);
    kai_decref(c);
    kai_decref(max);
    kai_decref(ns);
    return _op_r;
}
KaiValue *kaix_default_nettcp_send_bytes(void *self, KaiValue *c, KaiValue *data, KaiCont *k) {
    KaiValue *_op_r = kai_default_nettcp_send_bytes(self, c, data, k);
    kai_decref(c);
    kai_decref(data);
    return _op_r;
}
KaiValue *kaix_default_nettcp_recv_bytes(void *self, KaiValue *c, KaiValue *max, KaiCont *k) {
    KaiValue *_op_r = kai_default_nettcp_recv_bytes(self, c, max, k);
    kai_decref(c);
    kai_decref(max);
    return _op_r;
}
KaiValue *kaix_default_nettcp_recv_bytes_timeout(void *self, KaiValue *c, KaiValue *max, KaiValue *ns, KaiCont *k) {
    KaiValue *_op_r = kai_default_nettcp_recv_bytes_timeout(self, c, max, ns, k);
    kai_decref(c);
    kai_decref(max);
    kai_decref(ns);
    return _op_r;
}
KaiValue *kaix_default_nettcp_close(void *self, KaiValue *c, KaiCont *k) {
    KaiValue *_op_r = kai_default_nettcp_close(self, c, k);
    kai_decref(c);
    return _op_r;
}

/* Issue #352 — LLVM-visible forwarder for the NetDns default handler
 * (getaddrinfo shim in runtime.h). Installed by name from
 * `kai_main_install_defaults` when `NetDns` appears in main's row. */
KaiValue *kaix_default_netdns_resolve(void *self, KaiValue *host, KaiCont *k) {
    KaiValue *_op_r = kai_default_netdns_resolve(self, host, k);
    kai_decref(host);
    return _op_r;
}

/* issue #354 — LLVM-visible wrappers around the static NetUdp
 * default handlers in runtime.h. The LLVM emitter installs these by
 * name from `kai_main_install_defaults` when `NetUdp` appears in
 * main's row. */
KaiValue *kaix_default_netudp_bind(void *self, KaiValue *host, KaiValue *port, KaiCont *k) {
    KaiValue *_op_r = kai_default_netudp_bind(self, host, port, k);
    kai_decref(host);
    kai_decref(port);
    return _op_r;
}
KaiValue *kaix_default_netudp_send(void *self, KaiValue *sock, KaiValue *dst, KaiValue *data, KaiCont *k) {
    KaiValue *_op_r = kai_default_netudp_send(self, sock, dst, data, k);
    kai_decref(sock);
    kai_decref(dst);
    kai_decref(data);
    return _op_r;
}
KaiValue *kaix_default_netudp_recv(void *self, KaiValue *sock, KaiValue *max, KaiCont *k) {
    KaiValue *_op_r = kai_default_netudp_recv(self, sock, max, k);
    kai_decref(sock);
    kai_decref(max);
    return _op_r;
}
KaiValue *kaix_default_netudp_close(void *self, KaiValue *sock, KaiCont *k) {
    KaiValue *_op_r = kai_default_netudp_close(self, sock, k);
    kai_decref(sock);
    return _op_r;
}

/* NetUnix: the fd-level ops reuse the kaix_default_nettcp_* forwarders. */
KaiValue *kaix_default_netunix_listen(void *self, KaiValue *path, KaiValue *mode, KaiCont *k) {
    KaiValue *_op_r = kai_default_netunix_listen(self, path, mode, k);
    kai_decref(path);
    kai_decref(mode);
    return _op_r;
}
KaiValue *kaix_default_netunix_connect(void *self, KaiValue *path, KaiCont *k) {
    KaiValue *_op_r = kai_default_netunix_connect(self, path, k);
    kai_decref(path);
    return _op_r;
}
KaiValue *kaix_default_netunix_peer_uid(void *self, KaiValue *c, KaiCont *k) {
    KaiValue *_op_r = kai_default_netunix_peer_uid(self, c, k);
    kai_decref(c);
    return _op_r;
}
KaiValue *kaix_default_netunix_close_listener(void *self, KaiValue *l, KaiCont *k) {
    KaiValue *_op_r = kai_default_netunix_close_listener(self, l, k);
    kai_decref(l);
    return _op_r;
}

/* Issue #141 — LLVM-visible wrappers around the static Log default
 * handlers in runtime.h. The LLVM emitter installs these by name
 * from `kai_main_install_defaults` when `Log` appears in main's
 * row. */
KaiValue *kaix_default_log_debug(void *self, KaiValue *msg, KaiCont *k) {
    KaiValue *_op_r = kai_default_log_debug(self, msg, k);
    kai_decref(msg);
    return _op_r;
}
KaiValue *kaix_default_log_info(void *self, KaiValue *msg, KaiCont *k) {
    KaiValue *_op_r = kai_default_log_info(self, msg, k);
    kai_decref(msg);
    return _op_r;
}
KaiValue *kaix_default_log_warn(void *self, KaiValue *msg, KaiCont *k) {
    KaiValue *_op_r = kai_default_log_warn(self, msg, k);
    kai_decref(msg);
    return _op_r;
}
KaiValue *kaix_default_log_error(void *self, KaiValue *msg, KaiCont *k) {
    KaiValue *_op_r = kai_default_log_error(self, msg, k);
    kai_decref(msg);
    return _op_r;
}

/* issue #140 — LLVM-visible wrappers around the static SecureRandom
 * default handlers in runtime.h. */
KaiValue *kaix_default_securerandom_int_range(void *self, KaiValue *min_v, KaiValue *max_v, KaiCont *k) {
    KaiValue *_op_r = kai_default_securerandom_int_range(self, min_v, max_v, k);
    kai_decref(min_v);
    kai_decref(max_v);
    return _op_r;
}
KaiValue *kaix_default_securerandom_bytes(void *self, KaiValue *n_v, KaiCont *k) {
    KaiValue *_op_r = kai_default_securerandom_bytes(self, n_v, k);
    kai_decref(n_v);
    return _op_r;
}

/* The entry of an `extern "C" fn` with a body, as the native adapter calls it. */
KaiValue *kaix_export_call(const char *name, KaiFn thunk, KaiValue **args, int n) {
    return kai_export_call(name, thunk, args, n);
}

/* LLVM-visible wrappers around the static Spawn default handlers in runtime.h. */
KaiValue *kaix_default_spawn_yield(void *self, KaiCont *k) {
    return kai_default_spawn_yield(self, k);
}
KaiValue *kaix_default_spawn_spawn(void *self, KaiValue *thunk, KaiCont *k) {
    KaiValue *_op_r = kai_default_spawn_spawn(self, thunk, k);
    kai_decref(thunk);
    return _op_r;
}
KaiValue *kaix_default_spawn_await(void *self, KaiValue *fib, KaiCont *k) {
    KaiValue *_op_r = kai_default_spawn_await(self, fib, k);
    kai_decref(fib);
    return _op_r;
}
KaiValue *kaix_default_spawn_select(void *self, KaiValue *fibs, KaiCont *k) {
    KaiValue *_op_r = kai_default_spawn_select(self, fibs, k);
    kai_decref(fibs);
    return _op_r;
}
KaiValue *kaix_default_spawn_cancel(void *self, KaiValue *fib, KaiCont *k) {
    KaiValue *_op_r = kai_default_spawn_cancel(self, fib, k);
    kai_decref(fib);
    return _op_r;
}
KaiValue *kaix_default_spawn_set_trap_exit(void *self, KaiValue *on, KaiCont *k) {
    KaiValue *_op_r = kai_default_spawn_set_trap_exit(self, on, k);
    kai_decref(on);
    return _op_r;
}
KaiValue *kaix_default_spawn_scope_enter(void *self, KaiCont *k) {
    return kai_default_spawn_scope_enter(self, k);
}
KaiValue *kaix_default_spawn_scope_exit(void *self, KaiCont *k) {
    return kai_default_spawn_scope_exit(self, k);
}

/* LLVM-visible wrapper around `kai_default_cancel_raise`. */
KaiValue *kaix_default_cancel_raise(void *self, KaiCont *k) {
    return kai_default_cancel_raise(self, k);
}

/* LLVM-visible wrappers around the static Link / Monitor default handlers in runtime.h. */
KaiValue *kaix_default_link_link(void *self, KaiValue *peer, KaiCont *k) {
    KaiValue *_op_r = kai_default_link_link(self, peer, k);
    kai_decref(peer);
    return _op_r;
}
KaiValue *kaix_default_monitor_monitor(void *self, KaiValue *target, KaiCont *k) {
    KaiValue *_op_r = kai_default_monitor_monitor(self, target, k);
    kai_decref(target);
    return _op_r;
}
KaiValue *kaix_default_monitor_demonitor(void *self, KaiValue *ref, KaiCont *k) {
    KaiValue *_op_r = kai_default_monitor_demonitor(self, ref, k);
    kai_decref(ref);
    return _op_r;
}

/* Parity lane B (#622) — LLVM-visible wrappers around the static
 * File / Stdin / Process / Env / Signal default handlers in runtime.h.
 * The LLVM install path used to drive off a hardcoded effect-name
 * table that omitted these effects entirely; the user-effect default
 * path (issue #558) was also absent. The install is AST-driven now
 * (emit_llvm.kai), so any effect with an all-`$extern_handler` default
 * block — these builtins included — installs its handler at main entry
 * and references the `kaix_*` forwarder below. Without the forwarder
 * the IR's `@kaix_default_*` symbol is undefined and clang rejects it
 * (the #570/#582/#587 failure mode). File/Stdin/Process were the four
 * segfaulting fixtures; Env/Signal share the same gap and are wired
 * here for completeness so the AST walk never re-opens it. */
KaiValue *kaix_default_file_read_file(void *self, KaiValue *path, KaiCont *k) {
    KaiValue *_op_r = kai_default_file_read_file(self, path, k);
    kai_decref(path);
    return _op_r;
}
KaiValue *kaix_default_file_write_file(void *self, KaiValue *path, KaiValue *contents, KaiCont *k) {
    KaiValue *_op_r = kai_default_file_write_file(self, path, contents, k);
    kai_decref(path);
    kai_decref(contents);
    return _op_r;
}
/* Issue #771 Phase 1: chunked File ops — same forwarder shape. */
KaiValue *kaix_default_file_open_read(void *self, KaiValue *path, KaiCont *k) {
    KaiValue *_op_r = kai_default_file_open_read(self, path, k);
    kai_decref(path);
    return _op_r;
}
KaiValue *kaix_default_file_read_chunk(void *self, KaiValue *h, KaiValue *max, KaiCont *k) {
    KaiValue *_op_r = kai_default_file_read_chunk(self, h, max, k);
    kai_decref(h);
    kai_decref(max);
    return _op_r;
}
KaiValue *kaix_default_file_open_write(void *self, KaiValue *path, KaiCont *k) {
    KaiValue *_op_r = kai_default_file_open_write(self, path, k);
    kai_decref(path);
    return _op_r;
}
KaiValue *kaix_default_file_write_chunk(void *self, KaiValue *h, KaiValue *data, KaiCont *k) {
    KaiValue *_op_r = kai_default_file_write_chunk(self, h, data, k);
    kai_decref(h);
    kai_decref(data);
    return _op_r;
}
KaiValue *kaix_default_file_close_file(void *self, KaiValue *h, KaiCont *k) {
    KaiValue *_op_r = kai_default_file_close_file(self, h, k);
    kai_decref(h);
    return _op_r;
}
KaiValue *kaix_default_stdin_read_line(void *self, KaiCont *k) {
    return kai_default_stdin_read_line(self, k);
}
KaiValue *kaix_default_stdout_is_tty(void *self, KaiCont *k) {
    return kai_default_stdout_is_tty(self, k);
}
KaiValue *kaix_default_stderr_is_tty(void *self, KaiCont *k) {
    return kai_default_stderr_is_tty(self, k);
}
KaiValue *kaix_default_stdin_is_tty(void *self, KaiCont *k) {
    return kai_default_stdin_is_tty(self, k);
}
KaiValue *kaix_default_stdin_read_bytes(void *self, KaiValue *n, KaiCont *k) {
    KaiValue *_op_r = kai_default_stdin_read_bytes(self, n, k);
    kai_decref(n);
    return _op_r;
}
KaiValue *kaix_default_process_start(void *self, KaiValue *cmd, KaiValue *args, KaiCont *k) {
    KaiValue *_op_r = kai_default_process_start(self, cmd, args, k);
    kai_decref(cmd);
    kai_decref(args);
    return _op_r;
}
KaiValue *kaix_default_process_wait(void *self, KaiValue *child, KaiCont *k) {
    KaiValue *_op_r = kai_default_process_wait(self, child, k);
    kai_decref(child);
    return _op_r;
}
KaiValue *kaix_default_process_kill(void *self, KaiValue *child, KaiValue *sig, KaiCont *k) {
    KaiValue *_op_r = kai_default_process_kill(self, child, sig, k);
    kai_decref(child);
    kai_decref(sig);
    return _op_r;
}
KaiValue *kaix_default_process_uid(void *self, KaiCont *k) {
    return kai_default_process_uid(self, k);
}
KaiValue *kaix_default_process_exit(void *self, KaiValue *code, KaiCont *k) {
    KaiValue *_op_r = kai_default_process_exit(self, code, k);
    kai_decref(code);
    return _op_r;
}
KaiValue *kaix_default_process_start_piped(void *self, KaiValue *cmd, KaiValue *args,
                                           KaiValue *pipe_stdin, KaiValue *pipe_stdout,
                                           KaiValue *pipe_stderr, KaiCont *k) {
    KaiValue *_op_r = kai_default_process_start_piped(self, cmd, args, pipe_stdin, pipe_stdout,
                                                      pipe_stderr, k);
    kai_decref(cmd);
    kai_decref(args);
    kai_decref(pipe_stdin);
    kai_decref(pipe_stdout);
    kai_decref(pipe_stderr);
    return _op_r;
}
KaiValue *kaix_default_process_kill_group(void *self, KaiValue *child, KaiValue *sig, KaiCont *k) {
    KaiValue *_op_r = kai_default_process_kill_group(self, child, sig, k);
    kai_decref(child);
    kai_decref(sig);
    return _op_r;
}
KaiValue *kaix_default_process_start_group(void *self, KaiValue *cmd, KaiValue *args,
                                           KaiValue *pipe_stdin, KaiValue *pipe_stdout,
                                           KaiValue *pipe_stderr, KaiCont *k) {
    KaiValue *_op_r = kai_default_process_start_group(self, cmd, args, pipe_stdin, pipe_stdout,
                                                      pipe_stderr, k);
    kai_decref(cmd);
    kai_decref(args);
    kai_decref(pipe_stdin);
    kai_decref(pipe_stdout);
    kai_decref(pipe_stderr);
    return _op_r;
}
KaiValue *kaix_default_process_write_stdin(void *self, KaiValue *child, KaiValue *data, KaiCont *k) {
    KaiValue *_op_r = kai_default_process_write_stdin(self, child, data, k);
    kai_decref(child);
    kai_decref(data);
    return _op_r;
}
KaiValue *kaix_default_process_close_stdin(void *self, KaiValue *child, KaiCont *k) {
    KaiValue *_op_r = kai_default_process_close_stdin(self, child, k);
    kai_decref(child);
    return _op_r;
}
KaiValue *kaix_default_process_read_stdout(void *self, KaiValue *child, KaiCont *k) {
    KaiValue *_op_r = kai_default_process_read_stdout(self, child, k);
    kai_decref(child);
    return _op_r;
}
KaiValue *kaix_default_process_read_stderr(void *self, KaiValue *child, KaiCont *k) {
    KaiValue *_op_r = kai_default_process_read_stderr(self, child, k);
    kai_decref(child);
    return _op_r;
}
KaiValue *kaix_default_env_args(void *self, KaiCont *k) {
    return kai_default_env_args(self, k);
}
KaiValue *kaix_default_env_get(void *self, KaiValue *name, KaiCont *k) {
    KaiValue *_op_r = kai_default_env_get(self, name, k);
    kai_decref(name);
    return _op_r;
}
KaiValue *kaix_default_env_set_var(void *self, KaiValue *name, KaiValue *value, KaiCont *k) {
    KaiValue *_op_r = kai_default_env_set_var(self, name, value, k);
    kai_decref(name);
    kai_decref(value);
    return _op_r;
}
KaiValue *kaix_default_env_unset_var(void *self, KaiValue *name, KaiCont *k) {
    KaiValue *_op_r = kai_default_env_unset_var(self, name, k);
    kai_decref(name);
    return _op_r;
}
KaiValue *kaix_default_env_vars(void *self, KaiCont *k) {
    return kai_default_env_vars(self, k);
}
KaiValue *kaix_default_signal_on(void *self, KaiValue *sig_v, KaiCont *k) {
    KaiValue *_op_r = kai_default_signal_on(self, sig_v, k);
    kai_decref(sig_v);
    return _op_r;
}
KaiValue *kaix_default_signal_off(void *self, KaiValue *sig_v, KaiCont *k) {
    KaiValue *_op_r = kai_default_signal_off(self, sig_v, k);
    kai_decref(sig_v);
    return _op_r;
}
KaiValue *kaix_default_signal_await(void *self, KaiCont *k) {
    return kai_default_signal_await(self, k);
}

/* m7c-d — install/teardown default handlers for builtins that
 * appear in main's row. The LLVM emitter generates the body of
 * these two functions per program (filling in the right
 * push/pop sequence for the row). When main has no builtin
 * effects the LLVM IR still defines them as no-ops. */
extern void kai_main_install_defaults(void);
extern void kai_main_teardown_defaults(void);

/* Test/bench runner forwarders. The native `kai test`/`bench` driver
 * (the synthetic `kai_main` the emitter builds in test/bench mode)
 * registers each test block's body fn (which returns the block's final
 * boxed value) and drives them, or calls one `kaix_bench_run_one` per
 * bench block, then ends with the matching `*_summary_exit`. The setjmp landing pad + accounting live
 * in runtime.h's `kai_test_run_one` / `kai_bench_run_one`; these are
 * the `kaix_` names the LLVM call sites reference. `*_summary_exit`
 * prints the summary and `exit()`s with its code, so the process exit
 * status matches the C-direct `int main`'s `return kai_*_summary()`
 * without the shim's `int main` needing to know the build mode. */
void kaix_test_register(const char *desc, KaiValue *(*body)(void), int line, const char *home) {
    kai_test_register(NULL, desc, body, line, home);
}
void kaix_test_drive(void) { kai_test_drive(); }
void kaix_bench_run_one(const char *desc, KaiValue *(*body)(void)) { kai_bench_run_one(desc, body); }
void kaix_test_summary_exit(void)  { exit(kai_test_summary()); }
void kaix_bench_summary_exit(void) { exit(kai_bench_summary()); }
void kaix_check_summary_exit(void) { exit(kai_check_summary()); }

/* Check runner. Must stay step-for-step with the C-direct `_kai_check_<id>`
 * (emit_c's `emit_check_fn`): the PRNG draws happen in the same order, so a
 * counterexample reports the same iteration and value on both backends.
 * The body borrows `args`; this loop owns and drops them. */
typedef KaiValue *(*KaixShrink)(KaiValue *);
typedef struct { const char *name; const char *type; } KaixCheckParam;

static KaiValue *kaix_check_arbitrary(const char *ty) {
    if (strcmp(ty, "Int") == 0)      return kai_arbitrary_int();
    if (strcmp(ty, "Bool") == 0)     return kai_arbitrary_bool();
    if (strcmp(ty, "Char") == 0)     return kai_arbitrary_char();
    if (strcmp(ty, "String") == 0)   return kai_arbitrary_string();
    if (strcmp(ty, "[Int]") == 0)    return kai_arbitrary_list_int();
    if (strcmp(ty, "[Bool]") == 0)   return kai_arbitrary_list_bool();
    if (strcmp(ty, "[Char]") == 0)   return kai_arbitrary_list_char();
    if (strcmp(ty, "[String]") == 0) return kai_arbitrary_list_string();
    const char *pre = "check v1: no generator for type ";
    const char *post = " — supported types are Int, Bool, Char, String, and lists of those";
    size_t n = strlen(pre) + strlen(ty) + strlen(post) + 1;
    char *msg = malloc(n);
    snprintf(msg, n, "%s%s%s", pre, ty, post);
    return kai_core_panic(kai_str(msg));
}

/* The shrink strategies for a param type, in the order the C oracle tries them. */
static int kaix_check_shrinkers(const char *ty, KaixShrink out[2]) {
    if (strcmp(ty, "Int") == 0)    { out[0] = kai_shrink_int;    return 1; }
    if (strcmp(ty, "Bool") == 0)   { out[0] = kai_shrink_bool;   return 1; }
    if (strcmp(ty, "Char") == 0)   { out[0] = kai_shrink_char;   return 1; }
    if (strcmp(ty, "String") == 0) { out[0] = kai_shrink_string; return 1; }
    if (strcmp(ty, "[Int]") == 0)    { out[0] = kai_shrink_list_int;    out[1] = kai_shrink_list_int_head;    return 2; }
    if (strcmp(ty, "[Bool]") == 0)   { out[0] = kai_shrink_list_bool;   out[1] = kai_shrink_list_bool_head;   return 2; }
    if (strcmp(ty, "[Char]") == 0)   { out[0] = kai_shrink_list_char;   out[1] = kai_shrink_list_char_head;   return 2; }
    if (strcmp(ty, "[String]") == 0) { out[0] = kai_shrink_list_string; out[1] = kai_shrink_list_string_head; return 2; }
    return 0;
}

static int kaix_check_holds(KaiFn body, KaiValue **args, int n) {
    KaiValue *r = body(NULL, args, n);
    int ok = kai_op_truthy(r);
    kai_decref(r);
    return ok;
}

/* One greedy shrink round: the first candidate that still fails replaces its
 * param. Returns whether any candidate stuck. */
static int kaix_check_shrink_round(KaiFn body, const KaixCheckParam *ps, KaiValue **args, int n) {
    for (int j = 0; j < n; j++) {
        KaixShrink sh[2];
        int ns = kaix_check_shrinkers(ps[j].type, sh);
        for (int k = 0; k < ns; k++) {
            KaiValue *cand = sh[k](args[j]);
            if (cand == NULL) continue;
            KaiValue *save = args[j];
            args[j] = cand;
            if (!kaix_check_holds(body, args, n)) { kai_decref(save); return 1; }
            args[j] = save;
            kai_decref(cand);
        }
    }
    return 0;
}

/* Split `spec` (`name:Type;name:Type`) in place into `ps`; returns the count. */
static int kaix_check_parse_spec(char *spec, KaixCheckParam *ps) {
    int n = 0;
    char *p = spec;
    while (*p) {
        char *end = strchr(p, ';');
        if (end) *end = '\0';
        char *colon = strchr(p, ':');
        *colon = '\0';
        ps[n].name = p;
        ps[n].type = colon + 1;
        n++;
        if (!end) break;
        p = end + 1;
    }
    return n;
}

void kaix_check_run_one(const char *desc, const char *spec, KaiFn body) {
    int cap = 1;
    for (const char *s = spec; *s; s++) if (*s == ';') cap++;
    char *buf = strdup(spec);
    KaixCheckParam *ps = calloc((size_t) cap, sizeof *ps);
    KaiValue **args = calloc((size_t) cap, sizeof *args);
    int n = kaix_check_parse_spec(buf, ps);
    kai_check_begin(desc);
    int failed_at = -1;
    for (int i = 0; i < KAI_CHECK_ITERS; i++) {
        kai_check_cx_reset();
        for (int j = 0; j < n; j++) {
            args[j] = kaix_check_arbitrary(ps[j].type);
            kai_check_record_param(ps[j].name, args[j]);
        }
        if (!kaix_check_holds(body, args, n)) { failed_at = i; break; }
        for (int j = 0; j < n; j++) kai_decref(args[j]);
    }
    if (failed_at >= 0) {
        kai_check_cx_save_orig();
        int budget = kai_check_shrink_iters_limit();
        for (int s = 0; s < budget; s++) {
            if (!kaix_check_shrink_round(body, ps, args, n)) break;
        }
        kai_check_cx_reset();
        for (int j = 0; j < n; j++) kai_check_record_param(ps[j].name, args[j]);
        kai_check_fail_shrunk(failed_at);
        for (int j = 0; j < n; j++) kai_decref(args[j]);
    } else {
        kai_check_pass(KAI_CHECK_ITERS);
    }
    free(args);
    free(ps);
    free(buf);
}

/* Option C — protocol dispatch tables. The LLVM emitter generates the
 * body of `_kai_proto_init_llvm` per program: it calls
 * `kaix_register_one_impl` once per impl and
 * `kaix_register_one_variant_head` once per variant. When the program
 * declares no protocols the IR still defines the function as a
 * no-op. */
extern void _kai_proto_init_llvm(void);

/* Variant-tag -> head-tag registration shim. The LLVM IR calls this
 * once per variant entry; we accumulate in a heap array and rebind
 * the runtime pointer + length each time. */
/* Proto-dispatch state: one instance across a separate-compilation build (the
 * merged runtime bodies must share the same variant-head + impl tables the
 * root populated at startup). External + owner-defined under sep-comp. */
#if defined(KAI_SEPARATE_COMPILATION)
extern int32_t *_kaix_v2h_heap;
extern int32_t  _kaix_v2h_capacity;
#  if defined(KAI_RUNTIME_OWNER)
int32_t *_kaix_v2h_heap     = NULL;
int32_t  _kaix_v2h_capacity = 0;
#  endif
#else
static int32_t *_kaix_v2h_heap     = NULL;
static int32_t  _kaix_v2h_capacity = 0;
#endif

void kaix_register_one_variant_head(int32_t variant_tag, int32_t head_tag) {
    if (variant_tag >= _kaix_v2h_capacity) {
        int32_t newcap = _kaix_v2h_capacity == 0 ? 32 : _kaix_v2h_capacity * 2;
        while (variant_tag >= newcap) newcap *= 2;
        _kaix_v2h_heap = (int32_t *) realloc(_kaix_v2h_heap, (size_t) newcap * sizeof(int32_t));
        for (int32_t i = _kaix_v2h_capacity; i < newcap; ++i) _kaix_v2h_heap[i] = 0;
        _kaix_v2h_capacity = newcap;
    }
    _kaix_v2h_heap[variant_tag] = head_tag;
    kai_register_variant_heads(_kaix_v2h_heap, _kaix_v2h_capacity);
}

/* issue #118 layer 3 — reusable-tag registration shim. The LLVM IR
 * calls this once per tag that the Perceus recogniser marked as a
 * reuse target; it stamps the runtime bitset so kai_variant_u stops
 * immortalising those cells (which would saturate rc and block
 * reuse-in-place). Mirrors the C backend's
 * kai_register_reusable_tags(arr, n) but one-at-a-time, matching the
 * per-entry shape of the other kaix_register_one_* shims. */
void kaix_register_one_reusable_tag(int32_t tag) {
    kai_register_reusable_tags(&tag, 1);
}

/* Impl-table registration shim. The LLVM IR calls this once per impl
 * with the resolved function pointer. Builds an in-place hashmap by
 * accumulating + reinserting on each call. Cheap because each
 * register call is O(1) amortised. */
#if defined(KAI_SEPARATE_COMPILATION)
extern KaiImplEntry *_kaix_impls_heap;
extern int32_t       _kaix_impls_capacity;
extern int32_t       _kaix_impls_count;
#  if defined(KAI_RUNTIME_OWNER)
KaiImplEntry *_kaix_impls_heap     = NULL;
int32_t       _kaix_impls_capacity = 0;
int32_t       _kaix_impls_count    = 0;
#  endif
#else
static KaiImplEntry *_kaix_impls_heap     = NULL;
static int32_t       _kaix_impls_capacity = 0;
static int32_t       _kaix_impls_count    = 0;
#endif

void kaix_register_one_impl(int32_t proto_id, int32_t op_id, int32_t head_tag, void *fn) {
    if (_kaix_impls_count >= _kaix_impls_capacity) {
        int32_t newcap = _kaix_impls_capacity == 0 ? 32 : _kaix_impls_capacity * 2;
        _kaix_impls_heap = (KaiImplEntry *) realloc(_kaix_impls_heap, (size_t) newcap * sizeof(KaiImplEntry));
        _kaix_impls_capacity = newcap;
    }
    _kaix_impls_heap[_kaix_impls_count].proto_id = proto_id;
    _kaix_impls_heap[_kaix_impls_count].op_id    = op_id;
    _kaix_impls_heap[_kaix_impls_count].head_tag = head_tag;
    _kaix_impls_heap[_kaix_impls_count].fn       = fn;
    _kaix_impls_count++;
    kai_register_impls(_kaix_impls_heap, _kaix_impls_count);
}

/* Runtime helpers exposed to LLVM IR via @kaix_* — used by the
 * runtime dispatch shim emitted for every `__proto_<op>` dispatcher. */
int32_t kaix_head_tag(KaiValue *v) {
    return kai_head_tag(v);
}

void *kaix_lookup_impl(int32_t proto_id, int32_t op_id, int32_t head_tag) {
    return kai_lookup_impl(proto_id, op_id, head_tag);
}

void kaix_panic_no_impl(const char *proto, const char *op, int32_t head) {
    fprintf(stderr, "panic: no impl of %s.%s for runtime head %d\n",
            proto, op, (int) head);
    exit(1);
}

/* Single-dispatch protocol shims, one per impl arity. The in-process
 * native backend lowers each `__proto_<op>` dispatcher to a boxed call to
 * the matching `kaix_proto_dispatch<N>`: the head tag derives from the
 * receiver `a0`, the impl resolves through the runtime table populated at
 * startup by `_kai_proto_init_llvm`, and a NULL lookup panics with the
 * SAME message the C-direct oracle emits (`emit_proto_dispatch_shim_c`).
 * `pid` / `op` arrive raw and `pname` / `opname` as C string constants the
 * native lowering emits once per dispatcher: a dispatch allocates nothing,
 * and the names are read only by the panic. The impl table keys on (proto_id, op_id, head_tag):
 * a multi-op protocol (Ord cmp/min/max) shares (proto_id, head_tag), so `op`
 * disambiguates. The cast-per-arity lives HERE, compiled and verified by the
 * C compiler, NOT reconstructed in the C-API builder: one source of truth
 * for the dispatch ABI, shared with the oracle. */
static void *kaix_proto_resolve(int64_t pid, int64_t op, const char *pname, const char *opname, KaiValue *recv) {
    int32_t head = kai_head_tag(recv);
    void *fn = kai_lookup_impl((int32_t) pid, (int32_t) op, head);
    if (fn == NULL) {
        kaix_panic_no_impl(pname, opname, head);
    }
    return fn;
}

KaiValue *kaix_proto_dispatch1(int64_t pid, int64_t op, const char *pname, const char *opname,
                               KaiValue *a0) {
    void *fn = kaix_proto_resolve(pid, op, pname, opname, a0);
    return ((KaiValue *(*)(KaiValue *)) fn)(a0);
}

KaiValue *kaix_proto_dispatch2(int64_t pid, int64_t op, const char *pname, const char *opname,
                               KaiValue *a0, KaiValue *a1) {
    void *fn = kaix_proto_resolve(pid, op, pname, opname, a0);
    return ((KaiValue *(*)(KaiValue *, KaiValue *)) fn)(a0, a1);
}

KaiValue *kaix_proto_dispatch3(int64_t pid, int64_t op, const char *pname, const char *opname,
                               KaiValue *a0, KaiValue *a1, KaiValue *a2) {
    void *fn = kaix_proto_resolve(pid, op, pname, opname, a0);
    return ((KaiValue *(*)(KaiValue *, KaiValue *, KaiValue *)) fn)(a0, a1, a2);
}

#endif /* !KAI_HOT_ONLY — end of effects/scheduler owner-only block */

/* ---------- TRMC constructor-context (issue #668, LLVM backend) ----------
 *
 * The C backend lowers a modulo-cons tail leaf with the inline
 * `kai_cctx_*` helpers (runtime.h §TRMC), carrying the `KaiCctx`
 * { res, holeptr } struct by value across its goto-loop. The LLVM
 * backend keeps the accumulator as two SSA-stable allocas in the
 * function prologue (`%_kai_acc.res` : %KaiValue*, `%_kai_acc.hole` :
 * %KaiValue**) and calls these non-inline `kaix_*` shims so the
 * `KaiCctx` struct never has to round-trip through LLVM IR by value.
 *
 * `kaix_field_addr(node, holeslot)` returns the address of the boxed
 * recursive slot inside `node` — the open hole the next loop step
 * attaches to. Mirrors `kai_field_addr_create(&kai_var_slots(node)
 * [holeslot].ptr)`.
 *
 * `kaix_cctx_apply(res, hole, child)` plugs `child` into the open hole
 * and returns the spine root. An empty cctx (hole == NULL, first
 * level) returns `child` itself. This is the terminal-leaf lowering
 * (`__kai_trmc_apply`) AND the apply half of extend; identical to
 * `kai_cctx_apply_linear`.
 *
 * `kaix_cctx_extend(res, hole, child)` plugs `child` into the old hole
 * and returns the NEW spine root. The caller then computes the new
 * hole separately via `kaix_field_addr(child, holeslot)` and stores
 * both back into the accumulator allocas. Splitting the result from
 * the new-hole keeps each shim a single C expression with no struct
 * return, which the LLVM emitter consumes as one `call` + two stores.
 */
KaiValue **kaix_field_addr(KaiValue *node, int32_t holeslot) {
    return &kai_var_slots(node)[holeslot].ptr;
}

/* Builtin-cons TRMC hole (native walk): the address of a `kai_cons`
 * cell's tail slot — the open hole the next loop step attaches to. The
 * cons cell is NOT a registered variant, so its tail lives at
 * `node->as.cons.tail`, NOT in `kai_var_slots[holeslot]` (which
 * `kaix_field_addr` indexes). Mirrors the C-direct oracle's
 * `kai_field_addr_create(&_trmc_node->as.cons.tail)` in
 * `emit_trmc_cons_step`. */
KaiValue **kaix_cons_tail_addr(KaiValue *node) {
    return &node->as.cons.tail;
}

/* native-reuse-token lane — the variant-TRMC analogue of
 * `kaix_cons_tail_addr`. An n-ary user variant (the rb-tree `Node`) plugs
 * the next spine step into a SLOT of the cell, not the cons cdr. The hole
 * lives at `kai_var_slots(node)[slot].ptr` (the separate slots[] array —
 * stable for the node's lifetime, so the address never dangles, same
 * invariant the TRMC cctx already relies on). Mirrors the C-direct oracle's
 * `kai_field_addr_create(&kai_var_slots(_trmc_node)[holeslot].ptr)`. The
 * node is built mask==0 (the LLVM backend lays every variant slot boxed),
 * so the hole is always a `.ptr` word. */
KaiValue **kaix_variant_slot_addr(KaiValue *node, int slot) {
    return &kai_var_slots(node)[slot].ptr;
}

KaiValue *kaix_cctx_apply(KaiValue *res, KaiValue **hole, KaiValue *child) {
    if (hole != NULL) { *hole = child; return res; }
    return child;
}

KaiValue *kaix_cctx_extend(KaiValue *res, KaiValue **hole, KaiValue *child) {
    return kaix_cctx_apply(res, hole, child);
}

/* Entry point: the LLVM output defines kai_main. Match what the C
   backend's emit_main_wrapper does. `main` drives kai_sched_bootstrap
   (the scheduler entry), so it belongs to the owner TU, not the hot
   bitcode — gated out under KAI_HOT_ONLY like the rest of the scheduler
   surface. Emitted only when this owner is the sole provider of the entry
   point: the C backend's program TU emits its own `main`, so its owner
   object declares KAI_PROGRAM_PROVIDES_MAIN to suppress this one. */
#if !defined(KAI_HOT_ONLY) && !defined(KAI_PROGRAM_PROVIDES_MAIN)
extern KaiValue *kai_main(void);

int main(int argc, char **argv) {
    kai_set_args(argc, argv);
    _kai_proto_init_llvm();
    kai_main_install_defaults();
    /* M:N — under KAI_THREADS>1 kai_main runs as a fiber across the
     * worker pool; at N=1 kai_sched_bootstrap is exactly kai_main().
     * Mirrors the C backend's emit_main_wrapper. */
    KaiValue *result = kai_sched_bootstrap(kai_main);
    kai_main_teardown_defaults();
    int status = kai_main_exit_status(result);
    kai_decref(result);
    kai_runtime_teardown();
    return status;
}
#endif /* !KAI_HOT_ONLY */
