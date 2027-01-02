/* Fragment of runtime.h; include runtime.h, never this file. */
/* ---------- Perceus reuse-in-place ----------
 *
 * A constructor that consumes a uniquely owned value (RC == 1) rewrites the
 * consumed cell in place instead of a paired free + alloc.
 *
 * Ownership: these helpers run inside a `match` arm body, and the match
 * always decrefs its scrutinee `_scr` on exit. So:
 *   - Unique: rewrite children in place, `kai_incref(_scr)`, return `_scr`;
 *     the extra ref balances the exit decref (net RC 1).
 *   - Not unique / wrong shape: leave `_scr` alone and allocate fresh; the
 *     exit decref reclaims it normally.
 *
 * `head` / `tail` / `fields` / `args` are owning refs on entry: the fresh
 * branch hands them to the constructor (which does not incref); the reuse
 * branch decrefs the outgoing children before storing the incoming ones.
 *
 * Every in-place rewrite bumps `kai_rc_count_reuse`.
 */
static inline int kai_check_unique(KaiValue *v) {
    /* `rc == 1` excludes immortal singletons (rc == INT32_MAX); an immediate
     * has no header, so it is rejected first. */
    return v != NULL && !kai_is_value(v) && kai_rc_load(v) == 1;
}

/* Conditional incref for a variant reuse arm whose donor is SHARED. When the
 * donor reuses in place (unique), its kept children MOVE into the rebuild — no
 * incref. When it is shared, the rebuild fresh-allocs and keeps a borrowed
 * reference to each kept child, but the donor still owns those children and the
 * match-exit `kai_decref(donor)` will cascade-free them; so each kept child the
 * rebuild embeds needs its own ref. The emitter calls this once per embedded
 * borrowed child (multiset: a child used twice is incref'd twice). Idempotent
 * vs the reuse op's own uniqueness test — nothing mutates the donor between. */
static inline void kai_incref_if_shared(KaiValue *donor, KaiValue *child) {
    if (!kai_check_unique(donor)) kai_incref(child);
}

/* `names` is canonical; `slots` are read at the kinds `mask` names. */
static KaiValue *kai_reuse_or_alloc_record_s(KaiValue *_scr, int n, uint32_t mask,
                                             const KaiVarSlot *slots, const char **names,
                                             uint64_t kept_mask) {
    /* Bit 62 of a kept_mask over fewer than 62 slots hands the donor's
     * reference over: the rebuild returns it, or releases it. */
    int consumes = n < 62 && (kept_mask & ((uint64_t)1 << 62)) != 0;
    if (_scr != NULL && _scr->tag == KAI_RECORD &&
        kai_rec_n(_scr) == n && kai_check_unique(_scr)) {
        uint32_t old_mask = _scr->as.rec.slot_mask;
        KaiVarSlot *dst = kai_rec_slots(_scr);
        for (int i = 0; i < n; ++i) {
            /* Aliasing guard: an incoming value may be the outgoing
             * one, when computing it reused the child cell in place;
             * releasing the old child would free it. Skip
             * the old-slot decref when old == new, EXCEPT where
             * kept_mask marks the incoming value as a plain binder
             * read (a kept child re-embedded in place). A binder read
             * carries its own reference, so the donor's claim on the
             * old child is still owed — the skip would leak it once
             * per reuse. The mask never marks call results, the shape
             * whose consumed-and-recycled pointer the guard protects. */
            KaiValue *old_f = kai_var_slot_kind(old_mask, i) == KAI_VAR_SLOT_PTR ? dst[i].ptr : NULL;
            int new_ptr = kai_var_slot_kind(mask, i) == KAI_VAR_SLOT_PTR;
            dst[i] = slots[i];
            if (old_f != NULL && (!new_ptr || old_f != slots[i].ptr ||
                (i < 64 && (kept_mask & ((uint64_t)1 << i))))) {
                kai_decref(old_f);
            }
        }
        _scr->as.rec.names = names;
        _scr->as.rec.slot_mask = mask;
        /* The donor may be another record type: the rebuild is untagged
         * unless its own site stamps it. */
        _scr->as.rec.head_type_tag = 0;
        kai_rc_count_reuse();
        return consumes ? _scr : kai_incref(_scr);
    }
    KaiValue *fresh = kai_record_masked(n, names, mask, slots);
    if (consumes && _scr != NULL) kai_decref(_scr);
    return fresh;
}

static KAI_RC_NOINLINE KaiValue *kai_reuse_or_alloc_record_site(KaiValue *scr, int n, uint32_t mask,
                                                                const KaiVarSlot *slots, const char **names,
                                                                uint64_t kept_mask, const char ***site) {
    return kai_reuse_or_alloc_record_s(scr, n, mask, slots, kai_names_site(site, n, names), kept_mask);
}

