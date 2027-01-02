/* Fragment of runtime.h; include runtime.h, never this file. */
/* ---------- core: arrays ---------- */

static KaiValue *kai_core_array_make(KaiValue *n, KaiValue *init) {
    int64_t len = (kai_is_int(n)) ? kai_intf(n) : 0;
    /* impl increfs `init` once per slot; consume our own input
     * refs (n and init) at the boundary. */
    KaiValue *r = kai_array_make(len, init);
    if (n) kai_decref(n);
    if (init) kai_decref(init);
    return r;
}

/* Length-0 array of any element type. `kai_array_make(0, NULL)` is
   sound only because the fill loop never runs at len 0 — NULL is
   never dereferenced. */
static KaiValue *kai_core_array_empty(void) {
    return kai_array_make(0, NULL);
}

static KaiValue *kai_core_array_length(KaiValue *a) {
    int64_t len = (kai_is_ptr(a) && a->tag == KAI_ARRAY) ? a->as.arr.len : 0;
    KaiValue *r = kai_int(len);
    if (a) kai_decref(a);
    return r;
}

/* Identity: whether both handles are the one array. */
static KaiValue *kai_core_array_same(KaiValue *a, KaiValue *b) {
    KaiValue *r = kai_bool(a == b);
    if (a) kai_decref(a);
    if (b) kai_decref(b);
    return r;
}

/* Borrow variant: read the length without consuming `a`. */
static KaiValue *kai_core_array_length_borrow(KaiValue *a) {
    int64_t len = (kai_is_ptr(a) && a->tag == KAI_ARRAY) ? a->as.arr.len : 0;
    return kai_int(len);
}

/* An out-of-range index on a call that consumes its container (and the
 * value it writes): the trap's unwind skips the call's own release, so
 * the trap pays it first. */
static void kai_index_check_owned(int64_t len, int64_t i, KaiValue *c, KaiValue *x) {
    if (i >= 0 && i < len) return;
    char buf[96];
    snprintf(buf, sizeof(buf), "index %lld out of range (len=%lld)",
             (long long) i, (long long) len);
    kai_decref(c);
    if (x) kai_decref(x);
    kai_trap_abort(buf);
}

static KaiValue *kai_core_array_get(KaiValue *a, KaiValue *i) {
    int64_t idx = (kai_is_int(i)) ? kai_intf(i) : 0;
    if (kai_is_ptr(a) && a->tag == KAI_ARRAY) kai_index_check_owned(a->as.arr.len, idx, a, NULL);
    KaiValue *r = kai_array_get_impl(a, idx);
    if (a) kai_decref(a);
    if (i) kai_decref(i);
    return r;
}

/* Borrow variant: the container is BORROWED, not consumed —
   the caller kept its ref (Perceus stripped the dup), so we must NOT decref
   `a`. The element still leaves the array with +1 (it escapes to the
   caller). `i` is a tagged Int and is not rc-touched. */
static KaiValue *kai_core_array_get_borrow(KaiValue *a, KaiValue *i) {
    int64_t idx = (kai_is_int(i)) ? kai_intf(i) : 0;
    return kai_array_get_impl(a, idx);
}

/* The element leaves with the slot's own reference and the slot holds
 * unit until the write the compiler pairs this read with. */
static KaiValue *kai_core_array_take(KaiValue *a, KaiValue *i) {
    int64_t idx = kai_intf(i);
    if (a->sub) kai_array_box(a);
    KaiValue *r = a->as.arr.items[idx];
    a->as.arr.items[idx] = kai_unit();
    kai_decref(a);
    kai_decref(i);
    return r;
}

static KaiValue *kai_core_array_set(KaiValue *a, KaiValue *i, KaiValue *v) {
    int64_t idx = (kai_is_int(i)) ? kai_intf(i) : 0;
    if (kai_is_ptr(a) && a->tag == KAI_ARRAY) kai_index_check_owned(a->as.arr.len, idx, a, v);
    /* impl returns kai_incref(a) — a fresh ref the caller owns.
     * Our input `a` ref is therefore redundant under the callee-
     * consumes convention; decref it so the array's refcount only
     * reflects (1) the slot self-ref + (2) the caller's returned
     * ref, never the borrowed entry. */
    KaiValue *r = kai_array_set_impl(a, idx, kai_incref(v));
    if (a) kai_decref(a);
    if (i) kai_decref(i);
    if (v) kai_decref(v);
    return r;
}

/* The raw paths of an `Array[Real]`. They accept either representation:
 * an array built by code generic in its element holds boxes. `owned` says
 * the read consumes `a`; the release itself is the caller's. */
static inline __attribute__((always_inline)) double kai_array_get_f64(KaiValue *a, int64_t i,
                                                                     int owned) {
    if (__builtin_expect(!kai_is_ptr(a) || a->tag != KAI_ARRAY ||
                         (uint64_t) i >= (uint64_t) a->as.arr.len, 0)) {
        if (owned && kai_is_ptr(a) && a->tag == KAI_ARRAY)
            kai_index_check_owned(a->as.arr.len, i, a, NULL);
        KaiValue *r = kai_array_get_impl(a, i);  /* traps */
        return r->as.r;
    }
    if (__builtin_expect(a->sub != 0, 1)) return ((double *) a->as.arr.items)[i];
    return a->as.arr.items[i]->as.r;
}

/* `array_set(a, i, x)` of a raw Real; consumes `a` and returns it. */
static inline __attribute__((always_inline)) KaiValue *kai_array_set_f64(KaiValue *a, int64_t i,
                                                                         double x) {
    if (__builtin_expect(kai_is_ptr(a) && a->tag == KAI_ARRAY && a->sub != 0 &&
                         (uint64_t) i < (uint64_t) a->as.arr.len, 1)) {
        ((double *) a->as.arr.items)[i] = x;
        return a;
    }
    return kai_core_array_set(a, kai_int(i), kai_real(x));
}

static KaiValue *kai_core_array_grow(KaiValue *a, KaiValue *n, KaiValue *init) {
    int64_t new_len = (kai_is_int(n)) ? kai_intf(n) : 0;
    /* impl returns kai_incref(a) — caller owns the new ref. The
     * input `a` ref is consumed under the callee-consumes
     * convention. */
    KaiValue *r = kai_array_grow_impl(a, new_len, init);
    if (a) kai_decref(a);
    if (n) kai_decref(n);
    if (init) kai_decref(init);
    return r;
}

