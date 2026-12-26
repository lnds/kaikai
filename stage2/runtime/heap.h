/* Fragment of runtime.h; include runtime.h, never this file. */

/* A constructor's name and per-slot kind bits live in a process-wide
 * table indexed by tag, not in the node. A tag is recorded the first time
 * it is constructed, on whichever thread gets there first.
 *
 * The table spans the whole tag space (`variant_tag` is a uint16_t), so it
 * never grows or moves. Each field is one atomic word and every store to
 * it writes the same value, so relaxed ordering suffices. Tags are hashed
 * across the span: name and mask share an entry so a tag touches one page. */
#define KAI_VARIANT_TAG_SPACE 65536
#define KAI_SLOTMASK_RECORDED (UINT64_C(1) << 32)
typedef struct {
    _Atomic(const char *) name;
    _Atomic uint64_t      mask;   /* KAI_SLOTMASK_RECORDED | mask once recorded */
} KaiCtorMeta;
#if defined(KAI_SEPARATE_COMPILATION)
extern KaiCtorMeta kai_ctor_meta[KAI_VARIANT_TAG_SPACE];
#  if defined(KAI_RUNTIME_OWNER)
KaiCtorMeta kai_ctor_meta[KAI_VARIANT_TAG_SPACE];
#  endif
#else
static KaiCtorMeta kai_ctor_meta[KAI_VARIANT_TAG_SPACE];
#endif

static inline int kai_variant_tag_in_space(int32_t tag) {
    return (uint32_t) tag < KAI_VARIANT_TAG_SPACE;
}

static void kai_varname_register(int32_t tag, const char *name) {
    if (!kai_variant_tag_in_space(tag) || name == NULL) return;
    if (atomic_load_explicit(&kai_ctor_meta[tag].name, memory_order_relaxed) == NULL) {
        atomic_store_explicit(&kai_ctor_meta[tag].name, name, memory_order_relaxed);
    }
}

static const char *kai_variant_name_of(int32_t tag) {
    if (!kai_variant_tag_in_space(tag)) return "";
    const char *name = atomic_load_explicit(&kai_ctor_meta[tag].name, memory_order_relaxed);
    return name != NULL ? name : "";
}

/* The first mask recorded for a tag wins. The recorded bit and the mask
 * share a word so a thread that sees the tag as recorded sees its mask. */
static void kai_slotmask_register(int32_t tag, uint32_t mask) {
    if (!kai_variant_tag_in_space(tag)) return;
    if (atomic_load_explicit(&kai_ctor_meta[tag].mask, memory_order_relaxed) == 0) {
        atomic_store_explicit(&kai_ctor_meta[tag].mask, KAI_SLOTMASK_RECORDED | mask,
                              memory_order_relaxed);
    }
}

/* A tag never recorded reads as 0: every slot a pointer. */
static uint32_t kai_slot_mask_of(int32_t tag) {
    if (!kai_variant_tag_in_space(tag)) return 0;
    return (uint32_t) atomic_load_explicit(&kai_ctor_meta[tag].mask, memory_order_relaxed);
}

/* ---------- record field-name arrays ----------
 *
 * A record cell points at a name array that outlives it. Emitted code caches
 * the canonical array per site; callers with transient arrays go through the
 * intern table: lock-free chains, entries never freed, equality by content. */
typedef struct KaiNamesEntry {
    struct KaiNamesEntry *next;
    int32_t               n;
    const char           *names[];
} KaiNamesEntry;

#define KAI_NAMES_BUCKETS 4096
static _Atomic(KaiNamesEntry *) kai_names_buckets[KAI_NAMES_BUCKETS];

static uint32_t kai_names_hash(int n, const char **names) {
    uint32_t h = 2166136261u ^ (uint32_t) n;
    for (int i = 0; i < n; ++i)
        for (const char *c = names[i]; *c; ++c) h = (h ^ (uint8_t) *c) * 16777619u;
    return h;
}

static int kai_names_equal(const KaiNamesEntry *e, int n, const char **names) {
    if (e->n != n) return 0;
    for (int i = 0; i < n; ++i)
        if (e->names[i] != names[i] && strcmp(e->names[i], names[i]) != 0) return 0;
    return 1;
}

static const char **kai_names_intern(int n, const char **names) {
    if (n == 0) return NULL;
    _Atomic(KaiNamesEntry *) *bucket = &kai_names_buckets[kai_names_hash(n, names) % KAI_NAMES_BUCKETS];
    KaiNamesEntry *head = atomic_load_explicit(bucket, memory_order_acquire);
    KaiNamesEntry *fresh = NULL;
    for (;;) {
        for (KaiNamesEntry *e = head; e; e = e->next)
            if (kai_names_equal(e, n, names)) { free(fresh); return e->names; }
        if (!fresh) {
            fresh = (KaiNamesEntry *) malloc(sizeof(KaiNamesEntry) + (size_t) n * sizeof(char *));
            if (!fresh) { kai_eprintf("kai: out of memory\n"); kai_exit(1); }
            fresh->n = n;
            for (int i = 0; i < n; ++i) fresh->names[i] = names[i];
        }
        fresh->next = head;
        if (atomic_compare_exchange_weak_explicit(bucket, &head, fresh,
                memory_order_release, memory_order_acquire))
            return fresh->names;
    }
}

/* The canonical array of a construction site: `*site` caches the intern. */
static inline const char **kai_names_site(const char ***site, int n, const char **names) {
    const char **p = __atomic_load_n(site, __ATOMIC_RELAXED);
    if (__builtin_expect(p != NULL, 1)) return p;
    p = kai_names_intern(n, names);
    __atomic_store_n(site, p, __ATOMIC_RELAXED);
    return p;
}