/* Reuse token (Koka kk_datatype_ptr_reuse). The caller has already proven
 * `v` unique with kai_check_unique, and MOVES the donor's children into
 * the new node (the unique branch) or dups+decrefs them explicitly (the
 * shared branch); the raw cell lets kai_variant_at overwrite it in place. */
typedef KaiValue *KaiReuse;
#define kai_reuse_null NULL

/* Arm-top drop-reuse for BORROW binds (Koka kk_block_drop_reuse): the arm
 * reads the children from `v`'s slots without an incref.
 *
 *   - UNIQUE (rc == 1): return the bare cell as a token. The children are not
 *     touched: they MOVE from this shell to the binds and into the rebuilt
 *     node, so the emit does not dup them.
 *   - SHARED (rc > 1): NON-recursive `rc--` and return null (fresh alloc). The
 *     cell keeps its children; the emit dups the ones it keeps.
 *
 * The pattern the arm matched proves the cell has the `n` slots of the
 * capture; the traced build counts one that has not.
 *
 * The decrement must never cascade: the children are borrow-bound and about to
 * be used. */
/* Only Fiber and Pid cells are atomic, never a variant, so the plain
 * decrements below cannot meet an atomic count. */
static inline KaiReuse kai_drop_reuse_token(KaiValue *v, int n) {
    if (v == NULL || kai_is_value(v) || v->tag != KAI_VARIANT) return kai_reuse_null;
#ifdef KAI_TRACE_RC
    if (kai_var_n(v) != n) kai_rc_tok_null_mismatch++;
#else
    (void) n;
#endif
    if (kai_check_unique(v)) {
        /* sole owner: hand back the shell. Children MOVE into the rebuild
         * (borrow binds become the owners). kai_variant_at overwrites next. */
#ifdef KAI_TRACE_RC
        kai_rc_tok_unique++;
#endif
        return v;
    }
    /* shared: non-recursive refcount decrement. */
    if (v->rc != INT32_MAX) v->rc -= 1;
#ifdef KAI_TRACE_RC
    kai_rc_tok_null_shared++;
#endif
    return kai_reuse_null;
}

/* Write a variant ctor into a donated cell IN PLACE (no malloc), else alloc
 * fresh. Move semantics: the donor's old slots are NOT decref'd (the emitter
 * moved them into `slots[]` or dup'd them before donating), since releasing
 * them 1:1 double-frees on non-bijective rebuilds. Reuse requires a cell
 * of n slots; the slot words are overwritten, the cell retagged and rc
 * reset to 1. */
static inline void kai_reuse_free(KaiReuse at);

/* `at` is null or a cell of n slots. A constructor rebuilt in place is never
 * interned, so the fresh cell skips the lookup. */
static inline KaiValue *kai_variant_into(KaiReuse at, int32_t ctor, int n, KaiVarSlot *slots) {
    if (at == NULL) return kai_variant_u_fast(ctor, n, slots);
    for (int i = 0; i < n; ++i) kai_var_slots(at)[i] = slots[i];
    kai_ctor_set(at, ctor);
    /* The reuse counter is gated to keep the untraced path store-only. */
    at->rc = 1;
#ifdef KAI_TRACE_RC
    kai_rc_count_reuse();
#endif
    return at;
}

/* A token whose arity cannot host the rebuild is still owned here: every
 * caller nulls its copy before the call, so it is freed, never dropped. */
static inline KaiValue *kai_variant_at(KaiReuse at, int32_t ctor, int n, KaiVarSlot *slots) {
    if (at != NULL && kai_var_n(at) != n) {
        kai_reuse_free(at);
        at = NULL;
    }
    return kai_variant_into(at, ctor, n, slots);
}

/* Drop an unconsumed reuse token: a UNIQUE shell taken at the arm top whose
 * children already moved to the binds, on a path with no kai_variant_at to
 * host it. A token is linear: consumed by a reuse, else dropped here.
 *
 * CRITICAL: free ONLY the cell, never cascade into the children, which the
 * body still uses. A null token is a no-op. */
static inline void kai_token_free(KaiReuse at, int n) {
    if (at == NULL) return;
    /* Recycle the block directly, skipping kai_free_value's child-decref loop.
     * The free counters are mirrored here. */
    kai_var_block_free(at, n);
    kai_rc_count_free();
#ifdef KAI_TRACE_RC
    kai_rc_reuse_free_total++;
    /* Keeps the per-tag `live = allocs - frees` true for reused shells. */
    kai_rc_free_by_tag[(int) KAI_VARIANT]++;
#endif
}

/* The same for a token whose slot count the caller does not know. */
static inline void kai_reuse_free(KaiReuse at) {
    if (at == NULL || kai_is_value(at) || at->tag != KAI_VARIANT) return;
    kai_token_free(at, kai_var_n(at));
}

/* A flat arm takes apart the variant cell its pattern matched. A sole owner
 * hands its children to the arm's binders: the pointer slots in `unbound`,
 * which no binder took, are released, and the shell is freed with no
 * cascade. A shared cell loses one reference and returns 0: the caller then
 * dups the children it bound. The unique half stays out of line, so an
 * arm's prologue is a refcount test. */
