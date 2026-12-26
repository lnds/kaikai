/* Fragment of runtime.h; include runtime.h, never this file. */
/* =================================================================
 * Effects: handler-stack runtime (m7a #5)
 * =================================================================
 *
 * Per docs/effects-impl.md §*Handler-stack runtime*. Each fiber
 * owns a stack of Evidence nodes; m7a operates with a single
 * implicit fiber (the root fiber), but the layout is per-fiber so
 * m8's real scheduler can introduce fibers without refactoring
 * this part of the runtime (Doc C OQ #3, decided).
 *
 * The Evidence node itself is intentionally untyped on the
 * `handler` slot: each effect's compiled `Ev<Eff>` struct lives
 * elsewhere; the call site casts back to *Ev<Eff> at the point
 * where the effect name is statically known.
 *
 * m7a #6 will wire `handle { ... } with Eff { ... }` lowering to
 * call kai_evidence_push / kai_evidence_pop, and `Eff.op(args)` to
 * call kai_evidence_lookup.
 */

/* m7a #6a: handler-id stamped onto each EvE struct at handle entry,
 * and copied into the continuation closure for one-shot diagnostics
 * (Doc C §*resume representation*). The id is cosmetic — the
 * status byte in the continuation is the real one-shot check.
 * Monotonic + unique-per-process is enough for v1; m8 may revisit
 * if cross-fiber id collisions become a debugging concern. */
typedef unsigned long long KaiHandlerId;

/* Handler ids must be unique per process: a handler installed in one TU and
 * one in another would draw colliding ids from a per-TU counter (both start
 * at 1). One shared counter (owner defines, others extern). Under M:N every
 * scheduler thread installs handlers, so the bump is atomic — colliding ids
 * across threads would alias distinct handler frames in effect dispatch. */
#if defined(KAI_SEPARATE_COMPILATION)
extern _Atomic KaiHandlerId kai_next_handler_id;
#  if defined(KAI_RUNTIME_OWNER)
_Atomic KaiHandlerId kai_next_handler_id = 1;
#  endif
#else
static _Atomic KaiHandlerId kai_next_handler_id = 1;
#endif

static KaiHandlerId kai_fresh_handler_id(void) {
    return atomic_fetch_add(&kai_next_handler_id, 1);
}

/* The one-shot continuation an op call site passes its clause, on the
 * call site's stack. The clause runs above the op site, so resuming is
 * returning the value: `status` alone carries the one-shot check, and
 * after the clause returns it tells the op site whether the clause
 * resumed or abandoned. */
typedef enum {
    KAI_CONT_UNRESUMED = 0,
    KAI_CONT_RESUMED   = 1
} KaiContStatus;

typedef struct KaiCont KaiCont;
struct KaiCont {
    KaiContStatus  status;
    KaiHandlerId   handler_id;
};

static inline void kai_cont_init_identity(KaiCont *k, KaiHandlerId hid) {
    k->status     = KAI_CONT_UNRESUMED;
    k->handler_id = hid;
}

__attribute__((noinline, cold, noreturn)) static void kai_cont_resumed_twice(const KaiCont *k) {
    kai_eprintf(
        "kai: continuation resumed twice (handler #%llu)\n",
        (unsigned long long) k->handler_id);
    kai_exit(1);
}

/* Surface `resume(v)` lowers to this. */
static inline KaiValue *kai_cont_resume(KaiCont *k, KaiValue *v) {
    if (__builtin_expect(k->status != KAI_CONT_UNRESUMED, 0)) kai_cont_resumed_twice(k);
    k->status = KAI_CONT_RESUMED;
    return v;
}

/* m12.8 Phase 4b: split Console into atomic Stdout (print) and
 * Stderr (eprint) default handlers. Both write the string + a
 * trailing '\n' and resume with `()`. *Self is opaque to the
 * runtime because `EvStdout` / `EvStderr` are compiler-emitted
 * types — the cast happens at the assignment in the main wrapper.
 *
 * EPIPE absorption (Doc B §`Console`/Default handler) is later
 * polish — for now any write fault propagates through fputs's
 * default behaviour. The minimal-but-useful path lands first. */
static KaiValue *kai_default_stdout_print(void *self, KaiValue *s, KaiCont *k) {
    (void) self;
    flockfile(stdout);
    if (kai_is_ptr(s) && s->tag == KAI_STR) {
        fwrite(s->as.s.bytes, 1, s->as.s.len, stdout);
    }
    fputc('\n', stdout);
    funlockfile(stdout);
    return kai_cont_resume(k, kai_unit());
}

