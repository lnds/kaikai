/* Fragment of runtime.h; include runtime.h, never this file. */
/* ==================================================================
 * Pointer-mediated `extern "C"` boundary values: nullable handles and
 * strings, structs crossing by pointer, and out-parameters. No kaikai value
 * built here points into C memory except an opaque handle.
 *
 * A descriptor names the C type of one memory slot:
 *   b B h H w W q Q   int8..uint64     f float      z Z  size_t, ptrdiff_t
 *   n r o c           Int, Real, Bool, Char         j J K  Int32, UInt32, UInt64
 *   t                 char * (String)  p            void * (opaque handle)
 *   ?T                nullable T (Option), T one of t, p, *S
 *   *S                pointer to struct S
 *   aN;               N bytes inline (Vec[Byte])
 *   {S|name:T;...}    struct S, naturally aligned
 *
 * Every block C is handed ends in guard bytes, checked right after the call:
 * the declared layout is trusted, so a longer C struct writes there.
 * ================================================================== */

#if !KAI_SCHED_DECL_ONLY
#define KAI_FFI_GUARD 64

typedef union KaiFfiBlock {
    struct {
        union KaiFfiBlock *next;
        size_t             size;
        const char        *desc;
    } h;
    long double align_ld;
    long long   align_ll;
} KaiFfiBlock;

/* Never zero, ASCII or 0xFF: the bytes an overrun most likely writes. */
static unsigned char kai_ffi_guard_byte(size_t i) { return (unsigned char) (0xA5 ^ i); }

static void kai_ffi_trap(const char *sym, const char *what) {
    char msg[256];
    snprintf(msg, sizeof msg, "FFI `%s`: %s", sym, what);
    kai_core_panic(kai_str(msg));
}

/* Zeroed cell for the `n` bytes `desc` describes, owned by `root` when there is one. */
static void *kai_ffi_block(KaiFfiBlock *root, const char *desc, size_t n) {
    KaiFfiBlock *b = (KaiFfiBlock *) calloc(1, sizeof(KaiFfiBlock) + n + KAI_FFI_GUARD);
    if (!b) { kai_eprintf("kai: out of memory\n"); kai_exit(1); }
    b->h.size = n;
    b->h.desc = desc;
    unsigned char *guard = (unsigned char *) (b + 1) + n;
    for (size_t i = 0; i < KAI_FFI_GUARD; i++) guard[i] = kai_ffi_guard_byte(i);
    if (root) { b->h.next = root->h.next; root->h.next = b; }
    return b + 1;
}

static void kai_ffi_block_free(void *data) {
    KaiFfiBlock *b = (KaiFfiBlock *) data - 1;
    while (b) {
        KaiFfiBlock *next = b->h.next;
        free(b);
        b = next;
    }
}

static size_t kai_ffi_scalar_size(char c) {
    switch (c) {
        case 'b': case 'B': return 1;
        case 'h': case 'H': return 2;
        case 'w': case 'W': case 'f': case 'o': case 'c': case 'j': case 'J': return 4;
        case 'z': return sizeof(size_t);
        case 'Z': return sizeof(ptrdiff_t);
        default: return 8;
    }
}

static size_t kai_ffi_align_up(size_t x, size_t a) { return (x + a - 1) / a * a; }

/* The first field of the struct descriptor `d`. */
static const char *kai_ffi_fields(const char *d) { return strchr(d, '|') + 1; }

/* Aborts rather than panics: memory past the guard may be damaged too, so no
 * fiber can be trusted to carry on. */
static void kai_ffi_overrun(const KaiFfiBlock *b, const char *sym, const char *where) {
    const char *d = b->h.desc;
    fflush(stdout);
    if (*d == '{') {
        kai_eprintf("panic: FFI `%s`: C wrote past the end of `%.*s` (declared %zu bytes) in %s; "
                    "declare every member of the C struct\n",
                    sym, (int) strcspn(d + 1, "|"), d + 1, b->h.size, where);
    } else {
        kai_eprintf("panic: FFI `%s`: C wrote past the end of %s (declared %zu bytes); "
                    "declare the C type's width\n", sym, where, b->h.size);
    }
    abort();
}