__attribute__((noinline)) KAI_RT_SHARED void kai_arm_take_shell(KaiValue *v, uint32_t unbound, int n) {
    for (int i = 0; unbound != 0; ++i, unbound >>= 1) {
        if (unbound & 1u) kai_decref(kai_var_slots(v)[i].ptr);
    }
    kai_var_block_free(v, n);
    kai_rc_count_free();
#ifdef KAI_TRACE_RC
    kai_rc_free_by_tag[(int) KAI_VARIANT]++;
#endif
}

static inline int kai_arm_take(KaiValue *v, uint32_t unbound, int n) {
    if (kai_check_unique(v)) {
        if (unbound != 0) { kai_arm_take_shell(v, unbound, n); return 1; }
        /* Every slot went to a binder: the shell frees with no cascade. */
        kai_var_block_free(v, n);
        kai_rc_count_free();
#ifdef KAI_TRACE_RC
        kai_rc_free_by_tag[(int) KAI_VARIANT]++;
#endif
        return 1;
    }
    if (kai_is_ptr(v) && v->rc != INT32_MAX) {
        KAI_RC_TRAFFIC_INC(kai_rc_decref_total);
        v->rc -= 1;
    }
    return 0;
}

/* TRMC reuse-in-place (Koka kk_block_drop_reuse + kk_block_alloc_at,
 * fused for the TRMC modulo-cons site). `_scr` is the variant cell the
 * enclosing `match` arm just consumed. When it is UNIQUE and has the
 * target arity, donate it as the storage for the rebuilt node:
 * overwrite the slot words (MOVE semantics — the arm already extracted
 * the donor's children into locals without incref, so we must NOT
 * decref them), retag, and `incref` the cell so it survives the
 * `kai_decref(_scr)` the match emits at arm exit (net rc after exit:
 * 1, a unique freshly-built node). When `_scr` is shared or wrong-arity, allocate a fresh
 * node and leave `_scr` for the match exit to reclaim normally.
 *
 * This is what collapses the rb-tree's RBNode rebuild churn: each
 * insert reuses the cells it walked instead of paired free+alloc,
 * approaching Koka's in-place cost. Koka's unique gate is rc==0;
 * kaikai's is rc==1 (kai_check_unique). */
__attribute__((always_inline)) static inline KaiValue *kai_variant_reuse_at(KaiValue *_scr, int32_t ctor, int n,
                                                                            KaiVarSlot *slots) {
    if (_scr != NULL && !kai_is_value(_scr) && _scr->tag == KAI_VARIANT &&
        kai_var_n(_scr) == n && kai_check_unique(_scr)) {
        /* A donor pointer slot the rebuild does not re-embed still holds
         * the cell's claim on the old child; pay it here or it leaks
         * (the wildcard-slot rebuild `MErr(_, _) -> MVal(99, [1])`). An
         * aliased slot is a kept child moved in place — its bookkeeping
         * already balanced.
         * Slot-kind decode mirrors kai_free_one: mask 0 means
         * all-pointer, else 2 bits per slot. */
        uint32_t donor_mask = kai_slot_mask_of(_scr->variant_tag);
        for (int i = 0; i < n; ++i) {
            KaiValue *old_ptr = NULL;
            if (donor_mask == 0 || kai_var_slot_kind(donor_mask, i) == KAI_VAR_SLOT_PTR) {
                old_ptr = kai_var_slots(_scr)[i].ptr;
                if (!kai_is_ptr(old_ptr)) old_ptr = NULL;
            }
            kai_var_slots(_scr)[i] = slots[i];
            if (old_ptr != NULL && old_ptr != slots[i].ptr) kai_decref(old_ptr);
        }
        kai_ctor_set(_scr, ctor);
        kai_rc_count_reuse();
        return kai_incref(_scr);   /* survive the match-exit kai_decref(_scr) */
    }
    return kai_variant_u(ctor, n, slots);
}

/* Turn a raw-slot array into a boxed one, in place. The first boxed read
   pays it once, so code generic in the element costs what it costs over
   any array. Equal neighbours share a box, as `array_make` shared `init`. */
KAI_RT_SHARED KAI_RC_NOINLINE void kai_array_box(KaiValue *a) {
    double *raw = (double *) a->as.arr.items;
    KaiValue **boxes = (KaiValue **) kai_heap_malloc((size_t) a->as.arr.cap * sizeof(KaiValue *));
    for (int64_t i = 0; i < a->as.arr.len; ++i)
        boxes[i] = i > 0 && memcmp(&raw[i], &raw[i - 1], sizeof(double)) == 0
                       ? kai_incref(boxes[i - 1]) : kai_real(raw[i]);
    kai_heap_free(raw);
    a->as.arr.items = boxes;
    a->sub = 0;
}

/* Allocate an array of `len` slots, each initialised to `init`
   (incref'd once per slot). Caller owns the returned array. */