/* ---------- core: Vec (pure value vector) ----------
 *
 * Callee-consumes at the boundary, like every core fn. The impls
 * for set/push take the vec ref itself as the ownership transfer:
 * a last-use caller arrives with rc == 1 (in-place is unobservable),
 * a caller that kept the vec arrives with rc > 1 (copy-on-write). */

static KaiValue *kai_core_vec_make(KaiValue *n, KaiValue *init) {
    int64_t len = (kai_is_int(n)) ? kai_intf(n) : 0;
    KaiValue *r = kai_vec_make(len, init);
    if (n) kai_decref(n);
    if (init) kai_decref(init);
    return r;
}

static KaiValue *kai_core_vec_empty(void) {
    return kai_vec_empty();
}

static KaiValue *kai_core_vec_length(KaiValue *v) {
    int64_t len = (v && kai_is_ptr(v) && v->tag == KAI_VEC) ? v->as.vec.len : 0;
    KaiValue *r = kai_int(len);
    if (v) kai_decref(v);
    return r;
}

static KaiValue *kai_core_vec_get(KaiValue *v, KaiValue *i) {
    int64_t idx = (kai_is_int(i)) ? kai_intf(i) : 0;
    if (kai_is_ptr(v) && v->tag == KAI_VEC) kai_index_check_owned(v->as.vec.len, idx, v, NULL);
    KaiValue *r = kai_vec_get_impl(v, idx);
    if (v) kai_decref(v);
    if (i) kai_decref(i);
    return r;
}

static KaiValue *kai_core_vec_set(KaiValue *v, KaiValue *i, KaiValue *x) {
    int64_t idx = (kai_is_int(i)) ? kai_intf(i) : 0;
    if (kai_is_ptr(v) && v->tag == KAI_VEC) kai_index_check_owned(v->as.vec.len, idx, v, x);
    if (i) kai_decref(i);
    return kai_vec_set_impl(v, idx, x);   /* consumes v and x */
}

static KaiValue *kai_core_vec_push(KaiValue *v, KaiValue *x) {
    return kai_vec_push_impl(v, x);       /* consumes v and x */
}

/* Borrow variants (the array_get_borrow move): the container is
 * BORROWED — the caller kept its ref (Perceus stripped the dup), so
 * no decref here. `i` is a tagged Int and is not rc-touched. */
static KaiValue *kai_core_vec_length_borrow(KaiValue *v) {
    int64_t len = (v && kai_is_ptr(v) && v->tag == KAI_VEC) ? v->as.vec.len : 0;
    return kai_int(len);
}

static KaiValue *kai_core_vec_get_borrow(KaiValue *v, KaiValue *i) {
    int64_t idx = (kai_is_int(i)) ? kai_intf(i) : 0;
    return kai_vec_get_impl(v, idx);
}

static KaiValue *kai_core_vec_slice(KaiValue *v, KaiValue *start, KaiValue *n) {
    int64_t s = (kai_is_int(start)) ? kai_intf(start) : 0;
    int64_t sl = (kai_is_int(n)) ? kai_intf(n) : 0;
    if (start) kai_decref(start);
    if (n) kai_decref(n);
    return kai_vec_slice_impl(v, s, sl);      /* consumes v */
}

static KaiValue *kai_core_vec_tail_from(KaiValue *v, KaiValue *start) {
    int64_t s = (kai_is_int(start)) ? kai_intf(start) : 0;
    if (start) kai_decref(start);
    return kai_vec_tail_from_impl(v, s);      /* consumes v */
}

static KaiValue *kai_core_vec_reserve(KaiValue *n) {
    int64_t cap = (kai_is_int(n)) ? kai_intf(n) : 0;
    if (n) kai_decref(n);
    return kai_vec_reserve_impl(cap);
}

static KaiValue *kai_core_vec_from_list(KaiValue *xs) {
    return kai_vec_from_list_impl(xs);        /* consumes xs */
}

/* ---------- core: refs ----------
 *
 * `Ref[T]` is a single-cell mutable reference in the `Mutable`
 * effect (docs/effects-stdlib.md §Mutable). Surface ops:
 *   ref_make[T](init: T)        : Ref[T]
 *   ref_get[T](r: Ref[T])       : T
 *   ref_set[T](r: Ref[T], v: T) : Unit
 *
 * Runtime layout: a Ref is a KAI_REF — a single mutable cell with its
 * own tag (one `KaiValue *cell` field). Distinct from KAI_ARRAY: no
 * length, no capacity, no indexing — the "a Ref is exactly one slot"
 * invariant lives in the representation, not just the surface type.
 * RC: a Ref owns one strong reference to its cell. All three ops obey
 * the callee-consumes convention. */
static KaiValue *kai_ref_new(KaiValue *init) {
    KaiValue *r = kai_alloc(KAI_REF);
    r->as.ref.cell = init;
    return r;
}

/* The cell a `var` lowers to; its thread-border copy is KAI_REF_VAR_FOREIGN
 * and aborts on first access. */
static KaiValue *kai_core_ref_make(KaiValue *init) {
    KaiValue *r = kai_ref_new(init);
    r->variant_tag = KAI_REF_VAR;
    return r;
}

static KAI_RC_NOINLINE void kai_ref_foreign_abort(void) {
    kai_eprintf("kai: capability not reachable in this fiber: a captured var\n");
    kai_exit(1);
}

static KaiValue *kai_core_ref_get(KaiValue *r) {
    /* Hand back a fresh strong reference to the cell; consume `r`. */
    if (r && r->variant_tag == KAI_REF_VAR_FOREIGN) kai_ref_foreign_abort();
    KaiValue *v = r ? kai_incref(r->as.ref.cell) : NULL;
    if (r) kai_decref(r);
    return v;
}

/* The value leaves with the cell's own reference; the cell holds unit
 * until the store the compiler pairs this read with. */
static KaiValue *kai_core_ref_take(KaiValue *r) {
    if (r->variant_tag == KAI_REF_VAR_FOREIGN) kai_ref_foreign_abort();
    KaiValue *v = r->as.ref.cell;
    r->as.ref.cell = kai_unit();
    kai_decref(r);
    return v;
}

static KaiValue *kai_core_ref_set(KaiValue *r, KaiValue *v) {
    /* Drop the old contents, steal `v` into the cell; consume `r`.
     * Surface contract is Unit-typed. No bounds check, no index. */
    if (r) {
        if (r->variant_tag == KAI_REF_VAR_FOREIGN) kai_ref_foreign_abort();
        kai_decref(r->as.ref.cell);
        r->as.ref.cell = v;       /* steals v */
        kai_decref(r);
    } else if (v) {
        kai_decref(v);
    }
    return kai_unit();
}