static KaiValue *kai_default_stderr_eprint(void *self, KaiValue *s, KaiCont *k) {
    (void) self;
    kai_flush_stdout();
    flockfile(stderr);
    if (kai_is_ptr(s) && s->tag == KAI_STR) {
        fwrite(s->as.s.bytes, 1, s->as.s.len, stderr);
    }
    fputc('\n', stderr);
    funlockfile(stderr);
    return kai_cont_resume(k, kai_unit());
}

static KaiValue *kai_default_stdout_is_tty(void *self, KaiCont *k) {
    (void) self;
    return kai_cont_resume(k, kai_bool(isatty(STDOUT_FILENO) != 0));
}

static KaiValue *kai_default_stderr_is_tty(void *self, KaiCont *k) {
    (void) self;
    return kai_cont_resume(k, kai_bool(isatty(STDERR_FILENO) != 0));
}

static KaiValue *kai_default_stdin_is_tty(void *self, KaiCont *k) {
    (void) self;
    return kai_cont_resume(k, kai_bool(isatty(STDIN_FILENO) != 0));
}

/* m7a #7 + Issue #620 — Phase R3 reactor: default Stdin handler.
 * Doc B §`Stdin` declares `read_line() : Option[String] / Fail`;
 * m7a simplifies to `: Option[String]`. EOF maps to None; any byte
 * read returns Some(line) with the trailing '\n' stripped if
 * present.
 *
 * R3 wiring: fd 0 is flipped to O_NONBLOCK once per process, then
 * read() loops accumulating bytes. On EAGAIN the fiber parks on
 * `kai_reactor_stdin_waiter` and the scheduler's poll() loop wakes
 * it when POLLIN / POLLHUP arrives on STDIN_FILENO. Multiple
 * concurrent readers are a logic bug (the bytes shred between
 * fibers); the second reader panics with a clear diagnostic. */
KAI_SCHED_FN KaiValue *kai_default_stdin_read_line(void *self, KaiCont *k)
#if KAI_SCHED_DECL_ONLY
;
#else
{
    (void) self;
#if KAI_HOST_REACTOR || KAI_HOST_JS
    kai_reactor_init();
    kai_reactor_stdin_set_nonblocking();
#endif

    char *buf = NULL;
    size_t n = 0, cap = 0;
    KaiUnwCall undo = { kai_unw_free_buf, &buf };

    for (;;) {
        ssize_t r = 0;
        int st = kai_stdin_take_line(&buf, &n, &cap, &r);
        if (st >= 0) {
            if (st == 0) continue;
            KaiValue *s = kai_str_from_bytes(buf, n);
            free(buf);
            return kai_cont_resume(k, kai_variant_u(0, "Some", 1, 0, (KaiVarSlot[]){{.ptr = s}}));
        }
        int e = kai_errno();
        if (r == 0) {
            /* EOF: a partial line is returned, nothing buffered is None. */
            if (n == 0) {
                free(buf);
                return kai_cont_resume(k, kai_variant_u(1, "None", 0, 0, NULL));
            }
            KaiValue *s = kai_str_from_bytes(buf, n);
            free(buf);
            return kai_cont_resume(k, kai_variant_u(0, "Some", 1, 0, (KaiVarSlot[]){{.ptr = s}}));
        } else if (e == EAGAIN || e == EWOULDBLOCK) {
            KaiFiber *me = kai_unw_push_call(&undo);
            int busy = kai_reactor_park_stdin(me);
            kai_unw_pop(me);
            if (busy) {
                kai_eprintf(
                    "kai: stdin: multiple fibers reading concurrently "
                    "is undefined; serialize via an actor\n");
                kai_exit(1);
            }
        } else if (e == EINTR) {
            continue;
        } else {
            /* Real I/O error reads as end of stream. */
            free(buf);
            return kai_cont_resume(k, kai_variant_u(1, "None", 0, 0, NULL));
        }
    }
}
#endif

/* Issue #453 + #620 — Phase R3: default Stdin.read_bytes handler.
 * Returns a String of at most `n` raw bytes; on EOF the returned
 * String is shorter than `n` — possibly empty. No Result wrapper —
 * the LSP framing use case treats a short read as end-of-stream.
 *
 * R3 wiring: same shape as read_line — non-blocking read() loop
 * with reactor parking on EAGAIN. The buffer is sized once up
 * front so partial reads accumulate without realloc. */