KAI_RT_SHARED KAI_RC_NOINLINE KaiValue *kai_array_make(int64_t len, KaiValue *init) {
    if (len < 0) { kai_eprintf("kai: array_make: negative length\n"); kai_exit(1); }
    KaiValue *v = kai_alloc(KAI_ARRAY);
    v->as.arr.len = len;
    v->as.arr.cap = len > 0 ? len : 1;
    if (len > 0 && kai_is_ptr(init) && init->tag == KAI_REAL) {
        v->sub = KAI_REAL;
        double *raw = (double *) kai_heap_malloc((size_t) v->as.arr.cap * sizeof(double));
        for (int64_t i = 0; i < len; ++i) raw[i] = init->as.r;
        v->as.arr.items = (KaiValue **) raw;
        return v;
    }
    v->as.arr.items = (KaiValue **) kai_heap_malloc((size_t) v->as.arr.cap * sizeof(KaiValue *));
    for (int64_t i = 0; i < len; ++i) v->as.arr.items[i] = kai_incref(init);
    return v;
}

/* Grow `a` to length `new_len`, initialising new slots with `init`.
   Mutates in place, returns the same value (incref'd for the caller
   so the result can be bound just like kai_array_make). If new_len
   <= current len this is a no-op beyond the incref. */
static KaiValue *kai_array_grow_impl(KaiValue *a, int64_t new_len, KaiValue *init) {
    if (!a || a->tag != KAI_ARRAY) {
        kai_eprintf("kai: array_grow: not an array\n"); kai_exit(1);
    }
    /* An empty array takes its representation from its first fill. */
    if (a->as.arr.len == 0 && new_len > 0) {
        int flat = kai_is_ptr(init) && init->tag == KAI_REAL;
        if (flat != (a->sub == KAI_REAL)) {
            kai_heap_free(a->as.arr.items);
            a->as.arr.cap = new_len;
            a->as.arr.items = (KaiValue **) kai_heap_malloc((size_t) new_len *
                (flat ? sizeof(double) : sizeof(KaiValue *)));
            a->sub = flat ? KAI_REAL : 0;
        }
    }
    size_t width = a->sub ? sizeof(double) : sizeof(KaiValue *);
    if (new_len > a->as.arr.cap) {
        int64_t nc = a->as.arr.cap * 2;
        if (nc < new_len) nc = new_len;
        a->as.arr.items = (KaiValue **) kai_heap_realloc(a->as.arr.items,
            (size_t) a->as.arr.cap * width, (size_t) nc * width);
        a->as.arr.cap = nc;
    }
    if (a->sub) {
        double *raw = (double *) a->as.arr.items;
        for (int64_t i = a->as.arr.len; i < new_len; ++i) raw[i] = init->as.r;
    } else {
        for (int64_t i = a->as.arr.len; i < new_len; ++i) a->as.arr.items[i] = kai_incref(init);
    }
    if (new_len > a->as.arr.len) a->as.arr.len = new_len;
    return kai_incref(a);
}

/* O(1) read. Callers own the returned reference. */
static KaiValue *kai_array_get_impl(KaiValue *a, int64_t i) {
    if (!a || a->tag != KAI_ARRAY) {
        kai_eprintf("kai: array_get: not an array\n"); kai_exit(1);
    }
    if (i < 0 || i >= a->as.arr.len) {
        char buf[96];
        snprintf(buf, sizeof(buf), "index %lld out of range (len=%lld)",
                 (long long) i, (long long) a->as.arr.len);
        kai_trap_abort(buf);
    }
    if (a->sub) kai_array_box(a);
    return kai_incref(a->as.arr.items[i]);
}

/* O(1) write. Takes ownership of `v`, decref's the previous slot.
   Returns the same array (incref'd) so callers can thread it. */
static KaiValue *kai_array_set_impl(KaiValue *a, int64_t i, KaiValue *v) {
    if (!a || a->tag != KAI_ARRAY) {
        kai_eprintf("kai: array_set: not an array\n"); kai_exit(1);
    }
    if (i < 0 || i >= a->as.arr.len) {
        char buf[96];
        snprintf(buf, sizeof(buf), "index %lld out of range (len=%lld)",
                 (long long) i, (long long) a->as.arr.len);
        kai_trap_abort(buf);
    }
    if (a->sub) {
        ((double *) a->as.arr.items)[i] = v->as.r;
        kai_decref(v);
        return kai_incref(a);
    }
    kai_decref(a->as.arr.items[i]);
    a->as.arr.items[i] = v;
    return kai_incref(a);
}

/* ---------- Vec[T] — pure value vector (flat buffer, CoW) ----------
 *
 * One contiguous growable buffer with a single RC header (the KaiValue
 * node). The pure API never exposes mutation: writes go through the
 * same rc == 1 uniqueness check as Perceus reuse-in-place — a unique
 * buffer is rewritten in place (no witness can observe it), a shared
 * one is copied first. Element storage is unboxed whenever the element
 * shape allows: raw 8-byte scalars, or all-scalar records inlined at
 * n_fields * 8 bytes per element with no per-element header. */