static void kai_ffi_check_blocks(const void *cell, const char *sym, const char *where) {
    for (const KaiFfiBlock *b = (const KaiFfiBlock *) cell - 1; b; b = b->h.next) {
        const unsigned char *guard = (const unsigned char *) (b + 1) + b->h.size;
        for (size_t i = 0; i < KAI_FFI_GUARD; i++)
            if (guard[i] != kai_ffi_guard_byte(i)) kai_ffi_overrun(b, sym, where);
    }
}

/* Size and alignment of the slot `d` describes; returns the end of `d`. */
static const char *kai_ffi_layout(const char *d, size_t *size, size_t *align) {
    switch (*d) {
        case '?': case '*': {
            const char *end = kai_ffi_layout(d + 1, size, align);
            *size = *align = sizeof(void *);
            return end;
        }
        case 't': case 'p':
            *size = *align = sizeof(void *);
            return d + 1;
        case 'a': {
            char *end;
            *size = (size_t) strtoul(d + 1, &end, 10);
            *align = 1;
            return end + 1;
        }
        case '{': {
            size_t off = 0, max = 1;
            const char *p = kai_ffi_fields(d);
            while (*p != '}') {
                size_t fs, fa;
                p = kai_ffi_layout(strchr(p, ':') + 1, &fs, &fa) + 1;
                off = kai_ffi_align_up(off, fa) + fs;
                if (fa > max) max = fa;
            }
            *size = kai_ffi_align_up(off, max);
            *align = max;
            return p + 1;
        }
        default:
            *size = *align = kai_ffi_scalar_size(*d);
            return d + 1;
    }
}

/* Record field names outlive every record: one permanent copy per name. */
typedef struct KaiFfiName { struct KaiFfiName *next; char text[]; } KaiFfiName;

static pthread_mutex_t kai_ffi_names_mu = PTHREAD_MUTEX_INITIALIZER;
static KaiFfiName     *kai_ffi_names;

static const char *kai_ffi_name(const char *s, size_t n) {
    pthread_mutex_lock(&kai_ffi_names_mu);
    KaiFfiName *e = kai_ffi_names;
    while (e && !(strncmp(e->text, s, n) == 0 && e->text[n] == '\0')) e = e->next;
    if (!e) {
        e = (KaiFfiName *) calloc(1, sizeof(KaiFfiName) + n + 1);
        if (!e) { kai_eprintf("kai: out of memory\n"); kai_exit(1); }
        memcpy(e->text, s, n);
        e->next = kai_ffi_names;
        kai_ffi_names = e;
    }
    pthread_mutex_unlock(&kai_ffi_names_mu);
    return e->text;
}

static KaiValue *kai_ffi_some(KaiValue *v) {
    return kai_variant_u(0, "Some", 1, 0, (KaiVarSlot[]){{.ptr = v}});
}

static KaiValue *kai_ffi_none(void) { return kai_variant_u(1, "None", 0, 0, NULL); }

static KaiValue *kai_ffi_load(const char *d, const void *slot, const char *sym);

static KaiValue *kai_ffi_load_struct(const char *d, const char *base, const char *sym) {
    KaiValue *vals[KAI_REC_MAX_FIELDS];
    const char *names[KAI_REC_MAX_FIELDS];
    int n = 0;
    size_t off = 0;
    for (const char *p = kai_ffi_fields(d); *p != '}'; n++) {
        const char *colon = strchr(p, ':');
        size_t fs, fa;
        const char *end = kai_ffi_layout(colon + 1, &fs, &fa);
        off = kai_ffi_align_up(off, fa);
        names[n] = kai_ffi_name(p, (size_t) (colon - p));
        vals[n] = kai_ffi_load(colon + 1, base + off, sym);
        off += fs;
        p = end + 1;
    }
    return kai_record(n, vals, names);
}