KAI_SCHED_FN KaiValue *kai_default_stdin_read_bytes(void *self, KaiValue *n, KaiCont *k)
#if KAI_SCHED_DECL_ONLY
;
#else
{
    (void) self;
    int64_t want = 0;
    if (n && kai_is_int(n) && kai_intf(n) > 0) want = kai_intf(n);
    if (want <= 0) {
        return kai_cont_resume(k, kai_str_from_bytes("", 0));
    }

#if KAI_HOST_REACTOR || KAI_HOST_JS
    kai_reactor_init();
    kai_reactor_stdin_set_nonblocking();
#endif

    char *buf = (char *) malloc((size_t) want);
    if (!buf) { kai_eprintf("kai: out of memory\n"); kai_exit(1); }
    size_t got = kai_stdin_drain(buf, (size_t) want);
    KaiUnwCall undo = { kai_unw_free_buf, &buf };

    while (got < (size_t) want) {
        ssize_t r = read(STDIN_FILENO, buf + got, (size_t) want - got);
        int e = kai_errno();
        if (r > 0) {
            got += (size_t) r;
        } else if (r == 0) {
            /* EOF — return what we have. */
            break;
        } else if (e == EAGAIN || e == EWOULDBLOCK) {
            KaiFiber *me = kai_unw_push_call(&undo);
            int busy = kai_reactor_park_stdin(me);
            kai_unw_pop(me);
            if (busy) {
                kai_eprintf(
                    "kai: stdin: multiple fibers reading concurrently "
                    "is undefined; serialize via an actor\n");
                kai_exit(1);
            }
        } else if (e == EINTR) {
            continue;
        } else {
            /* Real I/O error — surface as short read (matches
             * fread's silent behaviour on the pre-R3 path). */
            break;
        }
    }

    KaiValue *s = kai_str_from_bytes(buf, got);
    free(buf);
    return kai_cont_resume(k, s);
}
#endif

/* m7a #7: default Env handlers. `args()` reuses kai_core_args
 * (returns a [String] of argv[1..]); `var(name)` wraps getenv:
 * present → Some(value), absent → None. */
static KaiValue *kai_default_env_args(void *self, KaiCont *k) {
    (void) self;
    return kai_cont_resume(k, kai_core_args());
}

static KaiValue *kai_default_env_get(void *self, KaiValue *name, KaiCont *k) {
    (void) self;
    if (!name || name->tag != KAI_STR) {
        return kai_cont_resume(k, kai_variant_u(1, "None", 0, 0, NULL));
    }
    char nbuf[KAI_ENV_NAME_BUF];
    const char *got = kai_str_to_cstr(name, nbuf, sizeof(nbuf)) == 0 ? getenv(nbuf) : NULL;
    if (!got) return kai_cont_resume(k, kai_variant_u(1, "None", 0, 0, NULL));
    KaiValue *s = kai_str_dyn(got);
    KaiValue *some = kai_variant_u(0, "Some", 1, 0, (KaiVarSlot[]){{.ptr = s}});
    return kai_cont_resume(k, some);
}

/* Issue #127: Env write side + full block enumeration. POSIX
 * `setenv(name, value, 1)` copies its arguments into libc-owned
 * storage on both glibc and Apple libc, so the local stack buffers
 * here are safe to release on return — no buffer-ownership leak
 * across the FFI boundary. Errors lift `strerror(errno)` into a
 * fresh `Err(String)`. `vars()` walks the POSIX `environ` array,
 * splitting each `KEY=VALUE` entry into a `Pair { fst, snd }` so
 * the surface type lines up with `[(String, String)]`. */
extern char **environ;

static KaiValue *kai_default_env_set_var(void *self, KaiValue *name,
                                          KaiValue *value, KaiCont *k) {
    (void) self;
    if (!name || name->tag != KAI_STR || !value || value->tag != KAI_STR) {
        KaiValue *m = kai_str("set_var: name and value must be Strings");
        KaiValue *err = kai_variant_u(3, "Err", 1, 0, (KaiVarSlot[]){{.ptr = m}});
        return kai_cont_resume(k, err);
    }
    char nbuf[KAI_ENV_NAME_BUF];
    int bad = kai_str_to_cstr(name, nbuf, sizeof(nbuf));
    if (bad) return kai_cont_resume(k, _kai_fs_path_err(name, bad));
    char *vbuf = kai_str_dup_cstr(value);
    if (!vbuf) return kai_cont_resume(k, _kai_fs_path_err(name, EINVAL));
    int rc = setenv(nbuf, vbuf, 1);
    int saved_errno = kai_errno();
    free(vbuf);
    if (rc != 0) {
        return kai_cont_resume(k, _kai_fs_path_err(name, saved_errno));
    }
    KaiValue *u = kai_unit();
    KaiValue *ok = kai_variant_u(2, "Ok", 1, 0, (KaiVarSlot[]){{.ptr = u}});
    return kai_cont_resume(k, ok);
}