/* The scalar KaiTag of a value that can live unboxed in a vec slot,
 * or -1 when it must stay boxed. A tagged-immediate Int (no header)
 * classifies as KAI_INT before any header read. */
static int kai_vec_scalar_tag(KaiValue *x) {
    if (!x) return -1;
    if (kai_is_value(x)) return KAI_INT;
    switch ((KaiTag) x->tag) {
        case KAI_INT: case KAI_REAL: case KAI_BOOL:
        case KAI_CHAR: case KAI_BYTE:
            return (int) x->tag;
        default:
            return -1;
    }
}

static int64_t kai_vec_scalar_bits(KaiValue *x, uint8_t tag) {
    switch ((KaiTag) tag) {
        case KAI_INT:  return kai_intf(x);   /* immediate or heap box */
        case KAI_REAL: { int64_t b; memcpy(&b, &x->as.r, 8); return b; }
        case KAI_BOOL: return (int64_t) x->as.b;
        case KAI_CHAR: return (int64_t) x->as.c;
        default:       return (int64_t) x->as.byte_val;  /* KAI_BYTE */
    }
}

static KaiValue *kai_vec_scalar_box(uint8_t tag, int64_t bits) {
    switch ((KaiTag) tag) {
        case KAI_INT:  return kai_int(bits);
        case KAI_REAL: { double r; memcpy(&r, &bits, 8); return kai_real(r); }
        case KAI_BOOL: return kai_bool((int) bits);
        case KAI_CHAR: return kai_char((uint32_t) bits);
        default:       return kai_byte((uint8_t) bits);  /* KAI_BYTE */
    }
}

/* Decide the storage kind from the first element the vec holds. The
 * element type is static, so one classification covers every element
 * the vector will ever store. */
static void kai_vec_classify(KaiVecMeta *m, KaiValue *x) {
    int st = kai_vec_scalar_tag(x);
    if (st >= 0) {
        m->ekind = KAI_VEC_EK_RAW;
        m->elem_tag = st;
        m->stride = 8;
        return;
    }
    if (x && kai_is_ptr(x) && x->tag == KAI_RECORD &&
        kai_rec_n(x) > 0 && kai_rec_n(x) <= KAI_VEC_REC_MAX) {
        int n = kai_rec_n(x);
        int all_scalar = 1;
        for (int i = 0; i < n; ++i) {
            KaiValue *fb = kai_rec_slot_box(x, i);
            int ft = kai_vec_scalar_tag(fb);
            kai_decref(fb);
            if (ft < 0) { all_scalar = 0; break; }
            m->field_tags[i] = (uint8_t) ft;
        }
        if (all_scalar) {
            m->ekind = KAI_VEC_EK_REC;
            m->n_fields = n;
            m->names = x->as.rec.names;
            m->head_tag = x->as.rec.head_type_tag;
            m->rec_mask = x->as.rec.slot_mask;
            m->stride = (int64_t) n * 8;
            return;
        }
    }
    m->ekind = KAI_VEC_EK_BOXED;
    m->stride = (int64_t) sizeof(KaiValue *);
}

/* Fresh node + block. The block always carries a meta prefix, even at
 * cap 0 (PENDING keeps stride 0; the alloc floor keeps malloc happy). */
static KaiValue *kai_vec_alloc(int64_t len, int64_t cap, const KaiVecMeta *src) {
    KaiValue *v = kai_alloc(KAI_VEC);
    int64_t stride = (src && src->stride > 0) ? src->stride : 0;
    size_t bytes = sizeof(KaiVecMeta) + (size_t) cap * (size_t) stride;
    v->as.vec.len = len;
    v->as.vec.cap = cap;
    v->as.vec.view_of = NULL;
    v->as.vec.data = kai_heap_malloc(bytes);
    if (src) *kai_vec_meta(v) = *src;
    else     memset(kai_vec_meta(v), 0, sizeof(KaiVecMeta));
    return v;
}

/* Write one element into a slot whose old contents are GARBAGE (fresh
 * or already released). Consumes `x`. The shape checks trap loudly on
 * a meta mismatch — unreachable under a sound typer. */