static KaiValue *kai_ffi_load_bytes(const char *d, const unsigned char *src) {
    size_t n = (size_t) strtoul(d + 1, NULL, 10);
    KaiValue *v = kai_vec_reserve_impl((int64_t) n);
    for (size_t i = 0; i < n; i++) v = kai_vec_push_impl(v, kai_byte(src[i]));
    return v;
}

#define KAI_FFI_READ(T, name, slot) T name; memcpy(&name, (slot), sizeof name)

/* A fresh owned kaikai value copied out of the C slot at `slot`. */
static KaiValue *kai_ffi_load(const char *d, const void *slot, const char *sym) {
    switch (*d) {
        case 'b': { KAI_FFI_READ(int8_t, x, slot); return kai_int(x); }
        case 'B': { KAI_FFI_READ(uint8_t, x, slot); return kai_int(x); }
        case 'h': { KAI_FFI_READ(int16_t, x, slot); return kai_int(x); }
        case 'H': { KAI_FFI_READ(uint16_t, x, slot); return kai_int(x); }
        case 'w': { KAI_FFI_READ(int32_t, x, slot); return kai_int(x); }
        case 'W': { KAI_FFI_READ(uint32_t, x, slot); return kai_int(x); }
        case 'q': case 'n': { KAI_FFI_READ(int64_t, x, slot); return kai_int(x); }
        case 'Q': { KAI_FFI_READ(uint64_t, x, slot); return kai_int((int64_t) x); }
        case 'z': { KAI_FFI_READ(size_t, x, slot); return kai_int((int64_t) x); }
        case 'Z': { KAI_FFI_READ(ptrdiff_t, x, slot); return kai_int((int64_t) x); }
        case 'f': { KAI_FFI_READ(float, x, slot); return kai_real((double) x); }
        case 'r': { KAI_FFI_READ(double, x, slot); return kai_real(x); }
        case 'o': { KAI_FFI_READ(int32_t, x, slot); return kai_bool(x != 0); }
        case 'c': { KAI_FFI_READ(uint32_t, x, slot); return kai_char(x); }
        case 'j': { KAI_FFI_READ(int32_t, x, slot); return kai_int32(x); }
        case 'J': { KAI_FFI_READ(uint32_t, x, slot); return kai_uint32(x); }
        case 'K': { KAI_FFI_READ(uint64_t, x, slot); return kai_uint64(x); }
        case 'a': return kai_ffi_load_bytes(d, (const unsigned char *) slot);
        case '{': return kai_ffi_load_struct(d, (const char *) slot, sym);
        default: break;
    }
    int nullable = *d == '?';
    if (nullable) d++;
    KAI_FFI_READ(void *, p, slot);
    if (!p) {
        if (!nullable) kai_ffi_trap(sym, "C returned NULL for a value that is not an Option");
        return kai_ffi_none();
    }
    KaiValue *v = *d == 't' ? kai_str((const char *) p)
                : *d == 'p' ? kai_foreign(p)
                : kai_ffi_load(d + 1, p, sym);
    return nullable ? kai_ffi_some(v) : v;
}

static void kai_ffi_store(const char *d, void *slot, KaiValue *v, KaiFfiBlock *root,
                          const char *sym);

static void kai_ffi_store_struct(const char *d, char *base, KaiValue *v, KaiFfiBlock *root,
                                 const char *sym) {
    size_t off = 0;
    int i = 0;
    for (const char *p = kai_ffi_fields(d); *p != '}'; i++) {
        const char *colon = strchr(p, ':');
        size_t fs, fa;
        const char *end = kai_ffi_layout(colon + 1, &fs, &fa);
        off = kai_ffi_align_up(off, fa);
        kai_ffi_store(colon + 1, base + off, kai_op_field_borrow_at(v, i), root, sym);
        off += fs;
        p = end + 1;
    }
}