static KaiValue *kai_default_env_unset_var(void *self, KaiValue *name, KaiCont *k) {
    (void) self;
    if (!name || name->tag != KAI_STR) {
        KaiValue *m = kai_str("unset_var: name must be a String");
        KaiValue *err = kai_variant_u(3, "Err", 1, 0, (KaiVarSlot[]){{.ptr = m}});
        return kai_cont_resume(k, err);
    }
    char nbuf[KAI_ENV_NAME_BUF];
    int bad = kai_str_to_cstr(name, nbuf, sizeof(nbuf));
    if (bad) return kai_cont_resume(k, _kai_fs_path_err(name, bad));
    if (unsetenv(nbuf) != 0) {
        return kai_cont_resume(k, _kai_fs_path_err(name, kai_errno()));
    }
    KaiValue *u = kai_unit();
    KaiValue *ok = kai_variant_u(2, "Ok", 1, 0, (KaiVarSlot[]){{.ptr = u}});
    return kai_cont_resume(k, ok);
}

static KaiValue *kai_default_env_vars(void *self, KaiCont *k) {
    (void) self;
    /* Build the list head-down via list_append so the surface order
     * matches the libc enumeration order (first entry of `environ`
     * appears as head). cons-then-reverse would also work; this
     * shape mirrors how `kai_core_args` walks argv. */
    KaiValue *acc = kai_nil();
    int count = 0;
    for (char **ep = environ; ep && *ep; ++ep) ++count;
    for (int i = count - 1; i >= 0; --i) {
        const char *entry = environ[i];
        if (!entry) continue;
        const char *eq = strchr(entry, '=');
        size_t name_len  = eq ? (size_t) (eq - entry) : strlen(entry);
        const char *vstart = eq ? eq + 1 : "";
        size_t value_len = eq ? strlen(vstart) : 0;
        KaiValue *name_kv  = kai_str_from_bytes(entry, name_len);
        KaiValue *value_kv = kai_str_from_bytes(vstart, value_len);
        KaiValue *fields[2] = { name_kv, value_kv };
        static const char *names[2] = { "fst", "snd" };
        KaiValue *pair = kai_record(2, fields, names);
        acc = kai_cons(pair, acc);
    }
    return kai_cont_resume(k, acc);
}

/* Default File handlers. Each runs its core helper on a file-pool worker, so a
 * blocking syscall leaves the scheduler thread free: regular files are not
 * pollable. The op goes on past a cancel of the fiber that asked for it, on
 * another thread, so its arguments are copies nobody else holds, and a chunk
 * op works on a duplicate of the handle's fd: closing the handle meanwhile
 * must not point the op at whatever file reuses the number. Without the pool
 * the op ends before any close can run, so it borrows the handle's own fd. */
static int _kai_file_chunk_fd(int fd) {
#if KAI_HOST_REACTOR
    return fcntl(fd, F_DUPFD_CLOEXEC, 0);
#else
    return fd;
#endif
}

static void _kai_file_drop_chunk_handle(KaiValue *h) {
#if KAI_HOST_REACTOR
    kai_decref(kai_core_file_close(h));
#else
    kai_decref(h);
#endif
}

static void _kai_file_drop_args(KaiValue *a, KaiValue *b) {
    kai_decref(a);
    if (b) kai_decref(b);
}

/* `drop` for an op whose first argument is a handle it is to close. */
static void _kai_file_drop_handle(KaiValue *h, KaiValue *b) {
    kai_decref(kai_core_file_close(h));
    if (b) kai_decref(b);
}

static void _kai_file_discard(KaiValue *r) { kai_decref(r); }

/* `discard` for an open: nobody is left to close the handle. */
static void _kai_file_discard_open(KaiValue *r) {
    if (r->variant_tag == 2 /* Ok */) kai_decref(kai_core_file_close(kai_incref(kai_var_slots(r)[0].ptr)));
    kai_decref(r);
}