/* ---------- KAI_MAX_HEAP: process heap ceiling (host containment) ----------
 *
 * Caps the live committed heap so a runaway aborts clean instead of dragging
 * the host into an OOM hang (on macOS the RAM compressor masks exhaustion;
 * RLIMIT_AS / `ulimit -v` are no-ops, so there is no OS ceiling at all).
 * Set `KAI_MAX_HEAP` to a byte count or a k/m/g-suffixed size (e.g. `4g`).
 * Unset/empty/unparseable -> no cap: every grow point is one flag test and
 * nothing is accounted.
 *
 * The counter is one process-wide atomic. Slabs stay committed once taken, so
 * they only add. Cells and arena chunks add their nominal size when taken from
 * libc and subtract it when returned; a cell in the pool is still taken.
 * String, array and vec payloads are plain malloc blocks: they add on
 * allocation and subtract on free, by the allocator's own usable size so a
 * block always credits what it charged. */
#if defined(KAI_SEPARATE_COMPILATION)
extern size_t kai_heap_cap;
extern size_t kai_heap_live;
#  if defined(KAI_RUNTIME_OWNER)
size_t kai_heap_cap  = 0;   /* 0 = no cap */
size_t kai_heap_live = 0;
#  endif
#else
static size_t kai_heap_cap  = 0;
static size_t kai_heap_live = 0;
#endif

/* Declared here rather than included: the allocator headers cost more to
 * parse than the whole declaration. */
#if defined(__APPLE__)
extern size_t malloc_size(const void *ptr);
#  define kai_heap_usable(p) malloc_size(p)
#else
extern size_t malloc_usable_size(void *ptr);
#  define kai_heap_usable(p) malloc_usable_size(p)
#endif

#if !defined(KAI_SEPARATE_COMPILATION) || defined(KAI_RUNTIME_OWNER)
__attribute__((constructor)) static void kai_heap_cap_init(void) {
    const char *raw = getenv("KAI_MAX_HEAP");
    if (!raw || !*raw) return;
    char *end = NULL;
    unsigned long long n = strtoull(raw, &end, 10);
    unsigned long long mul = 1;
    if (end && *end) {
        switch (*end) {
            case 'k': case 'K': mul = 1024ULL; break;
            case 'm': case 'M': mul = 1024ULL * 1024ULL; break;
            case 'g': case 'G': mul = 1024ULL * 1024ULL * 1024ULL; break;
            default: mul = 0; break;   /* junk suffix -> no cap */
        }
        if (mul && end[1]) mul = 0;    /* trailing junk after suffix -> no cap */
    }
    if (mul && n > 0 && n <= (unsigned long long) ((size_t) -1) / mul) {
        kai_heap_cap = (size_t) (n * mul);
    }
}
#endif

__attribute__((noinline, cold))
KAI_RT_SHARED void kai_heap_charge_slow(size_t sz) {
    size_t used = __atomic_add_fetch(&kai_heap_live, sz, __ATOMIC_RELAXED);
    if (used > kai_heap_cap) {
        kai_eprintf(
            "kai: heap limit exceeded (KAI_MAX_HEAP=%s, used %zu bytes)\n",
            getenv("KAI_MAX_HEAP"), used - sz);
        kai_exit(1);
    }
}

__attribute__((noinline, cold))
KAI_RT_SHARED void kai_heap_credit_slow(size_t sz) {
    size_t cur = __atomic_load_n(&kai_heap_live, __ATOMIC_RELAXED);
    size_t next;
    do { next = cur > sz ? cur - sz : 0; }
    while (!__atomic_compare_exchange_n(&kai_heap_live, &cur, next, 1,
                                        __ATOMIC_RELAXED, __ATOMIC_RELAXED));
}

static inline void kai_heap_charge(size_t sz) {
    if (__builtin_expect(kai_heap_cap != 0, 0)) kai_heap_charge_slow(sz);
}

static inline void kai_heap_credit(size_t sz) {
    if (__builtin_expect(kai_heap_cap != 0, 0)) kai_heap_credit_slow(sz);
}

/* Return a cell-sized block to libc. */
static inline void kai_cell_free(void *cell) {
    kai_heap_credit(sizeof(KaiValue));
    free(cell);
}

/* The capped paths stay out of line so the uncapped one is a flag test
 * and a libc call at every payload site. */
__attribute__((noinline, cold))
KAI_RT_SHARED void *kai_heap_malloc_capped(size_t sz) {
    kai_heap_charge_slow(sz);
    void *p = malloc(sz);
    if (!p) { kai_eprintf("kai: out of memory\n"); kai_exit(1); }
    size_t usable = kai_heap_usable(p);
    if (usable > sz) __atomic_add_fetch(&kai_heap_live, usable - sz, __ATOMIC_RELAXED);
    return p;
}

__attribute__((noinline, cold))
KAI_RT_SHARED void *kai_heap_realloc_capped(void *ptr, size_t old_sz, size_t new_sz) {
    size_t old_usable = ptr ? kai_heap_usable(ptr) : 0;
    if (new_sz > old_sz) kai_heap_charge_slow(new_sz - old_sz);
    void *p = realloc(ptr, new_sz);
    if (!p) { kai_eprintf("kai: out of memory\n"); kai_exit(1); }
    size_t new_usable = kai_heap_usable(p);
    size_t charged = new_sz > old_sz ? old_usable + (new_sz - old_sz) : old_usable;
    if (new_usable > charged) __atomic_add_fetch(&kai_heap_live, new_usable - charged, __ATOMIC_RELAXED);
    else if (new_usable < charged) kai_heap_credit_slow(charged - new_usable);
    return p;
}