static void kai_ffi_store_bytes(const char *d, unsigned char *dst, KaiValue *v,
                                const char *sym) {
    int64_t n = (int64_t) strtoul(d + 1, NULL, 10);
    if (v->as.vec.len != n) {
        char what[96];
        snprintf(what, sizeof what, "a [U8; %lld] field holds %lld bytes",
                 (long long) n, (long long) v->as.vec.len);
        kai_ffi_trap(sym, what);
    }
    for (int64_t i = 0; i < n; i++) dst[i] = kai_vec_get_impl(v, i)->as.byte_val;
}

/* The C pointer for a nullable-or-not `t`, `p` or `*S` value; a struct is
 * copied into a block of `root` (or a new root when there is none). */
static void *kai_ffi_pointer(const char *d, KaiValue *v, KaiFfiBlock *root, const char *sym) {
    if (*d == '?') {
        if (v->variant_tag == 1) return NULL;
        v = kai_var_slots(v)[0].ptr;
        d++;
    }
    if (*d == 't') return (void *) v->as.s.bytes;
    if (*d == 'p') return kai_foreign_ptr(v);
    size_t size, align;
    kai_ffi_layout(d + 1, &size, &align);
    void *cell = kai_ffi_block(root, d + 1, size);
    kai_ffi_store(d + 1, cell, v, root ? root : (KaiFfiBlock *) cell - 1, sym);
    return cell;
}

#define KAI_FFI_WRITE(T, expr) do { T x_ = (T) (expr); memcpy(slot, &x_, sizeof x_); } while (0)

/* Writes the borrowed value `v` into the C slot at `slot`. */
static void kai_ffi_store(const char *d, void *slot, KaiValue *v, KaiFfiBlock *root,
                          const char *sym) {
    switch (*d) {
        case 'b': KAI_FFI_WRITE(int8_t, kai_intf(v)); return;
        case 'B': KAI_FFI_WRITE(uint8_t, kai_intf(v)); return;
        case 'h': KAI_FFI_WRITE(int16_t, kai_intf(v)); return;
        case 'H': KAI_FFI_WRITE(uint16_t, kai_intf(v)); return;
        case 'w': KAI_FFI_WRITE(int32_t, kai_intf(v)); return;
        case 'W': KAI_FFI_WRITE(uint32_t, kai_intf(v)); return;
        case 'q': case 'n': KAI_FFI_WRITE(int64_t, kai_intf(v)); return;
        case 'Q': KAI_FFI_WRITE(uint64_t, kai_intf(v)); return;
        case 'z': KAI_FFI_WRITE(size_t, kai_intf(v)); return;
        case 'Z': KAI_FFI_WRITE(ptrdiff_t, kai_intf(v)); return;
        case 'f': KAI_FFI_WRITE(float, v->as.r); return;
        case 'a': kai_ffi_store_bytes(d, (unsigned char *) slot, v, sym); return;
        case '{': kai_ffi_store_struct(d, (char *) slot, v, root, sym); return;
        default: break;
    }
    void *p = kai_ffi_pointer(d, v, root, sym);
    memcpy(slot, &p, sizeof p);
}
#endif

/* The pointer to pass for a boundary parameter; `v` stays owned by the caller
 * and must outlive the call. */
KAI_SCHED_FN void *kai_ffi_arg(const char *d, KaiValue *v, const char *sym)
#if KAI_SCHED_DECL_ONLY
;
#else
{
    return kai_ffi_pointer(d, v, NULL, sym);
}
#endif

/* Traps if C wrote past a struct copy behind the argument `p`. */
KAI_SCHED_FN void kai_ffi_arg_check(const char *d, const void *p, const char *sym)
#if KAI_SCHED_DECL_ONLY
;
#else
{
    if (*d == '?') d++;
    if (*d == '*' && p) kai_ffi_check_blocks(p, sym, "a `CPtr` argument");
}
#endif

KAI_SCHED_FN void kai_ffi_arg_done(const char *d, void *p)
#if KAI_SCHED_DECL_ONLY
;
#else
{
    if (*d == '?') d++;
    if (*d == '*' && p) kai_ffi_block_free(p);
}
#endif