/* Run `op` on copies of `a` and `b`, the op's own arguments: a call that a
 * cancel unwinds does not return to release them, so the wait holds them. */
static KaiValue *_kai_file_run_with(const KaiFilepoolOp *op, KaiValue *a, KaiValue *b, KaiValue *copy) {
#if KAI_HOST_REACTOR
    kai_reactor_init();
#endif
    KaiValue *held[2] = { a, b };
    KaiFiber *me = kai_unw_push(held, 2);
    KaiValue *r = kai_reactor_run_in_pool(op, copy, b ? kai_deep_copy_cross(b) : NULL);
    kai_unw_pop(me);
    return r;
}

static KaiValue *_kai_file_run(const KaiFilepoolOp *op, KaiValue *a, KaiValue *b) {
    return _kai_file_run_with(op, a, b, kai_deep_copy_cross(a));
}

/* Run a chunk op on a handle of its own, which the op drops. */
static KaiValue *_kai_file_run_chunk(const KaiFilepoolOp *op, KaiValue *h, KaiValue *b) {
    int fd = _kai_file_handle_fd(h);
    if (fd < 0) return _kai_file_err("file handle: not a FileHandle");
    int own = _kai_file_chunk_fd(fd);
    if (own < 0) return _kai_fs_err("", 0, kai_errno());
    return _kai_file_run_with(op, h, b, _kai_file_make_handle(own));
}

static KaiValue *_kai_file_read_file_work(KaiValue *path, KaiValue *none) {
    (void) none;
    return kai_core_read_file(path);
}
static KaiValue *_kai_file_open_read_work(KaiValue *path, KaiValue *none) {
    (void) none;
    return kai_core_file_open_read(path);
}
static KaiValue *_kai_file_open_write_work(KaiValue *path, KaiValue *none) {
    (void) none;
    return kai_core_file_open_write(path);
}
static KaiValue *_kai_file_read_chunk_work(KaiValue *h, KaiValue *max) {
    KaiValue *r = kai_core_file_read_chunk(kai_incref(h), max);
    _kai_file_drop_chunk_handle(h);
    return r;
}
static KaiValue *_kai_file_write_chunk_work(KaiValue *h, KaiValue *data) {
    KaiValue *r = kai_core_file_write_chunk(kai_incref(h), data);
    _kai_file_drop_chunk_handle(h);
    return r;
}
static KaiValue *_kai_file_close_work(KaiValue *h, KaiValue *none) {
    (void) none;
    return kai_core_file_close(h);
}

static const KaiFilepoolOp kai_file_read_file_op =
    { _kai_file_read_file_work, _kai_file_drop_args, _kai_file_discard };
static const KaiFilepoolOp kai_file_write_file_op =
    { kai_core_write_file, _kai_file_drop_args, _kai_file_discard };
static const KaiFilepoolOp kai_file_open_read_op =
    { _kai_file_open_read_work, _kai_file_drop_args, _kai_file_discard_open };
static const KaiFilepoolOp kai_file_open_write_op =
    { _kai_file_open_write_work, _kai_file_drop_args, _kai_file_discard_open };
static const KaiFilepoolOp kai_file_read_chunk_op =
    { _kai_file_read_chunk_work, _kai_file_drop_handle, _kai_file_discard };
static const KaiFilepoolOp kai_file_write_chunk_op =
    { _kai_file_write_chunk_work, _kai_file_drop_handle, _kai_file_discard };
static const KaiFilepoolOp kai_file_close_op =
    { _kai_file_close_work, _kai_file_drop_handle, _kai_file_discard };

KAI_SCHED_FN KaiValue *kai_default_file_read_file(void *self, KaiValue *path, KaiCont *k)
#if KAI_SCHED_DECL_ONLY
;
#else
{
    (void) self;
    return kai_cont_resume(k, _kai_file_run(&kai_file_read_file_op, path, NULL));
}
#endif

KAI_SCHED_FN KaiValue *kai_default_file_write_file(void *self, KaiValue *path,
                                              KaiValue *contents, KaiCont *k)
#if KAI_SCHED_DECL_ONLY
;
#else
{
    (void) self;
    return kai_cont_resume(k, _kai_file_run(&kai_file_write_file_op, path, contents));
}
#endif

KAI_SCHED_FN KaiValue *kai_default_file_open_read(void *self, KaiValue *path, KaiCont *k)
#if KAI_SCHED_DECL_ONLY
;
#else
{
    (void) self;
    return kai_cont_resume(k, _kai_file_run(&kai_file_open_read_op, path, NULL));
}
#endif