/* malloc that charges the payload against the ceiling and folds in the OOM
 * check shared by every value-heap allocation. */
static void *kai_heap_malloc(size_t sz) {
    if (__builtin_expect(kai_heap_cap != 0, 0)) return kai_heap_malloc_capped(sz);
    void *p = malloc(sz);
    if (!p) { kai_eprintf("kai: out of memory\n"); kai_exit(1); }
    return p;
}

__attribute__((noinline, cold))
KAI_RT_SHARED void kai_heap_free_capped(void *p) {
    if (p) kai_heap_credit_slow(kai_heap_usable(p));
    free(p);
}

static void kai_heap_free(void *p) {
    if (__builtin_expect(kai_heap_cap != 0, 0)) { kai_heap_free_capped(p); return; }
    free(p);
}

static void *kai_heap_realloc(void *ptr, size_t old_sz, size_t new_sz) {
    if (__builtin_expect(kai_heap_cap != 0, 0)) return kai_heap_realloc_capped(ptr, old_sz, new_sz);
    void *p = realloc(ptr, new_sz);
    if (!p) { kai_eprintf("kai: out of memory\n"); kai_exit(1); }
    return p;
}

#ifdef KAI_TRACE_RC
static void kai_slab_register_teardown(void) {}
static KaiValue *kai_alloc_traced(KaiTag tag, void *site) {
#else
/* Fixed-size cell free-list (Koka/mimalloc model): every KaiValue is the same
 * size, so a freed cell can host the next allocation without a malloc/free
 * round-trip. Bounded so a transient spike does not pin memory forever.
 *
 * Disabled under KAI_TRACE_RC: that mode poisons freed cells and relies on
 * exact malloc/free pairing for leak attribution. */
#if !defined(KAI_TRACE_RC) && !defined(KAI_NO_CELL_POOL)
#define KAI_CELL_POOL_ACTIVE 1
/* Cap sized for the functional-rebuild working set: a cap below the peak
 * free-list depth spills to libc. Beyond it we fall through to malloc/free. */
#define KAI_CELL_POOL_CAP 1048576
/* The pool is a TLS POINTER, not a TLS array: an array joins the TLS image,
 * which the thread runtime zero-materialises at thread creation, so its
 * megabytes would be resident in every thread. The backing store is calloc'd
 * on first push. Separate compilation: every TU sees the `extern` pointer; the
 * owner TU defines it and the index counter. */
#if defined(KAI_SEPARATE_COMPILATION)
extern KAI_TLS KaiValue **kai_cell_pool;
extern KAI_TLS int kai_cell_pool_n;
#  if defined(KAI_RUNTIME_OWNER)
KAI_TLS KaiValue **kai_cell_pool = NULL;
KAI_TLS int kai_cell_pool_n = 0;
#  endif
#else
static KAI_TLS KaiValue **kai_cell_pool = NULL;
static KAI_TLS int kai_cell_pool_n = 0;
#endif

/* Variant blocks (header + n inline slots in one allocation) are recycled
 * through free lists keyed by arity, so reuse is size-matched by
 * construction. */
#define KAI_VAR_BLOCK_POOL_MAXN 255   /* every arity var_n_args can hold */
/* Per-arity free list of whole variant blocks, threaded through the dead
 * blocks themselves: a freed block's first word holds the next one. It has
 * no cap, because a block is slab memory that cannot go back to libc; a
 * capped pool would strand every block past the cap. The allocator
 * rewrites the whole header of a block it hands out. */
/* The block free lists and the current slab's bump state share one
 * thread-local record, so a take resolves a single TLS address. */
typedef struct {
    char *slab_cur;   /* current slab base */
    size_t slab_off;  /* bump offset into the current slab */
    KaiValue *free_head[KAI_VAR_BLOCK_POOL_MAXN + 1];
} KaiBlockHeap;
#if defined(KAI_SEPARATE_COMPILATION)
extern KAI_TLS KaiBlockHeap kai_bheap;
#  if defined(KAI_RUNTIME_OWNER)
KAI_TLS KaiBlockHeap kai_bheap;
#  endif
#else
static KAI_TLS KaiBlockHeap kai_bheap;
#endif

/* calloc the pool's table on first push; a failure degrades to "no pool" (the
 * caller falls through to libc malloc/free). */
static inline int kai_cell_pool_ensure(void) {
    if (!kai_cell_pool) {
        kai_cell_pool = (KaiValue **) calloc(KAI_CELL_POOL_CAP, sizeof(KaiValue *));
    }
    return kai_cell_pool != NULL;
}

/* Free-list pool ops routed through noinline accessors: the pool base and
 * index are thread-local, so their addresses must be materialised and consumed
 * inside one activation. Inlined into an emitted kaikai frame that spans a
 * park, the optimiser could hoist the slot address across the swap and let a
 * work-stolen fiber push a freed cell onto — or pop from — the parking
 * thread's free list, corrupting the heap. Out of line the slot is re-resolved
 * on whatever thread now runs. Each returns/takes only the value, never a slot
 * address, so nothing escapes the frame. */
__attribute__((noinline))
KAI_RT_SHARED KaiValue *kai_cell_pool_pop(void) {
    if (kai_cell_pool_n > 0) return kai_cell_pool[--kai_cell_pool_n];
    return NULL;
}
__attribute__((noinline))
KAI_RT_SHARED int kai_cell_pool_push(KaiValue *v) {
    if (kai_cell_pool_n < KAI_CELL_POOL_CAP && kai_cell_pool_ensure()) {
        kai_cell_pool[kai_cell_pool_n++] = v;
        return 1;
    }
    return 0;
}
/* A pool this small is not worth trimming. */
#ifndef KAI_CELL_POOL_TRIM_MIN
#define KAI_CELL_POOL_TRIM_MIN 4096
#endif
__attribute__((noinline))
KAI_RT_SHARED int kai_cell_pool_trimmable(void) {
    return kai_cell_pool_n > KAI_CELL_POOL_TRIM_MIN;
}
/* Ask the allocator to hand freed pages back to the OS. */
__attribute__((noinline))
KAI_RT_SHARED void kai_cell_pool_relief(void) {
#if defined(__APPLE__)
    malloc_zone_pressure_relief(NULL, 0);
#elif defined(__GLIBC__)
    malloc_trim(0);
#endif
}
/* Return the whole pool, cells and table, to libc; the next push re-creates
 * the table lazily. */
__attribute__((noinline))
KAI_RT_SHARED void kai_cell_pool_release(void) {
    if (!kai_cell_pool) return;
    kai_heap_credit((size_t) kai_cell_pool_n * sizeof(KaiValue));
    while (kai_cell_pool_n > 0) free(kai_cell_pool[--kai_cell_pool_n]);
    free(kai_cell_pool);
    kai_cell_pool = NULL;
}
/* Release the pool and ask the allocator to hand the freed pages to the OS. */
__attribute__((noinline))
KAI_RT_SHARED void kai_cell_pool_trim(void) {
    if (!kai_cell_pool) return;
#ifdef KAI_CELL_POOL_TRACE
    fprintf(stderr, "cell-pool-trim %d\n", kai_cell_pool_n);
#endif
    kai_cell_pool_release();
    kai_cell_pool_relief();
}

/* Ticked by a thread that never parks (a main thread driving a foreign event
 * loop, a foreign thread calling in): a pool that stays trimmable across the
 * idle span is returned. */
#define KAI_CELL_POOL_IDLE_NS 50000000L
#if defined(KAI_SEPARATE_COMPILATION)
extern KAI_TLS int64_t kai_cell_pool_since;
#  if defined(KAI_RUNTIME_OWNER)
KAI_TLS int64_t kai_cell_pool_since = 0;
#  endif
#else
static KAI_TLS int64_t kai_cell_pool_since = 0;
#endif
__attribute__((noinline))
KAI_RT_SHARED void kai_cell_pool_tick(void) {
    if (kai_cell_pool_n <= KAI_CELL_POOL_TRIM_MIN) { kai_cell_pool_since = 0; return; }
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    int64_t now = (int64_t) t.tv_sec * 1000000000L + t.tv_nsec;
    if (kai_cell_pool_since == 0) { kai_cell_pool_since = now; return; }
    if (now - kai_cell_pool_since >= KAI_CELL_POOL_IDLE_NS) {
        kai_cell_pool_trim();
        kai_cell_pool_since = 0;
    }
}
__attribute__((noinline))
KAI_RT_SHARED void kai_var_block_pool_push(KaiValue *v, int n) {
    KaiBlockHeap *h = &kai_bheap;
    *(KaiValue **) v = h->free_head[n];
    h->free_head[n] = v;
}

/* ---------- variant-block slab allocator ----------
 *
 * EVERY variant block is bump-allocated (8-aligned) from a malloc'd slab, so
 * it is a slab-interior pointer and NEVER passed to libc free(): a freed block
 * goes to its arity's free list. kai_slab_teardown (atexit) frees the slabs so
 * ASAN sees still-reachable == 0. */
#define KAI_SLAB_SIZE (256u * 1024u)   /* 256 KiB per slab */
/* One shared slab allocator across a separate-compilation build: the native-
 * modular merge inlines slab-touching helpers into partitions, so the slab
 * state must be ONE instance (external, owner-defined) — a per-partition copy
 * would bump-allocate into disjoint slabs. */
#if defined(KAI_SEPARATE_COMPILATION)
extern KAI_TLS char **kai_slab_list;
extern KAI_TLS int    kai_slab_count;
extern KAI_TLS int    kai_slab_cap;
extern KAI_TLS int    kai_slab_atexit;
#  if defined(KAI_RUNTIME_OWNER)
KAI_TLS char **kai_slab_list   = NULL;
KAI_TLS int    kai_slab_count  = 0;
KAI_TLS int    kai_slab_cap    = 0;
KAI_TLS int    kai_slab_atexit = 0;
#  endif
#else
static KAI_TLS char **kai_slab_list   = NULL;  /* all slabs, for teardown */
static KAI_TLS int    kai_slab_count  = 0;
static KAI_TLS int    kai_slab_cap    = 0;
static KAI_TLS int    kai_slab_atexit = 0;
#endif

/* noinline: the slab bump state (cur/off/list/count/cap) is thread-local, so
 * both functions must keep the slot address inside one activation — inlined
 * into a park-spanning frame the optimiser could carry it across the swap and
 * bump-allocate into, or free, the parking thread's slabs after a work-steal. */
__attribute__((noinline))
KAI_RT_SHARED void kai_slab_teardown(void) {
    if (kai_nthreads > 1) return;
    for (int i = 0; i < kai_slab_count; ++i) free(kai_slab_list[i]);
    free(kai_slab_list);
    kai_slab_list = NULL; kai_slab_count = 0; kai_slab_cap = 0;
    kai_bheap.slab_cur = NULL; kai_bheap.slab_off = 0;
}

/* The exit reports still read slab values, so the teardown must be the
 * first atexit registered: LIFO runs it last. */
static void kai_slab_register_teardown(void) {
    if (!kai_slab_atexit) { atexit(kai_slab_teardown); kai_slab_atexit = 1; }
}

__attribute__((noinline))
KAI_RT_SHARED void *kai_slab_alloc(size_t sz) {
    sz = (sz + 7u) & ~(size_t) 7u;            /* 8-byte align */
    if (sz > KAI_SLAB_SIZE) return kai_heap_malloc(sz); /* oversized: standalone (never freed individually either) */
    KaiBlockHeap *h = &kai_bheap;
    if (!h->slab_cur || h->slab_off + sz > KAI_SLAB_SIZE) {
        kai_heap_charge(KAI_SLAB_SIZE);
        char *slab = (char *) malloc(KAI_SLAB_SIZE);
        if (!slab) { kai_eprintf("kai: out of memory (slab)\n"); kai_exit(1); }
        if (kai_slab_count == kai_slab_cap) {
            int ncap = kai_slab_cap == 0 ? 64 : kai_slab_cap * 2;
            kai_slab_list = (char **) realloc(kai_slab_list, (size_t) ncap * sizeof(char *));
            if (!kai_slab_list) { kai_eprintf("kai: out of memory (slab)\n"); kai_exit(1); }
            kai_slab_cap = ncap;
        }
        kai_slab_list[kai_slab_count++] = slab;
        h->slab_cur = slab;
        h->slab_off = 0;
        /* At N>1 a variant block allocated on this thread's slab can
         * migrate (with a cross-thread message copy) into another
         * thread's block pool and be reused there, so a per-thread slab
         * free at exit would pull the ground out from under a live block
         * on another thread. Under M:N the OS reclaims all slabs at
         * process exit instead; the teardown (whose only purpose is a
         * clean ASAN "0 still-reachable" at N=1) does nothing. */
        if (kai_nthreads <= 1) kai_slab_register_teardown();
    }
    void *p = h->slab_cur + h->slab_off;
    h->slab_off += sz;
    return p;
}

#else
static void kai_slab_register_teardown(void) {}
#endif

KAI_RT_SHARED KaiValue *kai_alloc(KaiTag tag) {
#endif
#ifdef KAI_CELL_POOL_ACTIVE
    KaiValue *v = kai_cell_pool_pop();
    if (v) {
        /* Zero the struct so callers see calloc-equivalent state (the
         * union, slots ptr, etc. must start clean). */
        memset(v, 0, sizeof(KaiValue));
    } else {
        kai_heap_charge(sizeof(KaiValue));
        v = (KaiValue *) calloc(1, sizeof(KaiValue));
    }
#else
    kai_heap_charge(sizeof(KaiValue));
    KaiValue *v = (KaiValue *) calloc(1, sizeof(KaiValue));
#endif
    if (!v) { kai_eprintf("kai: out of memory\n"); kai_exit(1); }
    v->rc = 1;
    v->tag = (uint8_t) tag;
    /* trace */
    kai_rc_count_alloc((int) tag);
#ifdef KAI_TRACE_RC
    v->alloc_site = site;
    kai_rc_site_record_alloc(site, (int32_t) tag);
    kai_rc_site_register_once();
    kai_rc_history_log(v, /* op=alloc */ 0, (int32_t) tag);
#endif
    return v;
}

#ifdef KAI_TRACE_RC
/* Macro shim: every call to kai_alloc(tag) inside a wrapper captures
 * the wrapper's caller (the real emit site) via
 * __builtin_return_address(0). Wrappers must be marked
 * KAI_RC_NOINLINE for this to point at the right frame. */
#define kai_alloc(tag) kai_alloc_traced((tag), __builtin_return_address(0))
#endif

/* Byte size of a variant block holding `n` inline slots. */
static inline size_t kai_var_block_size(int n) {
    /* Slots overlap the union at `offsetof(KaiValue, as)`, so the block is the
     * header up to `as` plus n slots, not sizeof(KaiValue) + n slots. */
    size_t base = offsetof(KaiValue, as);
    size_t sz = base + (size_t) n * sizeof(KaiVarSlot);
#ifndef KAI_CELL_POOL_ACTIVE
    /* Diagnostic builds (trace/profile/no-pool) malloc each block
     * individually and generic paths touch the cell through KaiValue*;
     * honour the documented floor so those accesses stay in bounds. */
    if (sz < sizeof(KaiValue)) sz = sizeof(KaiValue);
#endif
    return sz;
}

#ifdef KAI_CELL_POOL_ACTIVE
/* A block for `n` slots: the arity's free list, else a bump of the current
 * slab, else a new slab. noinline for the same reason as the pool ops. */
__attribute__((noinline))
KAI_RT_SHARED KaiValue *kai_var_block_take(int n) {
    KaiBlockHeap *h = &kai_bheap;
    if (n >= 0 && n <= KAI_VAR_BLOCK_POOL_MAXN) {
        KaiValue *v = h->free_head[n];
        if (v) {
            h->free_head[n] = *(KaiValue **) v;
            return v;
        }
    }
    size_t sz = (kai_var_block_size(n) + 7u) & ~(size_t) 7u;
    if (h->slab_cur && h->slab_off + sz <= KAI_SLAB_SIZE) {
        void *p = h->slab_cur + h->slab_off;
        h->slab_off += sz;
        return (KaiValue *) p;
    }
    return (KaiValue *) kai_slab_alloc(sz);
}
#endif

/* Allocate a KAI_VARIANT block with `n` payload slots inline. Mirrors
 * kai_alloc's bookkeeping but draws from the per-arity block lists, not the
 * cell pool. */
#ifdef KAI_TRACE_RC
static KaiValue *kai_alloc_var_traced(int n, void *site) {
#else
static KaiValue *kai_alloc_var(int n) {
#endif
    KaiValue *v;
    size_t bsz = kai_var_block_size(n);
#ifdef KAI_CELL_POOL_ACTIVE
    v = kai_var_block_take(n);
    memset(v, 0, bsz);
#else
    /* No cell pool (KAI_TRACE_RC / KAI_NO_CELL_POOL):
     * the slab allocator lives inside the cell-pool block, so fall back
     * to a plain libc allocation. kai_var_block_free's matching #else
     * calls free() on it. */
    kai_heap_charge(bsz);
    v = (KaiValue *) calloc(1, bsz);
#endif
    if (!v) { kai_eprintf("kai: out of memory\n"); kai_exit(1); }
    v->rc = 1;
    v->tag = (uint8_t) KAI_VARIANT;
    kai_rc_count_alloc((int) KAI_VARIANT);
#ifdef KAI_TRACE_RC
    v->alloc_site = site;
    kai_rc_site_record_alloc(site, (int32_t) KAI_VARIANT);
    kai_rc_site_register_once();
    kai_rc_history_log(v, /* op=alloc */ 0, (int32_t) KAI_VARIANT);
#endif
    return v;
}
#ifdef KAI_TRACE_RC
#define kai_alloc_var(n) kai_alloc_var_traced((n), __builtin_return_address(0))
#endif

/* No-zero variant block allocator: kai_alloc_var without the zero-init. The
 * slots are left indeterminate, so the caller must write all `n` before any
 * read. The header fields the runtime reads (rc, tag, var_n_args, variant_tag,
 * and alloc_site under tracing) are written here or by the caller. */
#ifdef KAI_TRACE_RC
static KaiValue *kai_alloc_var_nz_traced(int n, void *site) {
#else
static KaiValue *kai_alloc_var_nz(int n) {
#endif
    KaiValue *v;
#ifdef KAI_CELL_POOL_ACTIVE
    v = kai_var_block_take(n);
#else
    /* No cell pool: plain libc malloc (no-zero — caller fills slots);
     * kai_var_block_free's #else frees it. */
    kai_heap_charge(kai_var_block_size(n));
    v = (KaiValue *) malloc(kai_var_block_size(n));
#endif
    if (!v) { kai_eprintf("kai: out of memory\n"); kai_exit(1); }
    v->rc = 1;
    v->tag = (uint8_t) KAI_VARIANT;
    kai_rc_count_alloc((int) KAI_VARIANT);
#ifdef KAI_TRACE_RC
    v->alloc_site = site;
    kai_rc_site_record_alloc(site, (int32_t) KAI_VARIANT);
    kai_rc_site_register_once();
    kai_rc_history_log(v, /* op=alloc */ 0, (int32_t) KAI_VARIANT);
#endif
    return v;
}
#ifdef KAI_TRACE_RC
#define kai_alloc_var_nz(n) kai_alloc_var_nz_traced((n), __builtin_return_address(0))
#endif

/* A record for `n` fields: header, the two-slot prefix, then the slots,
 * uninitialised. One that fits a cell rides the trimmable cell pool; a wider
 * one is its own libc block, so a peak of records goes back to the OS either
 * way. The caller writes names, head tag, mask and every slot before the cell
 * is observed. */
#ifdef KAI_TRACE_RC
static KaiValue *kai_alloc_rec_traced(int n, void *site) {
#else
static KaiValue *kai_alloc_rec(int n) {
#endif
    int total = n + KAI_REC_PREFIX_SLOTS;
    if (n < 0 || n > KAI_REC_MAX_FIELDS) {
        kai_eprintf("kai: record with %d fields exceeds the %d-field limit\n", n, KAI_REC_MAX_FIELDS);
        kai_exit(1);
    }
    size_t bsz = offsetof(KaiValue, as) + (size_t) total * sizeof(KaiVarSlot);
    KaiValue *v;
    if (bsz <= sizeof(KaiValue)) {
#ifdef KAI_TRACE_RC
        v = kai_alloc_traced(KAI_RECORD, site);
#else
        v = kai_alloc(KAI_RECORD);
#endif
        v->var_n_args = (uint8_t) total;
        return v;
    }
    v = (KaiValue *) kai_heap_malloc(bsz);
    v->rc = 1;
    v->tag = (uint8_t) KAI_RECORD;
    v->var_n_args = (uint8_t) total;
    v->variant_tag = 0;
    kai_rc_count_alloc((int) KAI_RECORD);
#ifdef KAI_TRACE_RC
    v->alloc_site = site;
    kai_rc_site_record_alloc(site, (int32_t) KAI_RECORD);
    kai_rc_site_register_once();
    kai_rc_history_log(v, /* op=alloc */ 0, (int32_t) KAI_RECORD);
#endif
    return v;
}
#ifdef KAI_TRACE_RC
#define kai_alloc_rec(n) kai_alloc_rec_traced((n), __builtin_return_address(0))
#endif

/* Return a variant block to its arity's free list. Slab blocks are interior
 * pointers: never free() them. */
static void kai_var_block_free(KaiValue *v, int n) {
#ifdef KAI_CELL_POOL_ACTIVE
    kai_var_block_pool_push(v, n);
#else
    /* No cell pool: blocks come from plain malloc/calloc (kai_alloc_var
     * #else), so free them individually — no slab to reclaim them, and
     * dropping here would leak (visible under the KAI_TRACE_RC tier). */
    kai_heap_credit(kai_var_block_size(n));
    free(v);
#endif
}

/* The captures of a closure with more than one. Up to a cell's worth
 * of them are a cell of the cell pool, so building and dropping the
 * closure does not reach libc; a block of its own past that. Never a
 * slab block: a closure can outlive the slabs, read by the exit report. */
static inline KaiValue **kai_caps_alloc(int n) {
#ifdef KAI_CELL_POOL_ACTIVE
    if ((size_t) n * sizeof(KaiValue *) <= sizeof(KaiValue)) {
        KaiValue *cell = kai_cell_pool_pop();
        if (cell != NULL) return (KaiValue **) cell;
        kai_heap_charge(sizeof(KaiValue));
        cell = (KaiValue *) malloc(sizeof(KaiValue));
        if (!cell) { kai_eprintf("kai: out of memory\n"); kai_exit(1); }
        return (KaiValue **) cell;
    }
#endif
    return (KaiValue **) kai_heap_malloc((size_t) n * sizeof(KaiValue *));
}

static inline void kai_caps_free(KaiValue **caps, int n) {
#ifdef KAI_CELL_POOL_ACTIVE
    if ((size_t) n * sizeof(KaiValue *) <= sizeof(KaiValue)) {
        if (!kai_cell_pool_push((KaiValue *) caps)) kai_cell_free(caps);
        return;
    }
#endif
    kai_heap_free(caps);
}

/* Singletons for `unit`, `true`, `false` and `nil`. `rc = INT32_MAX` is the
 * saturation sentinel `kai_incref` / `kai_decref` skip, so a static is never
 * freed. */
/* Singletons are returned by address (kai_unit() = &kai_singleton_unit),
 * so their identity is observable: any pointer-equality fast path breaks if
 * two TUs each hold a private copy. One shared instance (owner defines,
 * others extern) keeps unit/true/false/nil pointer-identical across TUs. */
#if defined(KAI_SEPARATE_COMPILATION)
extern KaiValue kai_singleton_unit;
extern KaiValue kai_singleton_true;
extern KaiValue kai_singleton_false;
extern KaiValue kai_singleton_nil;
#  if defined(KAI_RUNTIME_OWNER)
KaiValue kai_singleton_unit  = { .rc = INT32_MAX, .tag = KAI_UNIT, .as = { .b = 0 } };
KaiValue kai_singleton_true  = { .rc = INT32_MAX, .tag = KAI_BOOL, .as = { .b = 1 } };
KaiValue kai_singleton_false = { .rc = INT32_MAX, .tag = KAI_BOOL, .as = { .b = 0 } };
KaiValue kai_singleton_nil   = { .rc = INT32_MAX, .tag = KAI_NIL,  .as = { .b = 0 } };
#  endif
#else
static KaiValue kai_singleton_unit  = { .rc = INT32_MAX, .tag = KAI_UNIT, .as = { .b = 0 } };
static KaiValue kai_singleton_true  = { .rc = INT32_MAX, .tag = KAI_BOOL, .as = { .b = 1 } };
static KaiValue kai_singleton_false = { .rc = INT32_MAX, .tag = KAI_BOOL, .as = { .b = 0 } };
static KaiValue kai_singleton_nil   = { .rc = INT32_MAX, .tag = KAI_NIL,  .as = { .b = 0 } };
#endif

/* Perceus regions: bump arena. A `region { ... }` block bump-allocates every
 * value built inside it and frees them all at once at the closing brace.
 *
 * An arena value carries `rc = INT32_MAX`, so incref/decref skip it and
 * kai_check_unique refuses reuse in place.
 *
 * Bulk free never walks the values, so it settles kai_rc_live_now with a
 * per-arena live count (`n_live`); kai_arena_alloc_total /
 * kai_arena_free_total in kai_rc_report() expose a value mistakenly
 * arena-allocated.
 *
 * Chunks are malloc'd, not mmap'd, for portability. The arena stack is per
 * thread (KAI_TLS), not per fiber: a region must not span a fiber switch. */

#define KAI_ARENA_CHUNK_BYTES (64 * 1024)
#define KAI_ARENA_ALIGN       16

typedef struct KaiArenaChunk {
    struct KaiArenaChunk *next;   /* grow-only singly-linked list */
    size_t                used;   /* bytes consumed in `data` */
    size_t                cap;    /* usable bytes in `data` */
    unsigned char        *data;   /* malloc-backed payload */
} KaiArenaChunk;

typedef struct KaiArena {
    KaiArenaChunk *head;          /* current (most-recently-grown) chunk */
    int64_t        n_live;        /* KaiValue headers stamped into this arena */
} KaiArena;

static size_t kai_arena_align_up(size_t n) {
    return (n + (KAI_ARENA_ALIGN - 1)) & ~((size_t) (KAI_ARENA_ALIGN - 1));
}

static KaiArenaChunk *kai_arena_chunk_new(size_t need) {
    size_t cap = KAI_ARENA_CHUNK_BYTES;
    if (need > cap) cap = need;               /* oversized single object */
    kai_heap_charge(sizeof(KaiArenaChunk) + cap);
    KaiArenaChunk *c = (KaiArenaChunk *) malloc(sizeof(KaiArenaChunk));
    if (!c) { kai_eprintf("kai: out of memory (arena chunk)\n"); kai_exit(1); }
    c->data = (unsigned char *) malloc(cap);
    if (!c->data) { kai_eprintf("kai: out of memory (arena data)\n"); kai_exit(1); }
    c->next = NULL;
    c->used = 0;
    c->cap  = cap;
    return c;
}

static void kai_arena_init(KaiArena *a) {
    a->head   = NULL;
    a->n_live = 0;
}

/* Raw aligned bump for interior storage (record `fields`, variant
 * `slots`, array `items`, KAI_STR `bytes`) so an aggregate built in a
 * region keeps ALL of its memory inside the arena — otherwise the
 * interior arrays would dangle on bulk free. Returns uninitialised
 * memory; the caller writes it. Not refcounted, not a KaiValue. */
static void *kai_arena_raw(KaiArena *a, size_t nbytes) {
    size_t need = kai_arena_align_up(nbytes ? nbytes : 1);
    if (!a->head || a->head->used + need > a->head->cap) {
        KaiArenaChunk *c = kai_arena_chunk_new(need);
        c->next = a->head;
        a->head = c;
    }
    void *p = a->head->data + a->head->used;
    a->head->used += need;
    return p;
}

/* Bump a KaiValue header into the arena, stamped with the immortal
 * sentinel so RC skips it. Mirrors kai_alloc's header init (rc, tag,
 * zeroed union) but never calls calloc/free and never touches the
 * per-value RC counters — only the dedicated arena counters. Live-now
 * is bumped so live_peak stays honest mid-region; kai_arena_free
 * subtracts the whole batch back. */
static KaiValue *kai_arena_alloc(KaiArena *a, KaiTag tag) {
    KaiValue *v = (KaiValue *) kai_arena_raw(a, sizeof(KaiValue));
    memset(v, 0, sizeof(KaiValue));
    v->rc  = INT32_MAX;                 /* immortal sentinel: decref no-op */
    v->tag = (uint8_t) tag;
    a->n_live++;
    kai_arena_alloc_total++;
    kai_rc_count_live_inc();
    return v;
}

/* Bulk reclaim: free every chunk WITHOUT walking values (the whole
 * point — no per-value free, no per-value decref). Balance the trace
 * ledger by subtracting this arena's live count from kai_rc_live_now
 * and crediting kai_arena_free_total, then reset so the arena can be
 * reused. */
static void kai_arena_free(KaiArena *a) {
    KaiArenaChunk *c = a->head;
    while (c) {
        KaiArenaChunk *next = c->next;
        kai_heap_credit(sizeof(KaiArenaChunk) + c->cap);
        free(c->data);
        free(c);
        c = next;
    }
    kai_arena_free_total += a->n_live;
    kai_rc_count_live_sub(a->n_live);
    a->head   = NULL;
    a->n_live = 0;
}

/* Lexical region stack. `region { ... }` pushes a fresh arena on
 * entry and pops+frees it on exit; constructors inside the block call
 * kai_arena_alloc on the current top. Nesting is bounded by lexical
 * block depth — 64 is far beyond any realistic region nesting and
 * keeps the stack a flat global with no allocation of its own. */
#define KAI_ARENA_STACK_MAX 64
/* One region stack per process: a `region { }` pushing in one TU and the
 * matching pop in another must land on the same stack, so it is shared
 * (owner defines, others extern) — a per-TU copy would push and pop two
 * disjoint stacks and desync the region depth. */
#if defined(KAI_SEPARATE_COMPILATION)
extern KAI_TLS KaiArena kai_arena_stack[KAI_ARENA_STACK_MAX];
extern KAI_TLS int      kai_arena_sp;
#  if defined(KAI_RUNTIME_OWNER)
KAI_TLS KaiArena kai_arena_stack[KAI_ARENA_STACK_MAX];
KAI_TLS int      kai_arena_sp = 0;
#  endif
#else
static KAI_TLS KaiArena kai_arena_stack[KAI_ARENA_STACK_MAX];
static KAI_TLS int      kai_arena_sp = 0;
#endif

static KaiArena *kai_arena_push(void) {
    if (kai_arena_sp >= KAI_ARENA_STACK_MAX) {
        kai_eprintf("kai: region nesting exceeds %d\n", KAI_ARENA_STACK_MAX);
        kai_exit(1);
    }
    KaiArena *a = &kai_arena_stack[kai_arena_sp++];
    kai_arena_init(a);
    return a;
}

static KaiArena *kai_arena_current(void) {
    if (kai_arena_sp == 0) return NULL;     /* not inside a region */
    return &kai_arena_stack[kai_arena_sp - 1];
}

static void kai_arena_pop(void) {
    if (kai_arena_sp == 0) return;
    kai_arena_free(&kai_arena_stack[--kai_arena_sp]);
}

/* `rc >= KAI_RC_SPECIAL` is never a plain count: INT32_MAX is immortal and
 * KAI_RC_SPECIAL + n is an atomic count of n, for handles shared across
 * threads (Fiber[T]). A plain count traps before it reaches KAI_RC_SPECIAL,
 * so the hot path tells all three apart with one compare and never reads
 * the tag or kai_nthreads. The load is relaxed-atomic because an atomic
 * cell's rc is written from several threads; on x86/arm it is a plain ldr. */
#define KAI_RC_SPECIAL 0x40000000

static inline int32_t kai_rc_load(const KaiValue *v) {
    return atomic_load_explicit((const _Atomic int32_t *) &v->rc,
                                memory_order_relaxed);
}