/* The value of a pointer C returned. */
KAI_SCHED_FN KaiValue *kai_ffi_ret(const char *d, const void *raw, const char *sym)
#if KAI_SCHED_DECL_ONLY
;
#else
{
    return kai_ffi_load(d, &raw, sym);
}
#endif

/* A zeroed slot for an out-parameter. */
KAI_SCHED_FN void *kai_ffi_out(const char *d)
#if KAI_SCHED_DECL_ONLY
;
#else
{
    size_t size, align;
    kai_ffi_layout(d, &size, &align);
    return kai_ffi_block(NULL, d, size);
}
#endif

/* Traps if C wrote past the out slot. */
KAI_SCHED_FN void kai_ffi_out_check(const void *cell, const char *sym)
#if KAI_SCHED_DECL_ONLY
;
#else
{
    kai_ffi_check_blocks(cell, sym, "an `out` slot");
}
#endif

/* The value C left in an out slot. Free the slot only after every value of the
 * call is loaded: one may point into another. */
KAI_SCHED_FN KaiValue *kai_ffi_out_load(const char *d, const void *cell, const char *sym)
#if KAI_SCHED_DECL_ONLY
;
#else
{
    return kai_ffi_load(d, cell, sym);
}
#endif

KAI_SCHED_FN void kai_ffi_out_done(void *cell)
#if KAI_SCHED_DECL_ONLY
;
#else
{
    kai_ffi_block_free(cell);
}
#endif

/* The first `len` bytes at the handle's address, copied. The length is trusted:
 * it is what the C library reports for the buffer. */
KAI_SCHED_FN KaiValue *kai_ffi_copy_bytes(KaiValue *buf, KaiValue *len)
#if KAI_SCHED_DECL_ONLY
;
#else
{
    const unsigned char *p = (const unsigned char *) kai_foreign_ptr(buf);
    int64_t n = kai_intf(len);
    kai_decref(buf);
    kai_decref(len);
    if (n < 0) kai_ffi_trap("copy_bytes", "negative length");
    if (!p && n > 0) kai_ffi_trap("copy_bytes", "NULL buffer");
    KaiValue *v = kai_vec_reserve_impl(n);
    for (int64_t i = 0; i < n; i++) v = kai_vec_push_impl(v, kai_byte(p[i]));
    return v;
}
#endif

/* Gives the handle `v` is, or holds under `Some`, the C destructor its last
 * reference runs. The box is fresh, so its count is still one. */
KAI_SCHED_FN void kai_ffi_own(KaiValue *v, void (*drop)(void *))
#if KAI_SCHED_DECL_ONLY
;
#else
{
    if (v->tag != KAI_FOREIGN) {
        if (v->variant_tag != 0) return;
        v = kai_var_slots(v)[0].ptr;
    }
    v->as.foreign.drop = drop;
    kai_rc_make_atomic(v);
}
#endif

/* The C entry of the exported function the closure `fn` is; `pairs` holds a
 * thunk and its C entry for each export the argument may name. */
KAI_SCHED_FN void *kai_ffi_callback(KaiValue *fn, void *const *pairs, int32_t n, const char *sym)
#if KAI_SCHED_DECL_ONLY
;
#else
{
    if (fn->tag == KAI_CLOSURE)
        for (int32_t i = 0; i < n; i++)
            if ((void *) fn->as.clo.fn == pairs[2 * i]) return pairs[2 * i + 1];
    kai_ffi_trap(sym, "a callback is not an exported `extern \"C\" fn`");
    return NULL;
}
#endif

/* The C return and out values of one call: alone, or as a tuple of 2..4. */
KAI_SCHED_FN KaiValue *kai_ffi_results(int n, KaiValue **xs)
#if KAI_SCHED_DECL_ONLY
;
#else
{
    static const char *names[] = { "fst", "snd", "trd", "frt" };
    if (n == 1) return xs[0];
    return kai_rec_stamp(kai_record(n, xs, names), 18 + n);
}
#endif