KAI_SCHED_FN KaiValue *kai_default_file_read_chunk(void *self, KaiValue *h, KaiValue *max, KaiCont *k)
#if KAI_SCHED_DECL_ONLY
;
#else
{
    (void) self;
    return kai_cont_resume(k, _kai_file_run_chunk(&kai_file_read_chunk_op, h, max));
}
#endif

KAI_SCHED_FN KaiValue *kai_default_file_open_write(void *self, KaiValue *path, KaiCont *k)
#if KAI_SCHED_DECL_ONLY
;
#else
{
    (void) self;
    return kai_cont_resume(k, _kai_file_run(&kai_file_open_write_op, path, NULL));
}
#endif

KAI_SCHED_FN KaiValue *kai_default_file_write_chunk(void *self, KaiValue *h, KaiValue *data, KaiCont *k)
#if KAI_SCHED_DECL_ONLY
;
#else
{
    (void) self;
    return kai_cont_resume(k, _kai_file_run_chunk(&kai_file_write_chunk_op, h, data));
}
#endif

KAI_SCHED_FN KaiValue *kai_default_file_close_file(void *self, KaiValue *h, KaiCont *k)
#if KAI_SCHED_DECL_ONLY
;
#else
{
    (void) self;
    return kai_cont_resume(k, _kai_file_run(&kai_file_close_op, h, NULL));
}
#endif

/* m7b #2b: default Mutable handler — wraps the core `array_*`
 * helpers and resumes with the result. Doc B §`Mutable` *Default
 * handler* says the trivial wrapping default is installed for any
 * main row that mentions Mutable. The op signatures here mirror
 * the core's Array[T] return shape (see compiler.kai
 * builtin_mutable_decl for the divergence note from Doc B).
 *
 * The `kai_core_*` helpers consume their arguments, so each op arg is
 * increfed into the call: the ref the call site handed over is the one
 * the extern-handler bridge releases (see the op-argument ABI note at
 * `kai_default_spawn_yield`). */
static KaiValue *kai_default_mutable_array_make(void *self, KaiValue *n,
                                                 KaiValue *init, KaiCont *k) {
    (void) self;
    return kai_cont_resume(k, kai_core_array_make(kai_incref(n), kai_incref(init)));
}

static KaiValue *kai_default_mutable_array_length(void *self, KaiValue *a, KaiCont *k) {
    (void) self;
    return kai_cont_resume(k, kai_core_array_length(kai_incref(a)));
}

static KaiValue *kai_default_mutable_array_get(void *self, KaiValue *a,
                                                KaiValue *i, KaiCont *k) {
    (void) self;
    return kai_cont_resume(k, kai_core_array_get(kai_incref(a), kai_incref(i)));
}

static KaiValue *kai_default_mutable_array_set(void *self, KaiValue *a,
                                                KaiValue *i, KaiValue *v, KaiCont *k) {
    (void) self;
    return kai_cont_resume(k, kai_core_array_set(kai_incref(a), kai_incref(i), kai_incref(v)));
}

static KaiValue *kai_default_mutable_array_grow(void *self, KaiValue *a,
                                                 KaiValue *n, KaiValue *init, KaiCont *k) {
    (void) self;
    return kai_cont_resume(k, kai_core_array_grow(kai_incref(a), kai_incref(n), kai_incref(init)));
}

/* Issue #257: Ref[T] ops in the default Mutable handler. Each
 * trampolines to its core helper and resumes with the result,
 * mirroring the array_* clauses above. */
static KaiValue *kai_default_mutable_ref_make(void *self, KaiValue *init, KaiCont *k) {
    (void) self;
    return kai_cont_resume(k, kai_ref_new(kai_incref(init)));
}

static KaiValue *kai_default_mutable_ref_get(void *self, KaiValue *r, KaiCont *k) {
    (void) self;
    return kai_cont_resume(k, kai_core_ref_get(kai_incref(r)));
}

static KaiValue *kai_default_mutable_ref_set(void *self, KaiValue *r,
                                              KaiValue *v, KaiCont *k) {
    (void) self;
    return kai_cont_resume(k, kai_core_ref_set(kai_incref(r), kai_incref(v)));
}

/* Default Random handler — PCG32 (M.E.O'Neill 2014). One stream per
 * thread, each seeded on first use from the OS CSPRNG, so runs and
 * threads never replay one another. Non-cryptographic by design — for
 * games, simulations, sampling, fixtures. */
