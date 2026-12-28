/* Constructor entry points keyed by a program-wide tag, for C emitted by a
 * boot compiler older than the constructor words. Such C numbers constructors
 * itself, registers each as it starts or first builds it, and keeps the bare
 * tag in an enum slot. tools/kaic-boot.sh defines KAI_BOOT_COMPAT_CTOR_TAGS
 * for a C file that does so; nothing in this tree calls these. Dead once every
 * supported boot emits constructor words. */
#ifndef KAI_BOOT_COMPAT_CTOR_TAGS_H
#define KAI_BOOT_COMPAT_CTOR_TAGS_H

#define KAI_OLD_TAGS  65536
#define KAI_OLD_NAMES (1 << 21)
typedef struct {
    pthread_mutex_t mu;
    uint32_t        names_len;
    uint64_t        shapes[KAI_OLD_TAGS];
    KaiNullary      cells[KAI_OLD_TAGS];
    int32_t         heads[KAI_OLD_TAGS];
    uint32_t        names_at[KAI_OLD_TAGS];
    char            names[KAI_OLD_NAMES];
} KaiOldCtors;
#if defined(KAI_SEPARATE_COMPILATION)
extern KaiOldCtors kai_old_ctors;
#  if defined(KAI_RUNTIME_OWNER)
KaiOldCtors kai_old_ctors = { .mu = PTHREAD_MUTEX_INITIALIZER };
#  endif
#else
static KaiOldCtors kai_old_ctors = { .mu = PTHREAD_MUTEX_INITIALIZER };
#endif

static inline int32_t kai_old_word(int32_t tag) {
    return tag < KAI_CTOR_FIXED_COUNT ? KAI_CTOR_FIXED(tag) : KAI_CTOR_WORD(0, tag);
}

static void kai_old_put(int32_t tag, const char *name, uint64_t shape) {
    KaiOldCtors *o = &kai_old_ctors;
    size_t n = strlen(name) + 1;
    if (o->names_len + n > KAI_OLD_NAMES) { kai_eprintf("kai: constructor names exceed the boot table\n"); kai_exit(1); }
    memcpy(o->names + o->names_len, name, n);
    o->names_at[tag] = o->names_len;
    o->names_len += (uint32_t) n;
    o->cells[tag] = (KaiNullary) KAI_NULLARY(kai_old_word(tag));
    __atomic_store_n(&o->shapes[tag], shape, __ATOMIC_RELEASE);
}

/* Called under the lock, or before any thread starts. */
static void kai_old_open(void) {
    KaiOldCtors *o = &kai_old_ctors;
    if (o->names_len != 0) return;
    for (int32_t t = 0; t < KAI_CTOR_FIXED_COUNT; ++t) {
        kai_old_put(t, kai_fixed_names + kai_fixed_names_at[t], kai_fixed_shapes[t]);
        o->heads[t] = kai_fixed_heads[t];
    }
    kai_ctors = (KaiCtorTable) { KAI_OLD_TAGS, o->shapes, o->cells, o->heads, o->names_at, o->names };
}

/* A constructor with payload is known by the first cell built of it. */
static int32_t kai_old_ctor(int32_t tag, const char *name, int n) {
    KaiOldCtors *o = &kai_old_ctors;
    if (n > 0 && kai_shape_n(__atomic_load_n(&o->shapes[tag], __ATOMIC_ACQUIRE)) == 0) {
        pthread_mutex_lock(&o->mu);
        kai_old_open();
        if (kai_shape_n(o->shapes[tag]) == 0) kai_old_put(tag, name, o->shapes[tag] | KAI_SHAPE(0, n, 0));
        pthread_mutex_unlock(&o->mu);
    }
    return kai_old_word(tag);
}

static void kaix_register_one_variant_head(int32_t tag, int32_t head) {
    kai_old_open();
    kai_old_ctors.heads[tag] = head;
}
/* The slot count comes with the first cell. */
static void kaix_register_one_payload_ctor(int32_t tag, const char *name, int32_t mask) {
    (void) name;
    kai_old_open();
    kai_old_ctors.shapes[tag] |= KAI_SHAPE(mask, 0, 0);
}
static void kaix_register_one_reusable_tag(int32_t tag) {
    kai_old_open();
    kai_old_ctors.shapes[tag] |= KAI_SHAPE(0, 0, 1);
}
static void kaix_seed_nullary(int32_t tag, const char *name) {
    kai_old_open();
    kai_old_put(tag, name, kai_old_ctors.shapes[tag]);
}

#define KAI_NULLARY_CELL(vtag) \
    ({ static const KaiValue c_ = { .rc = INT32_MAX, .tag = KAI_VARIANT, .variant_tag = (vtag) }; (KaiValue *) &c_; })
static inline KaiValue *kaix_nullary_fast(int32_t tag, const char *name) {
    (void) name;
    return kai_nullary(kai_old_word(tag));
}
static inline KaiValue *kaix_tag_eq(KaiValue *v, int32_t tag) { return kai_bool(v->variant_tag == tag); }
static inline KaiValue *kaix_variant(int32_t tag, const char *name, int32_t n, KaiValue **args) {
    return kaix_variant_fresh(kai_old_ctor(tag, name, n), n, args);
}
static inline KaiValue *kai_old_variant_masked(int32_t tag, const char *name, int32_t n, KaiVarSlot *slots) {
    return kaix_variant_masked(kai_old_ctor(tag, name, n), n, slots);
}
static inline KaiValue *kai_old_arena_variant(int32_t tag, const char *name, int32_t n, KaiValue **args) {
    return kaix_arena_variant(kai_old_ctor(tag, name, n), n, (KaiVarSlot *) args);
}
static inline KaiValue *kaix_arena_variant_masked(int32_t tag, const char *name, int32_t n, KaiVarSlot *slots) {
    return kaix_arena_variant(kai_old_ctor(tag, name, n), n, slots);
}
static inline KaiValue *kaix_variant_reuse_at_k(KaiValue *scr, int32_t tag, const char *name, int n, int32_t mask,
                                                KaiVarSlot *slots) {
    (void) mask;
    return kaix_variant_reuse_at(scr, kai_old_ctor(tag, name, n), n, slots);
}
static inline KaiValue *kaix_variant_reuse_move_k(KaiValue *scr, int32_t tag, const char *name, int n, int32_t mask,
                                                  KaiVarSlot *slots) {
    (void) mask;
    return kaix_variant_reuse_move(scr, kai_old_ctor(tag, name, n), n, slots);
}
static inline KaiValue *kaix_variant_at_argv_i64(int32_t tag, const char *name, int n, KaiVarSlot *slots) {
    return kaix_variant_at_argv(kai_old_ctor(tag, name, n - 1), n, slots);
}
static inline KaiValue *kaix_variant_at_argv_k(int32_t tag, const char *name, int n, int32_t mask, KaiVarSlot *slots) {
    (void) mask;
    return kaix_variant_at_argv_i64(tag, name, n, slots);
}
#define kaix_variant_masked kai_old_variant_masked
#define kaix_arena_variant  kai_old_arena_variant
#define kaix_arm_take(cell, unbound) kai_arm_take((cell), (uint32_t) (unbound), kai_var_n(cell))

#endif
