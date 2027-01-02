/* Fragment of runtime.h; include runtime.h, never this file. */
/* `__par_map(xs, f)`: `map` on every scheduler thread. The input list and the
 * closure are frozen, so the threads read them with no count to contend on
 * and no copy; the results are built on the fibers that ran `f` and handed
 * over whole once those fibers have ended. */

#if !KAI_SCHED_DECL_ONLY
typedef struct { KaiValue **items; size_t len, cap; } KaiFreezeStack;

static void kai_freeze_push(KaiFreezeStack *st, KaiValue *v) {
    if (!kai_is_ptr(v) || kai_rc_load(v) >= KAI_RC_SPECIAL) return;
    if (st->len == st->cap) {
        st->cap = st->cap ? st->cap * 2 : 1024;
        st->items = (KaiValue **) realloc(st->items, st->cap * sizeof *st->items);
        if (!st->items) { kai_eprintf("kai: out of memory (freeze)\n"); kai_exit(1); }
    }
    st->items[st->len++] = v;
}

static void kai_freeze_slots(KaiFreezeStack *st, KaiVarSlot *slots, int n, uint32_t mask) {
    for (int i = 0; i < n; ++i)
        if (kai_var_slot_kind(mask, i) == KAI_VAR_SLOT_PTR) kai_freeze_push(st, slots[i].ptr);
}

/* What the threads that freeze one list together hand on: the ranges, which
 * are expanded in place and so belong to a single thread. */
typedef struct {
    pthread_mutex_t lock;
    KaiFreezeStack  ranges;
} KaiFreezeShared;

/* Make every cell reachable from `root` immortal. It is never freed again.
 * A cell under the atomic count (a fiber, a pid, an owning foreign box) is
 * already shareable and keeps it. No `default:`, so a new tag has to be
 * classified here. */
static void kai_freeze(KaiFreezeStack *st, KaiValue *root, KaiFreezeShared *shared) {
    kai_freeze_push(st, root);
    while (st->len > 0) {
        KaiValue *v = st->items[--st->len];
        if (kai_rc_load(v) >= KAI_RC_SPECIAL) continue;
        /* A reader expands a range in place: expand it before it is shared. */
        if (v->tag == KAI_RANGE) {
            if (shared) {
                pthread_mutex_lock(&shared->lock);
                kai_freeze_push(&shared->ranges, v);
                pthread_mutex_unlock(&shared->lock);
                continue;
            }
            v = kai_seq_norm(v);
        }
        atomic_store_explicit((_Atomic int32_t *) &v->rc, INT32_MAX, memory_order_relaxed);
        switch ((KaiTag) v->tag) {
            case KAI_CONS:
                kai_freeze_push(st, v->as.cons.tail);
                kai_freeze_push(st, v->as.cons.head);
                break;
            case KAI_VARIANT:
                kai_freeze_slots(st, kai_var_slots(v), kai_var_n(v), kai_slot_mask_of(v->variant_tag));
                break;
            case KAI_RECORD:
                kai_freeze_slots(st, kai_rec_slots(v), kai_rec_n(v), v->as.rec.slot_mask);
                break;
            case KAI_CLOSURE:
                for (int i = 0; i < v->as.clo.n_captures; ++i) kai_freeze_push(st, v->as.clo.captures[i]);
                break;
            case KAI_ARRAY:
                if (v->sub) kai_array_box(v);  /* no rewrite once shared */
                for (int64_t i = 0; i < v->as.arr.len; ++i) kai_freeze_push(st, v->as.arr.items[i]);
                break;
            case KAI_VEC:
                /* A view's elements belong to its owner. */
                if (v->as.vec.view_of) {
                    kai_freeze_push(st, v->as.vec.view_of);
                } else if (kai_vec_meta(v)->ekind == KAI_VEC_EK_BOXED) {
                    KaiValue **items = (KaiValue **) kai_vec_elems(v);
                    for (int64_t i = 0; i < v->as.vec.len; ++i) kai_freeze_push(st, items[i]);
                }
                break;
            case KAI_REF:
            case KAI_SEQ:
            case KAI_CONT:
                kai_trap_abort("a mutable cell cannot be shared between threads");
                break;
            case KAI_RANGE:
            case KAI_UNIT: case KAI_BOOL: case KAI_NIL:
            case KAI_INT: case KAI_REAL: case KAI_CHAR: case KAI_STR: case KAI_BYTE:
            case KAI_INT32: case KAI_UINT32: case KAI_UINT64: case KAI_INT128:
            case KAI_FOREIGN: case KAI_FIBER: case KAI_PID:
                break;
        }
    }
}

/* Frozen values are never freed; the list keeps them reachable for a leak
 * checker once the program lets go of them. */
typedef struct KaiFrozenRoot { KaiValue *xs, *f; struct KaiFrozenRoot *next; } KaiFrozenRoot;
static _Atomic(KaiFrozenRoot *) kai_frozen_roots;

static void kai_freeze_root(KaiValue *xs, KaiValue *f) {
    KaiFrozenRoot *r = (KaiFrozenRoot *) malloc(sizeof *r);
    if (!r) { kai_eprintf("kai: out of memory\n"); kai_exit(1); }
    r->xs   = xs;
    r->f    = f;
    r->next = atomic_load(&kai_frozen_roots);
    while (!atomic_compare_exchange_weak(&kai_frozen_roots, &r->next, r)) { }
}

/* A list of this many items or more is frozen item by item on every thread. */
#define KAI_FREEZE_SPLIT 2

typedef struct {
    KaiValue         *f;
    KaiValue        **in;
    KaiValue        **out;
    int64_t           n;
    _Atomic int64_t   next;
    KaiFreezeShared  *freezing;
    _Atomic int64_t   freeze_next, frozen;
    _Atomic int       ranges_taken, ranges_done;
} KaiParJob;