static void _kai_securerandom_fill(unsigned char *buf, size_t n);
/* Per-thread RNG stream: one state so a seed in one TU is observed
 * by random() in another (owner defines, others extern). */
#if defined(KAI_SEPARATE_COMPILATION)
extern KAI_TLS uint64_t _kai_pcg_state;
extern KAI_TLS uint64_t _kai_pcg_inc;
extern KAI_TLS int      _kai_pcg_seeded;
#  if defined(KAI_RUNTIME_OWNER)
KAI_TLS uint64_t _kai_pcg_state  = 0x853c49e6748fea9bULL;
KAI_TLS uint64_t _kai_pcg_inc    = 0xda3e39cb94b95bdbULL;
KAI_TLS int      _kai_pcg_seeded = 0;
#  endif
#else
static KAI_TLS uint64_t _kai_pcg_state  = 0x853c49e6748fea9bULL;
static KAI_TLS uint64_t _kai_pcg_inc    = 0xda3e39cb94b95bdbULL;
static KAI_TLS int      _kai_pcg_seeded = 0;
#endif

/* The generator's state is thread-local: each step stays inside one
 * activation that never switches context. */
__attribute__((noinline))
static uint32_t _kai_pcg32_next(void) {
    uint64_t old = _kai_pcg_state;
    _kai_pcg_state = old * 6364136223846793005ULL + (_kai_pcg_inc | 1ULL);
    uint32_t xorshifted = (uint32_t)(((old >> 18u) ^ old) >> 27u);
    uint32_t rot = (uint32_t)(old >> 59u);
    return (xorshifted >> rot) | (xorshifted << (((uint32_t)(-(int32_t)rot)) & 31u));
}

__attribute__((noinline))
static void _kai_pcg32_seed(uint64_t initstate, uint64_t initseq) {
    _kai_pcg_state = 0u;
    _kai_pcg_inc   = (initseq << 1u) | 1u;
    (void) _kai_pcg32_next();
    _kai_pcg_state += initstate;
    (void) _kai_pcg32_next();
}

__attribute__((noinline))
static void _kai_pcg32_ensure_seeded(void) {
    if (!_kai_pcg_seeded) {
        uint64_t seed[2];
        _kai_securerandom_fill((unsigned char *) seed, sizeof seed);
        _kai_pcg32_seed(seed[0], seed[1]);
        _kai_pcg_seeded = 1;
    }
}

/* int_range(lo, hi) returns a value in [lo, hi] (inclusive). lo > hi
 * is a panic. The draw reduces modulo the span; for spans well under
 * 2^32 the modulo bias is negligible. */
static KaiValue *kai_default_random_int_range(void *self, KaiValue *lo, KaiValue *hi, KaiCont *k) {
    (void) self;
    int64_t lo_v = (kai_is_int(lo)) ? kai_intf(lo) : 0;
    int64_t hi_v = (kai_is_int(hi)) ? kai_intf(hi) : 0;
    if (lo_v > hi_v) {
        kai_eprintf("kai: Random.int_range: lo (%lld) > hi (%lld)\n",
                (long long) lo_v, (long long) hi_v);
        kai_exit(1);
    }
    _kai_pcg32_ensure_seeded();
    uint64_t span = (uint64_t) (hi_v - lo_v) + 1ULL;
    uint64_t draw;
    if (span != 0 && span <= 0xFFFFFFFFULL) {
        draw = (uint64_t) _kai_pcg32_next() % span;
    } else {
        uint64_t hi32 = (uint64_t) _kai_pcg32_next();
        uint64_t lo32 = (uint64_t) _kai_pcg32_next();
        draw = (hi32 << 32) | lo32;
        if (span != 0) draw %= span;
    }
    return kai_cont_resume(k, kai_int(lo_v + (int64_t) draw));
}

/* =================================================================
 * Clock default handler
 * =================================================================
 *
 * Spec: docs/effects-stdlib.md §`Clock`. Three ops:
 *   wall_now()       -> WallTime { secs, nanos } via CLOCK_REALTIME
 *   monotonic_now()  -> Instant  { secs, nanos } via CLOCK_MONOTONIC
 *   sleep_ns(ns)     -> Unit     via the Phase R1 reactor timer wheel
 *
 * Issue #611 — Phase R1: sleep_ns parks the calling fiber on the
 * reactor's timer wheel (sorted by CLOCK_MONOTONIC deadline) and
 * yields. The scheduler's poll() loop blocks until the next
 * deadline fires (or another wake source arrives) and promotes
 * the sleeper back to READY. A previous EINTR-based busy loop
 * around nanosleep(2) blocked the OS thread; the new path leaves
 * the rest of the scheduler free to run other fibers while one is
 * asleep.
 *
 * The field order is in record_layout.h. */