static KaiValue *kai_core_ref_store(KaiValue *r, KaiValue *v) {
    return kai_core_ref_set(r, v);
}

/* ---------- core: lists ---------- */

KAI_RT_SHARED KaiValue *kai_core_list_length(KaiValue *xs) {
    KaiValue *r = kai_int(kai_list_len(xs));
    if (xs) kai_decref(xs);
    return r;
}

/* Borrows `xs` (does NOT decref it); the public wrapper decrefs
 * `xs`/`ys` after the chain is built. Iterative forward build through
 * a tail slot: one pass, one cell per element, no recursion (a deep
 * spine must not consume C stack) — and the cursor makes a range
 * prefix work without materialising `xs` itself. */
static KaiValue *kai_list_append_borrow(KaiValue *xs, KaiValue *ys) {
    KaiValue *head = NULL;
    KaiValue **slot = &head;
    KaiSeqIt it;
    kai_seq_it_init(&it, xs);
    for (KaiValue *x = kai_seq_it_next(&it); x; x = kai_seq_it_next(&it)) {
        KaiValue *cell = kai_cons(x, NULL);
        *slot = cell;
        slot = &cell->as.cons.tail;
    }
    *slot = kai_incref(ys);
    return head;
}

KAI_RT_SHARED KaiValue *kai_core_list_append(KaiValue *xs, KaiValue *ys) {
    KaiValue *r = kai_list_append_borrow(xs, ys);
    if (xs) kai_decref(xs);
    if (ys) kai_decref(ys);
    return r;
}

KAI_RT_SHARED KaiValue *kai_core_list_reverse(KaiValue *xs) {
    /* A pure range reverses in O(1): same elements walked from the
     * last actually-generated one back to `from` with the step
     * negated. */
    if (kai_is_ptr(xs) && xs->tag == KAI_RANGE) {
        KaiValue *r = kai_range_is_empty(xs)
            ? kai_nil()
            : kai_range_new(kai_range_last(xs), xs->as.range.from,
                            (int64_t) (0 - (uint64_t) xs->as.range.step));
        kai_decref(xs);
        return r;
    }
    /* A cell nothing else holds is relinked instead of copied. */
    KaiValue *acc = kai_nil();
    KaiValue *node = kai_seq_norm(xs);
    while (kai_is_ptr(node) && node->tag == KAI_CONS) {
        KaiValue *next;
        if (kai_check_unique(node)) {
            next = node->as.cons.tail;
            node->as.cons.tail = acc;
            acc = node;
        } else {
            next = kai_incref(node->as.cons.tail);
            acc = kai_cons(kai_incref(node->as.cons.head), acc);
            kai_decref(node);
        }
        node = kai_seq_norm(next);
    }
    if (node) kai_decref(node);
    return acc;
}

/* ---------- core: list builders and cursors ----------
 *
 * What the compiler writes in place of `xs ++ [x]` and `list.nth` inside a
 * loop. A builder keeps the elements appended since the list was last read,
 * newest first, in a one-slot array. A cursor remembers where the last
 * indexed read of one list ended. */

/* `front` followed by `rev` read back to front; consumes both. */
KAI_RT_SHARED KaiValue *kai_core_list_append_reversed(KaiValue *front, KaiValue *rev) {
    rev = kai_seq_norm(rev);
    if (kai_is_ptr(rev) && rev->tag == KAI_NIL) return front;
    KaiValue *back = kai_core_list_reverse(rev);
    if (kai_is_ptr(front) && front->tag == KAI_NIL) {
        kai_decref(front);
        return back;
    }
    KaiValue *r = kai_list_append_borrow(front, back);
    if (front) kai_decref(front);
    kai_decref(back);
    return r;
}

KAI_RT_SHARED KaiValue *kai_core_list_builder(void) {
    return kai_array_make(1, kai_nil());
}

/* Moves the slot's reference into the new cell. */
static inline void kai_list_builder_cons(KaiValue *b, KaiValue *x) {
    b->as.arr.items[0] = kai_cons(x, b->as.arr.items[0]);
}

KAI_RT_SHARED KaiValue *kai_core_list_builder_push(KaiValue *b, KaiValue *x) {
    kai_list_builder_cons(b, x);
    kai_decref(b);
    return kai_unit();
}

KAI_RT_SHARED KaiValue *kai_core_list_builder_extend(KaiValue *b, KaiValue *ys) {
    KaiSeqIt it;
    kai_seq_it_init(&it, ys);
    for (KaiValue *x = kai_seq_it_next(&it); x; x = kai_seq_it_next(&it))
        kai_list_builder_cons(b, x);
    if (ys) kai_decref(ys);
    kai_decref(b);
    return kai_unit();
}

KAI_RT_SHARED KaiValue *kai_core_list_builder_flush(KaiValue *b, KaiValue *front) {
    KaiValue *rev = b->as.arr.items[0];
    b->as.arr.items[0] = kai_nil();
    kai_decref(b);
    return kai_core_list_append_reversed(front, rev);
}

KAI_RT_SHARED KaiValue *kai_core_list_builder_clear(KaiValue *b) {
    kai_decref(b->as.arr.items[0]);
    b->as.arr.items[0] = kai_nil();
    kai_decref(b);
    return kai_unit();
}

/* Cursor slots. */
enum {
    KAI_CUR_LIST,   /* the list read */
    KAI_CUR_NODE,   /* the cell at KAI_CUR_POS */
    KAI_CUR_POS,
    KAI_CUR_BACK,   /* cells walked again after reading behind the cursor */
    KAI_CUR_TABLE,  /* every element, once reading behind has cost enough */
    KAI_CUR_LEN,    /* -1 until asked for */
    KAI_CUR_SLOTS
};

static inline void kai_cursor_set(KaiValue *c, int slot, KaiValue *v) {
    KaiValue *old = c->as.arr.items[slot];
    c->as.arr.items[slot] = v;
    kai_decref(old);
}

KAI_RT_SHARED KaiValue *kai_core_list_cursor(KaiValue *xs) {
    KaiValue *c = kai_array_make(KAI_CUR_SLOTS, kai_nil());
    kai_cursor_set(c, KAI_CUR_NODE, kai_incref(xs));
    kai_cursor_set(c, KAI_CUR_LIST, xs);
    kai_cursor_set(c, KAI_CUR_POS, kai_int(0));
    kai_cursor_set(c, KAI_CUR_BACK, kai_int(0));
    kai_cursor_set(c, KAI_CUR_LEN, kai_int(-1));
    return c;
}