static void kai_vec_write_elem(KaiVecMeta *m, char *slot, KaiValue *x) {
    switch (m->ekind) {
        case KAI_VEC_EK_RAW: {
            if (kai_vec_scalar_tag(x) != m->elem_tag)
                kai_trap_abort("vec: element shape mismatch");
            int64_t bits = kai_vec_scalar_bits(x, (uint8_t) m->elem_tag);
            memcpy(slot, &bits, 8);
            kai_decref(x);
            return;
        }
        case KAI_VEC_EK_REC: {
            if (!x || !kai_is_ptr(x) || x->tag != KAI_RECORD ||
                kai_rec_n(x) != m->n_fields)
                kai_trap_abort("vec: record shape mismatch");
            for (int i = 0; i < m->n_fields; ++i) {
                /* Record layout is declaration order, so column i is slot i. */
                KaiValue *fb = kai_rec_slot_box(x, i);
                if (kai_vec_scalar_tag(fb) != m->field_tags[i])
                    kai_trap_abort("vec: record shape mismatch");
                int64_t bits = kai_vec_scalar_bits(fb, m->field_tags[i]);
                kai_decref(fb);
                memcpy(slot + (size_t) i * 8, &bits, 8);
            }
            kai_decref(x);
            return;
        }
        default:  /* BOXED — the slot steals x's incoming ref */
            memcpy(slot, &x, sizeof(KaiValue *));
            return;
    }
}

/* Read one element as an owned boxed value. */
static KaiValue *kai_vec_read_elem(KaiVecMeta *m, const char *slot) {
    switch (m->ekind) {
        case KAI_VEC_EK_RAW: {
            int64_t bits;
            memcpy(&bits, slot, 8);
            return kai_vec_scalar_box((uint8_t) m->elem_tag, bits);
        }
        case KAI_VEC_EK_REC: {
            KaiVarSlot slots[KAI_VEC_REC_MAX];
            for (int i = 0; i < m->n_fields; ++i) {
                int64_t bits;
                memcpy(&bits, slot + (size_t) i * 8, 8);
                if (kai_var_slot_kind(m->rec_mask, i) == KAI_VAR_SLOT_PTR)
                    slots[i].ptr = kai_vec_scalar_box(m->field_tags[i], bits);
                else
                    slots[i].i64 = bits;
            }
            KaiValue *r = kai_record_masked(m->n_fields, m->names, m->rec_mask, slots);
            r->as.rec.head_type_tag = m->head_tag;
            return r;
        }
        default: {  /* BOXED */
            KaiValue *p;
            memcpy(&p, slot, sizeof(KaiValue *));
            return kai_incref(p);
        }
    }
}

static KAI_RC_NOINLINE KaiValue *kai_vec_make(int64_t len, KaiValue *init) {
    if (len < 0) { kai_eprintf("kai: vec_make: negative length\n"); kai_exit(1); }
    KaiVecMeta m;
    memset(&m, 0, sizeof(m));
    if (len > 0) kai_vec_classify(&m, init);
    KaiValue *v = kai_vec_alloc(len, len, &m);
    KaiVecMeta *vm = kai_vec_meta(v);
    char *base = kai_vec_elems(v);
    if (len == 0) return v;
    if (vm->ekind == KAI_VEC_EK_BOXED) {
        KaiValue **items = (KaiValue **) base;
        for (int64_t i = 0; i < len; ++i) items[i] = kai_incref(init);
    } else {
        /* Extract the payload once, then replicate the stride image. */
        kai_vec_write_elem(vm, base, kai_incref(init));
        for (int64_t i = 1; i < len; ++i)
            memcpy(base + (size_t) i * (size_t) vm->stride, base, (size_t) vm->stride);
    }
    return v;
}

static KaiValue *kai_vec_empty(void) {
    return kai_vec_alloc(0, 0, NULL);
}

/* Copy for the shared-write path. Boxed children are shared (incref),
 * raw bytes are memcpy'd; the copy is unique (rc = 1) by construction. */
static KAI_RC_NOINLINE KaiValue *kai_vec_clone(KaiValue *v, int64_t cap) {
    KaiVecMeta *m = kai_vec_meta(v);
    int64_t len = v->as.vec.len;
    if (cap < len) cap = len;
    KaiValue *c = kai_vec_alloc(len, cap, m);
    char *dst = kai_vec_elems(c);
    memcpy(dst, kai_vec_elems(v), (size_t) len * (size_t) (m->stride > 0 ? m->stride : 0));
    if (m->ekind == KAI_VEC_EK_BOXED) {
        KaiValue **items = (KaiValue **) dst;
        for (int64_t i = 0; i < len; ++i) kai_incref(items[i]);
    }
    return c;
}

static void kai_vec_bounds(KaiValue *v, int64_t i, const char *op) {
    if (!v || kai_is_value(v) || v->tag != KAI_VEC) {
        kai_eprintf("kai: %s: not a vec\n", op); kai_exit(1);
    }
    if (i < 0 || i >= v->as.vec.len) {
        char buf[96];
        snprintf(buf, sizeof(buf), "index %lld out of range (len=%lld)",
                 (long long) i, (long long) v->as.vec.len);
        kai_trap_abort(buf);
    }
}

/* Bounds gate for a dynamic index into a fixed-width `Vec[t]<n>`: the
 * length is a compile-time constant, so only the index needs checking.
 * Returns the index so the caller can use it inline as the subscript. */