/* No item may run before all of them are frozen: a thread that finds a cell
 * marked does not know that its children are. A claimed item is in the hands
 * of a running thread and freezing never parks, so the wait ends. */
static void kai_par_freeze(KaiParJob *job) {
    KaiFreezeStack st = { NULL, 0, 0 };
    for (;;) {
        int64_t i = atomic_fetch_add_explicit(&job->freeze_next, 1, memory_order_relaxed);
        if (i >= job->n) break;
        kai_freeze(&st, job->in[i], job->freezing);
        atomic_fetch_add_explicit(&job->frozen, 1, memory_order_release);
    }
    while (atomic_load_explicit(&job->frozen, memory_order_acquire) < job->n) sched_yield();
    if (atomic_exchange_explicit(&job->ranges_taken, 1, memory_order_relaxed) == 0) {
        KaiFreezeStack *r = &job->freezing->ranges;
        for (size_t i = 0; i < r->len; ++i) kai_freeze(&st, r->items[i], NULL);
        atomic_store_explicit(&job->ranges_done, 1, memory_order_release);
    } else {
        while (!atomic_load_explicit(&job->ranges_done, memory_order_acquire)) sched_yield();
    }
    free(st.items);
}

/* Take items until none is left. An item is claimed by index, so the list
 * needs no split into batches and an expensive item holds up no other. */
static void kai_par_drain(KaiParJob *job) {
    if (job->freezing) kai_par_freeze(job);
    while (!atomic_load_explicit(&kai_current_fiber()->cancel_requested, memory_order_relaxed)) {
        int64_t i = atomic_fetch_add_explicit(&job->next, 1, memory_order_relaxed);
        if (i >= job->n) return;
        job->out[i] = kai_apply_borrow(job->f, 1, &job->in[i]);
    }
}

static KaiValue *kai_par_helper(KaiValue *self, KaiValue **args, int n_args) {
    (void) args; (void) n_args;
    kai_par_drain((KaiParJob *) kai_foreign_ptr(self->as.clo.captures[0]));
    return kai_unit();
}

/* A helper recurses as deep as the caller may, so it gets main's stack. Fewer
 * helpers than asked is fine: the caller drains whatever is left. */
static void kai_par_spawn_helpers(KaiParJob *job, int64_t helpers) {
    size_t stack = kai_main_fiber_stack_size();
    KaiValue *box = kai_foreign(job);
    KaiValue *thunk = kai_closure(kai_par_helper, 0, 1, &box);
    kai_decref(box);
    for (int64_t i = 0; i < helpers; ++i) {
#if defined(KAI_MAIN_STACK_SIZE) && KAI_HOST_STACK_GUARD
        if (!kai_stack_fits(stack)) break;
#endif
        kai_decref(kai_spawn_fiber_sized(thunk, NULL, stack));
    }
    kai_decref(thunk);
    /* A push wakes nobody while a worker is searching, and that search takes
     * one fiber and passes on one wake: a burst needs its own. */
    int64_t woken = 0;
    for (int t = 0; t < kai_nthreads && woken < helpers; ++t) woken += kai_sched_wake_thread(t);
}

/* Out of line: the caller can resume on another thread, so it must not hold
 * the address of a thread-local. */
static __attribute__((noinline)) int kai_region_open(void) { return kai_arena_sp > 0; }
#endif

KAI_SCHED_FN KaiValue *kai_core___par_map(KaiValue *xs, KaiValue *f)
#if KAI_SCHED_DECL_ONLY
;
#else
{
    /* A region's cells are freed with it, so they cannot be made immortal. */
    if (kai_nthreads <= 1 || kai_region_open()) return kai_core_map(xs, f);
    kai_freeze_root(xs, f);

    KaiParJob job = { .f = f };
    for (KaiValue *c = xs;; c = c->as.cons.tail) {
        if (c->tag == KAI_RANGE) c = kai_seq_norm(c);
        if (c->tag != KAI_CONS) break;
        job.n++;
    }
    KaiFreezeStack st = { NULL, 0, 0 };
    kai_freeze(&st, f, NULL);
    KaiFreezeShared shared = { .lock = PTHREAD_MUTEX_INITIALIZER };
    if (job.n >= KAI_FREEZE_SPLIT) {
        job.freezing = &shared;
        /* The cells of the list itself; its items are left to the threads. */
        for (KaiValue *c = xs; c->tag == KAI_CONS && kai_rc_load(c) < KAI_RC_SPECIAL; c = c->as.cons.tail)
            c->rc = INT32_MAX;
    } else {
        kai_freeze(&st, xs, NULL);
    }
    free(st.items);
    if (job.n == 0) return kai_nil();
    KaiValue **cells = (KaiValue **) calloc((size_t) job.n * 2, sizeof *cells);
    if (!cells) { kai_eprintf("kai: out of memory\n"); kai_exit(1); }
    job.in  = cells;
    job.out = cells + job.n;
    int64_t at = 0;
    for (KaiValue *c = xs; c->tag == KAI_CONS; c = c->as.cons.tail) job.in[at++] = c->as.cons.head;

    int64_t threads = job.n < kai_nthreads ? job.n : kai_nthreads;
    kai_nursery_open();
    kai_par_spawn_helpers(&job, threads - 1);
    kai_par_drain(&job);
    kai_nursery_close();
    free(shared.ranges.items);

    KaiValue *out = kai_nil();
    for (int64_t i = job.n; i-- > 0;) out = kai_cons(job.out[i], out);
    free(cells);
    return out;
}
#endif

KAI_CORE_THUNK2(__par_map)