static KaiValue *kai_cursor_table(KaiValue *c) {
    KaiValue *xs = c->as.arr.items[KAI_CUR_LIST];
    int64_t len = kai_list_len(xs);
    KaiValue *t = kai_array_make(len, kai_nil());
    KaiSeqIt it;
    kai_seq_it_init(&it, xs);
    for (int64_t i = 0; i < len; i++) t->as.arr.items[i] = kai_seq_it_next(&it);
    kai_cursor_set(c, KAI_CUR_TABLE, t);
    return t;
}

/* The element at `i` of the cursor's list, borrowed or owned owned; NULL past the end. */
static KaiValue *kai_cursor_at(KaiValue *c, int64_t i) {
    KaiValue *table = c->as.arr.items[KAI_CUR_TABLE];
    if (table->tag == KAI_ARRAY)
        return i < table->as.arr.len ? kai_incref(table->as.arr.items[i]) : NULL;
    KaiValue *node = c->as.arr.items[KAI_CUR_NODE];
    int64_t pos = kai_intf(c->as.arr.items[KAI_CUR_POS]);
    if (i < pos) {
        int64_t back = kai_intf(c->as.arr.items[KAI_CUR_BACK]) + i;
        if (back > 64 + 4 * pos) {
            kai_cursor_table(c);
            return kai_cursor_at(c, i);
        }
        kai_cursor_set(c, KAI_CUR_BACK, kai_int(back));
        node = c->as.arr.items[KAI_CUR_LIST];
        pos = 0;
    }
    while (kai_is_ptr(node) && node->tag == KAI_CONS && pos < i) {
        node = node->as.cons.tail;
        pos++;
    }
    KaiValue *found = NULL;
    if (kai_is_ptr(node) && node->tag == KAI_CONS) {
        found = kai_incref(node->as.cons.head);
    } else if (kai_is_ptr(node) && node->tag == KAI_RANGE) {
        if (!kai_range_is_empty(node) && i - pos < kai_range_len(node))
            found = kai_int((int64_t) ((uint64_t) node->as.range.from
                                       + (uint64_t) (i - pos) * (uint64_t) node->as.range.step));
    }
    kai_cursor_set(c, KAI_CUR_NODE, kai_incref(node));
    kai_cursor_set(c, KAI_CUR_POS, kai_int(pos));
    return found;
}

/* `list.nth` through a cursor: consumes `c` and `i`. */
KAI_RT_SHARED KaiValue *kai_core_list_cursor_nth(KaiValue *c, KaiValue *i) {
    int64_t at = kai_intf(i);
    kai_decref(i);
    KaiValue *x = at < 0 ? NULL : kai_cursor_at(c, at);
    kai_decref(c);
    return x ? kai_variant_u(KAI_CTOR_SOME, 1, (KaiVarSlot[]){{.ptr = x}})
             : kai_nullary(KAI_CTOR_NONE);
}

KAI_RT_SHARED KaiValue *kai_core_list_cursor_length(KaiValue *c) {
    int64_t len = kai_intf(c->as.arr.items[KAI_CUR_LEN]);
    if (len < 0) {
        len = kai_list_len(c->as.arr.items[KAI_CUR_LIST]);
        kai_cursor_set(c, KAI_CUR_LEN, kai_int(len));
    }
    kai_decref(c);
    return kai_int(len);
}

/* ---------- core: higher order ---------- */

/* The callback consumes its element arguments and borrows `f`. It may exit
 * non-locally, past this frame: what the frame owns across it sits in `held`,
 * registered on the unwind stack once per call. A slot whose reference has
 * moved on holds NULL. */
static inline KaiFiber *kai_unw_push(KaiValue **base, intptr_t n);
static inline KaiFiber *kai_unw_push_call(KaiUnwCall *c);
static void kai_unw_free_buf(void *arg);
static inline void kai_unw_pop(KaiFiber *f);

/* ---------- Seq: the lazy cell ---------- */

static KaiValue *kai_seq_defer(KaiValue *thunk) {
    KaiValue *s = kai_alloc(KAI_SEQ);
    s->as.seq.slot = thunk;
    return s;
}

/* An exit past a running cell: the cell holds its thunk again, and the
 * reference of the frame that was evaluating it goes. */
static void kai_seq_abandon(KaiValue *s) {
    s->variant_tag = s->variant_tag == KAI_SEQ_FILTERING ? KAI_SEQ_FILTER : KAI_SEQ_THUNK;
    kai_decref(s);
}

/* The step of an evaluated cell; consumes `s`. */
static inline KaiValue *kai_seq_take(KaiValue *s) {
    KaiValue *step = s->as.seq.slot;
    if (kai_check_unique(s)) s->as.seq.slot = NULL;
    else kai_incref(step);
    kai_decref(s);
    return step;
}

KAI_SCHED_FN KaiValue *kai_seq_apply_far(KaiValue *thunk);

/* A stage reads the one before it from inside its own read, so a chain of
 * stages nests one activation each: past the middle of the running stack a
 * read carries on over a fresh segment. The half kept free is what a trap
 * raised inside the chain unwinds on. Depth is counted from the entry frame
 * of the running stack; the main fiber records none and is never deep. */
static inline int kai_seq_deep(KaiFiber *f) {
    uintptr_t entry = f->unwind_frame;
    return entry != 0 && (size_t) (entry - (uintptr_t) __builtin_frame_address(0)) > f->stack_size / 2;
}

/* Apply a cell's thunk. */
static inline KaiValue *kai_seq_apply(KaiFiber *f, KaiValue *thunk) {
    if (kai_seq_deep(f)) return kai_seq_apply_far(thunk);
    return kai_apply_borrow(thunk, 0, NULL);
}

/* Run the thunk of `s`. An unshared cell has no other reader, so it is
 * freed before the thunk runs and the step is never written. A shared one
 * is marked while it runs and then holds the step in place of the thunk;
 * the thunk is released only after, since dropping it can run a `finally`
 * that reads the cell. */