static int64_t kai_fixed_vec_idx(int64_t i, int64_t n) {
    if (i < 0 || i >= n) {
        char buf[96];
        snprintf(buf, sizeof(buf), "index %lld out of range (len=%lld)",
                 (long long) i, (long long) n);
        kai_trap_abort(buf);
    }
    return i;
}

/* O(1) read; the element leaves the vec owned by the caller. */
static KaiValue *kai_vec_get_impl(KaiValue *v, int64_t i) {
    kai_vec_bounds(v, i, "vec_get");
    KaiVecMeta *m = kai_vec_meta(v);
    return kai_vec_read_elem(m, kai_vec_elems(v) + (size_t) i * (size_t) m->stride);
}

/* The raw 8-byte payload of a scalar element, no box, no RC on either
 * side. The dynamic twin of a fixed vec's `(v).a[i]` inline load: the
 * read a `Vec[t]<n>` value takes once it has crossed the boxed border
 * and is a heap vec, where the caller still wants a bare scalar. Only
 * valid on a RAW-kind vec (flat scalar elements). */
static const void *kai_vec_raw_slot(KaiValue *v, int64_t i) {
    kai_vec_bounds(v, i, "vec_get");
    KaiVecMeta *m = kai_vec_meta(v);
    return kai_vec_elems(v) + (size_t) i * (size_t) m->stride;
}

/* The one unique-or-copy decision every Vec write rides: unique (rc==1)
 * mutates in place, shared clones with `need_cap` capacity. Every write
 * path — boxed or raw — MUST pass through here before touching bytes; a
 * raw store on a shared buffer would silently corrupt a value another
 * reference is observing. */
static KaiValue *kai_vec_ensure_unique(KaiValue *v, int64_t need_cap) {
    /* A view is shared by construction: its bytes belong to the owner,
     * so every write through it copies — even at node rc == 1. */
    if (v->as.vec.view_of || !kai_check_unique(v)) {
        KaiValue *c = kai_vec_clone(v, need_cap);
        kai_decref(v);
        kai_vec_count_cow();
        return c;
    }
    kai_vec_count_inplace();
    return v;
}

/* Grow the (unique) block to `ncap` elements; returns the moved meta. */
static KaiVecMeta *kai_vec_grow_cap(KaiValue *v, int64_t ncap) {
    KaiVecMeta *m = kai_vec_meta(v);
    v->as.vec.data = kai_heap_realloc(v->as.vec.data,
        sizeof(KaiVecMeta) + (size_t) v->as.vec.cap * (size_t) (m->stride > 0 ? m->stride : 0),
        sizeof(KaiVecMeta) + (size_t) ncap * (size_t) m->stride);
    v->as.vec.cap = ncap;
    return kai_vec_meta(v);
}

/* Pure write. Consumes `v` and `x`; returns the result vec (in place
 * when `v` was unique, a copy when shared). */
static KaiValue *kai_vec_set_impl(KaiValue *v, int64_t i, KaiValue *x) {
    kai_vec_bounds(v, i, "vec_set");
    v = kai_vec_ensure_unique(v, v->as.vec.cap);
    KaiVecMeta *m = kai_vec_meta(v);
    char *slot = kai_vec_elems(v) + (size_t) i * (size_t) m->stride;
    if (m->ekind == KAI_VEC_EK_BOXED) {
        KaiValue *old;
        memcpy(&old, slot, sizeof(KaiValue *));
        kai_vec_write_elem(m, slot, x);
        kai_decref(old);
    } else {
        kai_vec_write_elem(m, slot, x);
    }
    return v;
}

/* Pure append. Consumes `v` and `x`. Unique with spare capacity is a
 * plain in-place append; unique at capacity grows the block (doubling);
 * shared copies first. An empty PENDING vec classifies from `x`. */
static KaiValue *kai_vec_push_impl(KaiValue *v, KaiValue *x) {
    if (!v || kai_is_value(v) || v->tag != KAI_VEC) {
        kai_eprintf("kai: vec_push: not a vec\n"); kai_exit(1);
    }
    int64_t len = v->as.vec.len;
    {
        /* Grow only at capacity: an unconditional cap*2 here would double
         * the clone's capacity on EVERY shared push (2^n blow-up). */
        int64_t ncap = v->as.vec.cap;
        if (len >= ncap) {
            ncap = ncap * 2;
            if (ncap < len + 1) ncap = len + 1;
            if (ncap < 4) ncap = 4;
        }
        v = kai_vec_ensure_unique(v, ncap);
    }
    KaiVecMeta *m = kai_vec_meta(v);
    if (m->ekind == KAI_VEC_EK_PENDING) {
        kai_vec_classify(m, x);
        int64_t ncap = v->as.vec.cap;
        if (ncap < 4) ncap = 4;
        m = kai_vec_grow_cap(v, ncap);
    } else if (len == v->as.vec.cap) {
        int64_t ncap = v->as.vec.cap * 2;
        if (ncap < 4) ncap = 4;
        m = kai_vec_grow_cap(v, ncap);
    }
    kai_vec_write_elem(m, kai_vec_elems(v) + (size_t) len * (size_t) m->stride, x);
    v->as.vec.len = len + 1;
    return v;
}

