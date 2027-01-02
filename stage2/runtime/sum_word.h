/* `Option` and `Result` values carried in one word, without a cell.
 *
 * Compiled code uses this form for a value it builds, returns and takes apart
 * without storing it; the word never reaches a cell, a closure or a generic
 * slot, where the value is the ordinary variant.
 *
 *   Option  NULL is `None`, any other word is the payload of `Some`.
 *   Result  a payload word (immediate or 8-byte aligned) is `Ok`; with bit 1
 *           set it is the aligned payload of `Err`; with bit 2 set it is an
 *           `Err` cell, for a payload that has no spare bit.
 *
 * A word owns one reference to what it carries, as the cell would own it. */

#ifndef KAI_SUM_WORD_H
#define KAI_SUM_WORD_H

#define KAI_SUM_ERR_DIRECT ((uintptr_t) 2)
#define KAI_SUM_ERR_CELL   ((uintptr_t) 4)
#define KAI_SUM_ERR_BITS   (KAI_SUM_ERR_DIRECT | KAI_SUM_ERR_CELL)

static inline int kai_res_is_err(KaiValue *w) {
    return !kai_is_value(w) && ((uintptr_t) w & KAI_SUM_ERR_BITS) != 0;
}

/* The object an `Err` or `Ok` word counts on. */
static inline KaiValue *kai_res_ref(KaiValue *w) {
    if (kai_is_value(w)) return w;
    return (KaiValue *) ((uintptr_t) w & ~KAI_SUM_ERR_BITS);
}

static inline KaiValue *kai_res_err(KaiValue *e) {
    if (e != NULL && ((uintptr_t) e & 7) == 0)
        return (KaiValue *) ((uintptr_t) e | KAI_SUM_ERR_DIRECT);
    KaiValue *cell = kai_variant_u(KAI_CTOR_ERR, 1, (KaiVarSlot[]){{.ptr = e}});
    return (KaiValue *) ((uintptr_t) cell | KAI_SUM_ERR_CELL);
}

static inline int kai_res_in_cell(KaiValue *w) {
    return !kai_is_value(w) && ((uintptr_t) w & KAI_SUM_ERR_CELL) != 0;
}

/* Borrows `w`. */
static inline KaiValue *kai_res_payload(KaiValue *w) {
    if (kai_res_in_cell(w)) return kai_var_slots(kai_res_ref(w))[0].ptr;
    return kai_res_ref(w);
}

static inline void kai_res_dup(KaiValue *w) { kai_incref(kai_res_ref(w)); }

static inline void kai_res_drop(KaiValue *w) { kai_decref(kai_res_ref(w)); }

/* The payload's reference passed to a binder: only a cell is left to free,
 * and the payload it holds is an immediate. */
static inline void kai_res_take(KaiValue *w) {
    if (kai_res_in_cell(w)) kai_decref(kai_res_ref(w));
}

static inline KaiValue *kai_opt_box(KaiValue *w) {
    if (w == NULL) return kai_variant_u(KAI_CTOR_NONE, 0, NULL);
    return kai_variant_u(KAI_CTOR_SOME, 1, (KaiVarSlot[]){{.ptr = w}});
}

static inline KaiValue *kai_res_box(KaiValue *w) {
    if (kai_res_in_cell(w)) return kai_res_ref(w);
    if (kai_res_is_err(w))
        return kai_variant_u(KAI_CTOR_ERR, 1, (KaiVarSlot[]){{.ptr = kai_res_ref(w)}});
    return kai_variant_u(KAI_CTOR_OK, 1, (KaiVarSlot[]){{.ptr = w}});
}

/* Consumes the cell `v` and yields its word. */
static inline KaiValue *kai_opt_unbox(KaiValue *v) {
    if (v->variant_tag == kai_ctor_number(KAI_CTOR_NONE)) {
        kai_decref(v);
        return NULL;
    }
    KaiValue *p = kai_var_slots(v)[0].ptr;
    kai_incref(p);
    kai_decref(v);
    return p;
}

static inline KaiValue *kai_res_unbox(KaiValue *v) {
    KaiValue *p = kai_var_slots(v)[0].ptr;
    int is_err = v->variant_tag == kai_ctor_number(KAI_CTOR_ERR);
    if (is_err && (p == NULL || ((uintptr_t) p & 7) != 0))
        return (KaiValue *) ((uintptr_t) v | KAI_SUM_ERR_CELL);
    kai_incref(p);
    kai_decref(v);
    return is_err ? (KaiValue *) ((uintptr_t) p | KAI_SUM_ERR_DIRECT) : p;
}

#endif /* KAI_SUM_WORD_H */