__attribute__((noinline))
static KaiValue *kai_seq_run(KaiValue *s) {
    if (s->variant_tag == KAI_SEQ_RUNNING) {
        kai_decref(s);
        return kai_core_panic(kai_str("sequence depends on itself"));
    }
    KaiValue *thunk = s->as.seq.slot;
    if (kai_check_unique(s)) {
        s->as.seq.slot = NULL;
        kai_decref(s);
        KaiValue *held[1] = { thunk };
        KaiFiber *uf = kai_unw_push(held, 1);
        KaiValue *step = kai_seq_apply(uf, thunk);
        kai_unw_pop(uf);
        kai_decref(thunk);
        return step;
    }
    s->variant_tag = KAI_SEQ_RUNNING;
    KaiFiber *uf = kai_unw_push((KaiValue **) s, KAI_UNW_SEQ);
    KaiValue *step = kai_seq_apply(uf, thunk);
    kai_unw_pop(uf);
    s->as.seq.slot = step;
    s->variant_tag = KAI_SEQ_DONE;
    kai_decref(thunk);
    return kai_seq_take(s);
}

static KaiValue *kai_seq_filter_run(KaiValue *c);

/* Read a cell: its step, computed at most once; consumes `s`. */
static KaiValue *kai_seq_force(KaiValue *s) {
    if (s->variant_tag == KAI_SEQ_DONE) return kai_seq_take(s);
    if (s->variant_tag >= KAI_SEQ_FILTER) return kai_seq_filter_run(s);
    return kai_seq_run(s);
}

/* A filter stage: the cell holds its source and its predicate where
 * another holds a thunk. Consumes both. */
static KaiValue *kai_seq_filter(KaiValue *s, KaiValue *p) {
    KaiValue *c = kai_alloc(KAI_SEQ);
    c->as.seq.slot = s;
    c->as.seq.pred = p;
    c->variant_tag = KAI_SEQ_FILTER;
    return c;
}

/* The predicates of a filter stage: one closure, or an array of them in
 * the order they apply once stages have merged. */
static inline int64_t kai_seq_preds_n(KaiValue *ps) {
    return ps->tag == KAI_ARRAY ? ps->as.arr.len : 1;
}

static inline KaiValue **kai_seq_preds_at(KaiValue **ps) {
    return (*ps)->tag == KAI_ARRAY ? (*ps)->as.arr.items : ps;
}

/* `first` then `then` as one list with room for `want`; consumes both. */
static KaiValue *kai_seq_preds_join(KaiValue *first, KaiValue *then, int64_t want) {
    int64_t nf = kai_seq_preds_n(first), nt = kai_seq_preds_n(then);
    int64_t room = (nf + nt) * 2 > want ? (nf + nt) * 2 : want;
    KaiValue *out = first;
    if (first->tag != KAI_ARRAY || !kai_check_unique(first)) {
        out = kai_alloc(KAI_ARRAY);
        out->as.arr.cap = room;
        out->as.arr.items = (KaiValue **) kai_heap_malloc((size_t) room * sizeof(KaiValue *));
        KaiValue **from = kai_seq_preds_at(&first);
        for (int64_t i = 0; i < nf; i++) out->as.arr.items[i] = kai_incref(from[i]);
        out->as.arr.len = nf;
        kai_decref(first);
    } else if (nf + nt > out->as.arr.cap) {
        out->as.arr.items = (KaiValue **) kai_heap_realloc(out->as.arr.items,
            (size_t) out->as.arr.cap * sizeof(KaiValue *), (size_t) room * sizeof(KaiValue *));
        out->as.arr.cap = room;
    }
    KaiValue **from = kai_seq_preds_at(&then);
    for (int64_t i = 0; i < nt; i++) out->as.arr.items[nf + i] = kai_incref(from[i]);
    out->as.arr.len = nf + nt;
    kai_decref(then);
    return out;
}

/* The filter stages under `own` that nobody else reads become part of
 * it: `own` takes the source of the lowest and applies their predicates
 * first, lowest first. A chain of stages is then one stage, read in a
 * loop instead of one frame per stage. The chain is walked down with its
 * links reversed and back up along them, so its length costs no stack. */
static KaiValue *kai_seq_filter_absorb(KaiValue *own, KaiValue *s) {
    KaiValue *below = NULL;
    int64_t n = kai_seq_preds_n(own->as.seq.pred);
    while (s->variant_tag == KAI_SEQ_FILTER && s->as.seq.slot != NULL && kai_check_unique(s)) {
        KaiValue *next = s->as.seq.slot;
        n += kai_seq_preds_n(s->as.seq.pred);
        s->as.seq.slot = below;
        below = s;
        s = next;
    }
    KaiValue *preds = NULL;
    while (below != NULL) {
        KaiValue *up = below->as.seq.slot;
        preds = preds == NULL ? below->as.seq.pred : kai_seq_preds_join(preds, below->as.seq.pred, n);
        below->as.seq.slot = NULL;
        below->as.seq.pred = NULL;
        kai_decref(below);
        below = up;
    }
    if (preds != NULL) own->as.seq.pred = kai_seq_preds_join(preds, own->as.seq.pred, n);
    return s;
}

/* The body of a read moved to a fresh segment: the cell leaves the
 * closure, so the read holds its only reference when the caller did. */
static KaiValue *kai_seq_force_held(KaiValue *self, KaiValue **args, int n) {
    (void) args; (void) n;
    KaiValue *s = self->as.clo.captures[0];
    self->as.clo.captures[0] = NULL;
    return kai_seq_force(s);
}

/* Read `s` on a fresh segment; consumes `s`. `*slot`, a slot of the
 * caller's unwind entry, holds the read's closure meanwhile. */
__attribute__((noinline))
static KaiValue *kai_seq_force_far(KaiValue *s, KaiValue **slot) {
    KaiValue *body = kai_closure(kai_seq_force_held, 0, 1, &s);
    kai_decref(s);
    *slot = body;
    KaiValue *step = kai_seq_apply_far(body);
    *slot = NULL;
    kai_decref(body);
    return step;
}

/* The body of a deep call moved to a fresh segment: the callee and its
 * arguments leave the closure, so the call holds their only references. */
static KaiValue *kai_deep_apply_held(KaiValue *self, KaiValue **args, int n) {
    (void) args; (void) n;
    int argc = self->as.clo.n_captures - 1;
    KaiValue *f = self->as.clo.captures[0];
    KaiValue *argv[2] = { NULL, NULL };
    for (int i = 0; i < argc; ++i) {
        argv[i] = self->as.clo.captures[i + 1];
        self->as.clo.captures[i + 1] = NULL;
    }
    self->as.clo.captures[0] = NULL;
    KaiValue *r = kai_apply_borrow(f, argc, argv);
    kai_decref(f);
    return r;
}

/* Apply `f` to `argc` (1 or 2) owned arguments, on a fresh segment once
 * the running stack is past half used; consumes `f`. A callee that
 * suspends aborts, as a lazy cell's thunk does. */