/* ---------- Vec raw element paths (compiler-fused) ----------
 *
 * The compiler fuses `vec_get(v, i).f` and `vec_push(v, Rec{..})` on
 * inline-record carriers into these entry points so no boxed record is
 * built per access. Only the element MOVE is raw: every write still
 * rides kai_vec_ensure_unique — the ownership decision is never
 * skipped. Field index trusts the declaration-order column layout,
 * the same bet the constant-index record read (kai_op_field_at)
 * already makes; ekind/arity/tag are checked and trap on mismatch. */

static void kai_index_check_owned(int64_t len, int64_t i, KaiValue *c, KaiValue *x);

/* Store `n` unpacked scalar fields into one REC slot; consumes each x. */
static void kai_vec_store_rec_fields(KaiVecMeta *m, char *slot, int64_t n,
                                     KaiValue **xs) {
    if (m->ekind != KAI_VEC_EK_REC || (int64_t) m->n_fields != n)
        kai_trap_abort("vec: record shape mismatch");
    for (int64_t k = 0; k < n; ++k) {
        if (kai_vec_scalar_tag(xs[k]) != m->field_tags[k])
            kai_trap_abort("vec: record shape mismatch");
        int64_t bits = kai_vec_scalar_bits(xs[k], m->field_tags[k]);
        memcpy(slot + (size_t) k * 8, &bits, 8);
        kai_decref(xs[k]);
    }
}

/* Fused `vec_push(v, Rec{f0: x0, ...})`: consumes v and every x; the
 * record is never allocated. A PENDING vec classifies REC directly
 * from the unpacked fields (`names` must be static literals); the
 * head tag is 0, mirroring kai_record's anonymous-literal stamp. */
static KaiValue *kai_vec_push_rec_raw(KaiValue *v, int64_t n, KaiValue **xs,
                                      const char **names, uint32_t mask) {
    if (!v || kai_is_value(v) || v->tag != KAI_VEC) {
        kai_eprintf("kai: vec_push: not a vec\n"); kai_exit(1);
    }
    int64_t len = v->as.vec.len;
    {
        /* Grow only at capacity — see kai_vec_push_impl. */
        int64_t ncap = v->as.vec.cap;
        if (len >= ncap) {
            ncap = ncap * 2;
            if (ncap < len + 1) ncap = len + 1;
            if (ncap < 4) ncap = 4;
        }
        v = kai_vec_ensure_unique(v, ncap);
    }
    KaiVecMeta *m = kai_vec_meta(v);
    if (m->ekind == KAI_VEC_EK_PENDING) {
        if (n < 1 || n > KAI_VEC_REC_MAX)
            kai_trap_abort("vec: record shape mismatch");
        m->ekind = KAI_VEC_EK_REC;
        m->n_fields = (int32_t) n;
        m->head_tag = 0;
        m->stride = n * 8;
        for (int64_t k = 0; k < n; ++k) {
            int ft = kai_vec_scalar_tag(xs[k]);
            if (ft < 0) kai_trap_abort("vec: record shape mismatch");
            m->field_tags[k] = (uint8_t) ft;
        }
        m->names = kai_names_intern((int) n, names);
        m->rec_mask = mask;
        int64_t ncap = v->as.vec.cap;
        if (ncap < 4) ncap = 4;
        m = kai_vec_grow_cap(v, ncap);
    } else if (len == v->as.vec.cap) {
        int64_t ncap = v->as.vec.cap * 2;
        if (ncap < 4) ncap = 4;
        m = kai_vec_grow_cap(v, ncap);
    }
    kai_vec_store_rec_fields(m, kai_vec_elems(v) + (size_t) len * (size_t) m->stride,
                             n, xs);
    v->as.vec.len = len + 1;
    return v;
}

/* Fused `vec_set(v, i, Rec{...})`: consumes v, i, and every x. */
static KaiValue *kai_vec_set_rec_raw(KaiValue *v, KaiValue *i, int64_t n,
                                     KaiValue **xs) {
    int64_t idx = (kai_is_int(i)) ? kai_intf(i) : 0;
    if (i) kai_decref(i);
    if (kai_is_ptr(v) && v->tag == KAI_VEC && (uint64_t) idx >= (uint64_t) v->as.vec.len) {
        for (int64_t k = 0; k < n; ++k) kai_decref(xs[k]);
        kai_index_check_owned(v->as.vec.len, idx, v, NULL);
    }
    kai_vec_bounds(v, idx, "vec_set");
    v = kai_vec_ensure_unique(v, v->as.vec.cap);
    KaiVecMeta *m = kai_vec_meta(v);
    kai_vec_store_rec_fields(m, kai_vec_elems(v) + (size_t) idx * (size_t) m->stride,
                             n, xs);
    return v;
}