static KaiValue *_kai_clock_make_record(int64_t secs, int64_t nanos) {
    KaiVarSlot slots[2] = { { .i64 = secs }, { .i64 = nanos } };
    static const char *names[2] = { "secs", "nanos" };
    return kai_record_w(2, KAI_MASK_TIME, slots, names);
}

static KaiValue *kai_default_clock_wall_now(void *self, KaiCont *k) {
    (void) self;
    struct timespec ts;
    if (clock_gettime(CLOCK_REALTIME, &ts) != 0) {
        kai_eprintf("kai: Clock.wall_now: clock_gettime failed: %s\n",
                strerror(kai_errno()));
        kai_exit(1);
    }
    return kai_cont_resume(k, _kai_clock_make_record(
        (int64_t) ts.tv_sec, (int64_t) ts.tv_nsec));
}

static KaiValue *kai_default_clock_monotonic_now(void *self, KaiCont *k) {
    (void) self;
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        kai_eprintf("kai: Clock.monotonic_now: clock_gettime failed: %s\n",
                strerror(kai_errno()));
        kai_exit(1);
    }
    uint64_t ns = kai_time_scaled_now_ns(
        (uint64_t) ts.tv_sec * 1000000000ULL + (uint64_t) ts.tv_nsec);
    return kai_cont_resume(k, _kai_clock_make_record(
        (int64_t) (ns / 1000000000ULL), (int64_t) (ns % 1000000000ULL)));
}

KAI_SCHED_FN KaiValue *kai_default_clock_sleep_ns(void *self, KaiValue *ns, KaiCont *k)
#if KAI_SCHED_DECL_ONLY
;
#else
{
    (void) self;
    int64_t ns_v = (kai_is_int(ns)) ? kai_intf(ns) : 0;
    if (ns_v > 0) ns_v = (int64_t) kai_time_real_wait_ns((uint64_t) ns_v);
#if KAI_HOST_JS
    /* A page only runs while the program yields: even a zero sleep waits for the host. */
    if (ns_v <= 0) kai_reactor_park_timer(kai_current_fiber(), kai_reactor_now_ns());
#endif
#if defined(__wasm__) && !KAI_HOST_FIBERS
    if (ns_v > 0) {
        struct timespec nap = { (time_t) (ns_v / 1000000000), (long) (ns_v % 1000000000) };
        while (nanosleep(&nap, &nap) != 0 && kai_errno() == EINTR) {}
    }
    return kai_cont_resume(k, kai_unit());
#else
    if (ns_v > 0) {
#if !defined(__wasm__)
        kai_reactor_init();
#endif
        uint64_t deadline = kai_reactor_now_ns() + (uint64_t) ns_v;
        /* Re-park on a spurious resume: only a reactor splice or an
         * elapsed clock ends the sleep. Cancel delivered while the fiber
         * is parked still arrives at the next yield-point hook. */
        while (kai_reactor_now_ns() < deadline) {
            kai_reactor_park_timer(kai_current_fiber(), deadline);
            if (kai_current_fiber()->reactor_fired) break;
        }
    }
    return kai_cont_resume(k, kai_unit());
#endif
}
#endif

/* =================================================================
 * NetTcp default handler (net-tcp-v1)
 * =================================================================
 *
 * Spec: docs/effects-stdlib.md §`NetTcp`. Six ops, all blocking in
 * v1. Maps directly to POSIX sockets via libc — same FFI-to-libc
 * pattern as the File / Random defaults above. Errors return
 * `Err(strerror(errno))`; success wraps the handle in a record
 * matching the surface types declared by the compiler:
 *
 *   Conn      = { fd: Int }
 *   Listener  = { fd: Int, port: Int }
 *
 * The `port` slot on Listener carries the kernel-assigned port back
 * to the caller (the `bind(port=0)` use case). It is populated by
 * the listen op via getsockname; ordinary `bind(port=N)` callers
 * see the same N echoed back.
 *
 * v1 keeps to AF_INET (IPv4). AF_INET6 fallback waits on a separate
 * lane — calling out IPv4-only as a v1 limitation in the spec note.
 */