__attribute__((noinline))
static KaiValue *kai_deep_apply_far(KaiValue *f, int argc, KaiValue **argv, KaiValue **held) {
    KaiValue *caps[3] = { f, argv[0], argc > 1 ? argv[1] : NULL };
    KaiValue *body = kai_closure(kai_deep_apply_held, 0, argc + 1, caps);
    kai_decref(f);
    for (int i = 0; i < argc; ++i) kai_decref(argv[i]);
    held[0] = NULL;
    held[1] = body;
    KaiValue *r = kai_seq_apply_far(body);
    held[1] = NULL;
    kai_decref(body);
    return r;
}

static KaiValue *kai_deep_apply(KaiValue *f, int argc, KaiValue **argv) {
    KaiValue *held[2] = { f, NULL };
    KaiFiber *uf = kai_unw_push(held, 2);
    KaiValue *r;
    if (kai_seq_deep(uf)) {
        r = kai_deep_apply_far(f, argc, argv, held);
        kai_unw_pop(uf);
    } else {
        r = kai_apply_borrow(f, argc, argv);
        kai_unw_pop(uf);
        kai_decref(f);
    }
    return r;
}

/* `__deep_apply1(x, f)` / `__deep_apply2(x, p, f)`: `f(x)` / `f(x, p)`,
 * continued over a fresh stack segment when the running one is past half
 * used, so a recursion through `f` is bounded by memory, not by the stack. */
static KaiValue *kai_core___deep_apply1(KaiValue *x, KaiValue *f) {
    KaiValue *argv[1] = { x };
    return kai_deep_apply(f, 1, argv);
}

static KaiValue *kai_core___deep_apply2(KaiValue *x, KaiValue *p, KaiValue *f) {
    KaiValue *argv[2] = { x, p };
    return kai_deep_apply(f, 2, argv);
}

/* The first step of `s` whose head satisfies every predicate, with the
 * rest filtered in turn; consumes `s`, borrows the predicates. `own` is
 * the stage being read when the reader holds its only reference: it
 * becomes the stage over the rest, and an unshared step is rewritten in
 * place, so a read then allocates nothing. */
static KaiValue *kai_seq_filter_step(KaiValue *s, KaiValue **preds, KaiValue *own) {
    KaiValue *held[2] = { own, NULL };
    KaiFiber *uf = kai_unw_push(held, 2);
    for (;;) {
        if (own != NULL) s = kai_seq_filter_absorb(own, s);
        KaiValue *step = kai_seq_deep(uf) ? kai_seq_force_far(s, &held[1]) : kai_seq_force(s);
        if (kai_var_n(step) == 0) {
            kai_unw_pop(uf);
            if (own != NULL) kai_decref(own);
            return step;
        }
        held[1] = step;
        uint32_t mask = kai_slot_mask_of(step->variant_tag);
        int boxed = mask == 0 || kai_var_slot_kind(mask, 0) == KAI_VAR_SLOT_PTR;
        int64_t n = kai_seq_preds_n(*preds);
        KaiValue **ps = kai_seq_preds_at(preds);
        int keep = 1;
        for (int64_t i = 0; i < n && keep; i++) {
            KaiValue *x = boxed ? kai_incref(kai_var_slots(step)[0].ptr) : kai_variant_slot_box(step, 0);
            keep = kai_apply_borrow(ps[i], 1, &x) == &kai_singleton_true;
        }
        held[1] = NULL;
        KaiValue *xs = kai_var_slots(step)[1].ptr;
        if (!keep) {
            s = kai_incref(xs);
            kai_decref(step);
            continue;
        }
        kai_unw_pop(uf);
        int unique = kai_check_unique(step);
        if (!unique) kai_incref(xs);
        KaiValue *rest;
        if (own != NULL) { own->as.seq.slot = xs; rest = own; }
        else rest = kai_seq_filter(xs, kai_incref(*preds));
        if (unique) {
            kai_var_slots(step)[1].ptr = rest;
            return step;
        }
        KaiValue *cons = kai_alloc_var(2);
        kai_ctor_set(cons, kai_ctor_word_of(step));
        kai_var_slots(cons)[0] = kai_var_slots(step)[0];
        if (boxed) kai_incref(kai_var_slots(cons)[0].ptr);
        kai_var_slots(cons)[1].ptr = rest;
        kai_decref(step);
        return cons;
    }
}

/* Read a filter stage; consumes `c`. The source leaves the stage while
 * it is read, so the stages below stay unshared; an exit past the read
 * leaves a shared stage without one, and reading it again panics. */
__attribute__((noinline))
static KaiValue *kai_seq_filter_run(KaiValue *c) {
    if (c->variant_tag == KAI_SEQ_FILTERING) {
        kai_decref(c);
        return kai_core_panic(kai_str("sequence depends on itself"));
    }
    KaiValue *s = c->as.seq.slot;
    if (s == NULL) {
        kai_decref(c);
        return kai_core_panic(kai_str("sequence read again after a read that did not finish"));
    }
    c->as.seq.slot = NULL;
    if (kai_check_unique(c)) return kai_seq_filter_step(s, &c->as.seq.pred, c);
    c->variant_tag = KAI_SEQ_FILTERING;
    KaiFiber *uf = kai_unw_push((KaiValue **) c, KAI_UNW_SEQ);
    KaiValue *step = kai_seq_filter_step(s, &c->as.seq.pred, NULL);
    kai_unw_pop(uf);
    KaiValue *p = c->as.seq.pred;
    c->as.seq.slot = step;
    c->as.seq.pred = NULL;
    c->variant_tag = KAI_SEQ_DONE;
    kai_decref(p);
    return kai_seq_take(c);
}

/* ---------- constants of a lazy type ---------- */

static KaiConstCell *kai_const_find(KaiFiber *f, KaiFn init) {
    for (uint32_t i = 0; i < f->const_n; i++) {
        if (f->consts[i].init == init) return &f->consts[i];
    }
    return NULL;
}

/* An exit past a constant's initialiser: the constant is unevaluated
 * again, and the evaluating frame's reference to `init` goes. */
static void kai_const_abandon(KaiFiber *f, KaiValue *init) {
    KaiConstCell *c = kai_const_find(f, init->as.clo.fn);
    if (c != NULL) *c = f->consts[--f->const_n];
    kai_decref(init);
}

/* Release a sequence nothing will read again, emptying each cell of its
 * spine on the way. A sequence defined through itself ends in a cycle (the
 * cell not yet read holds, in its thunk, cells that lead back to it), which
 * a plain release would leave behind; an emptied cell ends every cycle that
 * passes through it. Consumes `s`. */
static void kai_seq_unravel(KaiValue *s) {
    while (kai_is_ptr(s) && s->tag == KAI_SEQ && s->as.seq.slot != NULL) {
        KaiValue *held = s->as.seq.slot;
        KaiValue *rest = NULL;
        if (s->variant_tag == KAI_SEQ_DONE && kai_is_ptr(held) && held->tag == KAI_VARIANT
            && kai_var_n(held) > 0) {
            int last = kai_var_n(held) - 1;
            uint32_t mask = kai_slot_mask_of(held->variant_tag);
            if (mask == 0 || kai_var_slot_kind(mask, last) == KAI_VAR_SLOT_PTR) {
                rest = kai_incref(kai_var_slots(held)[last].ptr);
            }
        }
        s->as.seq.slot = NULL;
        s->variant_tag = KAI_SEQ_DONE;
        kai_decref(held);
        kai_decref(s);
        s = rest;
    }
    kai_decref(s);
}

/* What the fiber kept for its constants goes when it ends. Newest first:
 * a release can run a `finally` that reads a constant. */
static void kai_fiber_consts_drop(KaiFiber *f) {
    while (f->const_n > 0) kai_seq_unravel(f->consts[--f->const_n].value);
    free(f->consts);
    f->consts = NULL;
    f->const_cap = 0;
}

/* The value the initialiser `init` builds, built once by the fiber that
 * asks: every later read by that fiber shares it. A read that arrives
 * while `init` runs is the constant reading itself. Consumes `init`. */
static KaiValue *kai_seq_once(KaiValue *init) {
    KaiFiber *f = kai_current_fiber();
    KaiFn key = init->as.clo.fn;
    KaiConstCell *c = kai_const_find(f, key);
    if (c != NULL) {
        kai_decref(init);
        if (!c->ready) return kai_core_panic(kai_str("constant depends on itself"));
        return kai_incref(c->value);
    }
    if (f->const_n == f->const_cap) {
        uint32_t cap = f->const_cap ? f->const_cap * 2 : 4;
        KaiConstCell *buf = (KaiConstCell *) realloc(f->consts, (size_t) cap * sizeof(KaiConstCell));
        if (buf == NULL) { kai_eprintf("kai: out of memory\n"); kai_exit(1); }
        f->consts = buf;
        f->const_cap = cap;
    }
    f->consts[f->const_n++] = (KaiConstCell) { key, NULL, 0 };
    kai_unw_push((KaiValue **) init, KAI_UNW_CONST);
    KaiValue *v = kai_apply_borrow(init, 0, NULL);
    kai_unw_pop(f);
    c = kai_const_find(f, key);
    c->value = v;
    c->ready = 1;
    kai_decref(init);
    return kai_incref(v);
}

typedef struct { KaiValue *node; int32_t rc; } KaiPinned;
typedef struct { KaiPinned *items; size_t n, cap; } KaiPinLog;

static void kai_pin_log_push(KaiPinLog *log, KaiValue *v) {
    if (log->n == log->cap) {
        log->cap = log->cap ? log->cap * 2 : 64;
        log->items = (KaiPinned *) realloc(log->items, log->cap * sizeof(KaiPinned));
        if (log->items == NULL) { kai_eprintf("kai: out of memory\n"); kai_exit(1); }
    }
    log->items[log->n++] = (KaiPinned) { v, v->rc };
}

/* A cell already immortal is not descended: whatever it reaches was pinned
 * with it. A cell under the atomic count (a handle) is shared by design and
 * stays as it is. */
static void kai_pin_add(KaiValue *v, KaiPinLog *log) {
    if (!kai_is_ptr(v)) return;
    if (kai_rc_load(v) >= KAI_RC_SPECIAL) return;
    kai_pin_log_push(log, v);
    v->rc = INT32_MAX;
}

static void kai_pin_children(KaiValue *v, KaiPinLog *log) {
    switch ((KaiTag) v->tag) {
        case KAI_CONS:
            kai_pin_add(v->as.cons.head, log);
            kai_pin_add(v->as.cons.tail, log);
            return;
        case KAI_RECORD:
            for (int i = 0; i < kai_rec_n(v); ++i)
                if (kai_var_slot_kind(v->as.rec.slot_mask, i) == KAI_VAR_SLOT_PTR)
                    kai_pin_add(kai_rec_slots(v)[i].ptr, log);
            return;
        case KAI_VARIANT: {
            uint64_t shape = kai_ctor_shape(v->variant_tag);
            for (int i = 0; i < kai_shape_n(shape); ++i)
                if (kai_var_slot_kind((uint32_t) shape, i) == KAI_VAR_SLOT_PTR)
                    kai_pin_add(kai_var_slots(v)[i].ptr, log);
            return;
        }
        case KAI_ARRAY:
            if (v->sub) kai_array_box(v);  /* no rewrite once shared */
            for (int64_t i = 0; i < v->as.arr.len; ++i) kai_pin_add(v->as.arr.items[i], log);
            return;
        case KAI_VEC:
            if (kai_vec_meta(v)->ekind == KAI_VEC_EK_BOXED) {
                KaiValue **el = (KaiValue **) kai_vec_elems(v);
                for (int64_t i = 0; i < v->as.vec.len; ++i) kai_pin_add(el[i], log);
            }
            return;
        case KAI_CLOSURE:
            for (int i = 0; i < v->as.clo.n_captures; ++i) kai_pin_add(v->as.clo.captures[i], log);
            return;
        case KAI_REF:
            kai_pin_add(v->as.ref.cell, log);
            return;
        default:
            return;
    }
}

/* Make every cell reachable from `v` immortal, logging each one's count so
 * `kai_pin_undo` can restore it. The log is also the worklist, so the depth
 * of the value takes no stack. */
static void kai_pin_walk(KaiValue *v, KaiPinLog *log) {
    kai_pin_add(v, log);
    for (size_t i = 0; i < log->n; ++i) kai_pin_children(log->items[i].node, log);
}

static void kai_pin_undo(KaiPinLog *log) {
    for (size_t i = log->n; i-- > 0;) log->items[i].node->rc = log->items[i].rc;
}

/* The value the initialiser `init` builds, built once for the whole program:
 * the first read runs it and publishes the result through `slot`, every
 * later read returns that immortal value. No lock is held while `init`
 * runs, so an initialiser may read other constants; readers racing the first
 * one each build a value and the loser's is released. `init` is borrowed. */
static KaiValue *kai_const_seed(KaiValue **slot, KaiValue *v);

static KaiValue *kai_const_once(KaiValue **slot, KaiValue *init) {
    KaiValue *v = __atomic_load_n(slot, __ATOMIC_ACQUIRE);
    if (v != NULL) return v;
    return kai_const_seed(slot, kai_apply_borrow(init, 0, NULL));
}

/* Make `v`, which the caller owns, the immortal value of `slot`, unless a
 * racing thread already filled it. */
static KaiValue *kai_const_seed(KaiValue **slot, KaiValue *v) {
    KaiPinLog log = { NULL, 0, 0 };
    kai_pin_walk(v, &log);
    KaiValue *none = NULL;
    if (__atomic_compare_exchange_n(slot, &none, v, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) {
        for (size_t i = 0; i < log.n; i++) kai_rc_count_free();
    } else {
        kai_pin_undo(&log);
        kai_decref(v);
        v = none;
    }
    free(log.items);
    return v;
}

KAI_RT_SHARED KaiValue *kai_core_map(KaiValue *xs, KaiValue *f) {
    KaiValue *held[3] = { xs, f, kai_nil() };
    KaiFiber *uf = kai_unw_push(held, 3);
    KaiSeqIt it;
    kai_seq_it_init(&it, xs);
    for (KaiValue *x = kai_seq_it_next(&it); x; x = kai_seq_it_next(&it)) {
        KaiValue *head = kai_apply_borrow(f, 1, &x);
        held[2] = kai_cons(head, held[2]);
    }
    kai_unw_pop(uf);
    KaiValue *result = kai_core_list_reverse(held[2]);  /* consumes acc */
    if (xs) kai_decref(xs);
    if (f)  kai_decref(f);
    return result;
}

/* Backs the flat-map pipe (`||`): like `kai_core_map`, but each piece `f(elem)`
 * returns is cons-prepended onto the reversed accumulator and decref'd in the
 * same step. */
KAI_RT_SHARED KaiValue *kai_core_flat_map(KaiValue *xs, KaiValue *f) {
    KaiValue *held[3] = { xs, f, kai_nil() };
    KaiFiber *uf = kai_unw_push(held, 3);
    KaiSeqIt it;
    kai_seq_it_init(&it, xs);
    for (KaiValue *x = kai_seq_it_next(&it); x; x = kai_seq_it_next(&it)) {
        KaiValue *piece = kai_apply_borrow(f, 1, &x);
        /* Reverse `piece` into `acc` (which is in reverse order); the
         * final single reverse restores element order. `piece` may
         * itself be a range — the cursor covers it. */
        KaiSeqIt qi;
        kai_seq_it_init(&qi, piece);
        for (KaiValue *q = kai_seq_it_next(&qi); q; q = kai_seq_it_next(&qi))
            held[2] = kai_cons(q, held[2]);
        if (piece) kai_decref(piece);
    }
    kai_unw_pop(uf);
    KaiValue *result = kai_core_list_reverse(held[2]);  /* consumes acc */
    if (xs) kai_decref(xs);
    if (f)  kai_decref(f);
    return result;
}

KAI_RT_SHARED KaiValue *kai_core_filter(KaiValue *xs, KaiValue *pred) {
    KaiValue *held[4] = { xs, pred, kai_nil(), NULL };
    KaiFiber *uf = kai_unw_push(held, 4);
    KaiSeqIt it;
    kai_seq_it_init(&it, xs);
    for (KaiValue *x = kai_seq_it_next(&it); x; x = kai_seq_it_next(&it)) {
        /* The predicate gets its own ref of x; the kept element reuses
         * the cursor's owned ref. */
        KaiValue *arg0 = kai_incref(x);
        held[3] = x;
        KaiValue *keep = kai_apply_borrow(pred, 1, &arg0);
        held[3] = NULL;
        int yes = kai_op_truthy(keep);
        kai_decref(keep);
        if (yes) held[2] = kai_cons(x, held[2]);
        else     kai_decref(x);
    }
    kai_unw_pop(uf);
    KaiValue *result = kai_core_list_reverse(held[2]);  /* consumes acc */
    if (xs)   kai_decref(xs);
    if (pred) kai_decref(pred);
    return result;
}

static KaiValue *kai_core_reduce(KaiValue *xs, KaiValue *init, KaiValue *f) {
    /* acc starts as the caller's `init` ref (transferred). Each
     * iteration hands acc to the closure (which consumes it) and
     * receives a freshly-owned `next` back. If `xs` is empty we
     * return init unchanged — its single ref flows out to the
     * caller. A range input runs entirely through the cursor: no cons
     * cell is ever built. */
    KaiValue *held[3] = { xs, f, init };
    KaiFiber *uf = kai_unw_push(held, 3);
    KaiSeqIt it;
    kai_seq_it_init(&it, xs);
    for (KaiValue *x = kai_seq_it_next(&it); x; x = kai_seq_it_next(&it)) {
        KaiValue *args[2];
        args[0] = held[2];                          /* transfer to closure */
        args[1] = x;                                /* closure consumes */
        held[2] = NULL;
        held[2] = kai_apply_borrow(f, 2, args);     /* closure produces fresh acc */
    }
    kai_unw_pop(uf);
    if (xs) kai_decref(xs);
    if (f)  kai_decref(f);
    return held[2];
}

KAI_RT_SHARED KaiValue *kai_core_each(KaiValue *xs, KaiValue *f) {
    KaiValue *held[2] = { xs, f };
    KaiFiber *uf = kai_unw_push(held, 2);
    /* A cell nothing else holds is released as the walk passes it. */
    while (kai_check_unique(held[0]) && held[0]->tag == KAI_CONS) {
        KaiValue *cell = held[0];
        KaiValue *x = kai_incref(cell->as.cons.head);
        held[0] = kai_incref(cell->as.cons.tail);
        kai_decref(cell);
        kai_decref(kai_apply_borrow(f, 1, &x));
    }
    KaiSeqIt it;
    kai_seq_it_init(&it, held[0]);
    for (KaiValue *x = kai_seq_it_next(&it); x; x = kai_seq_it_next(&it)) {
        KaiValue *r = kai_apply_borrow(f, 1, &x);
        kai_decref(r);
    }
    kai_unw_pop(uf);
    if (held[0]) kai_decref(held[0]);
    if (f)  kai_decref(f);
    return kai_unit();
}

