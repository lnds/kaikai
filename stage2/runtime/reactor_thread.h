/* Fragment of runtime.h; include runtime.h, never this file. */

#if KAI_HOST_JS
/* Fibers parked until the page posts a host event. A wake from the host moves
 * all of them to READY; each re-checks the host queue and parks again if a
 * sibling took the event. A cancel reaches a parked waiter at its next wake. */
#if defined(KAI_SEPARATE_COMPILATION)
extern KaiFiber *kai_web_waiters;
#  if defined(KAI_RUNTIME_OWNER)
KaiFiber *kai_web_waiters = NULL;
#  endif
#else
static KaiFiber *kai_web_waiters = NULL;
#endif

/* Weak: every translation unit carries this text, and the program binds it as `extern "C"`. */
__attribute__((weak)) void kai_web_wait_event(void) {
    KaiFiber *f = kai_current_fiber();
    kai_flush_stdout();
    f->reactor_next = kai_web_waiters;
    kai_web_waiters = f;
    kai_reactor_parked_count++;
    kai_sched_park_linked();
    kai_check_cancel_yield_point();
}

static void kai_web_wake_waiters(void) {
    while (kai_web_waiters) {
        KaiFiber *f = kai_web_waiters;
        kai_web_waiters = f->reactor_next;
        f->reactor_next = NULL;
        kai_reactor_parked_count--;
        kai_reactor_mark_ready(f);
    }
}
#endif
/* Block in poll() until either the SIGCHLD pipe or the file-pool
 * completion pipe fires, a socket fd becomes ready, or the next
 * timer deadline arrives. Promotes every newly-ready fiber to the
 * run queue. Called by kai_sched_park when the ready queue is empty
 * but reactor waiters exist — the dispatch loop's substitute for a
 * dedicated event loop thread. */
static void kai_reactor_wait(void) {
#if KAI_HOST_REACTOR
    /* Read the shared wheel + waiter lists to compute the timeout and
     * build the poll set under `kai_reactor_mu` (no-op at N=1), then drop
     * the lock before poll() — poll blocks the reactor thread and must not
     * hold the mutex a committing scheduler needs. A waiter linked between
     * this unlock and poll() is not missed: its commit poked the self-pipe,
     * so poll() (which always watches that pipe) returns at once. */
    kai_reactor_lock();
    /* Compute the timeout in ms (poll's resolution). A negative
     * timeout is "wait forever"; a zero timeout polls. The wake
     * deadline is the earliest of the timer wheel head and any
     * deadline-armed socket-read waiter (recv_timeout), so a socket
     * deadline that precedes every timer still bounds the sleep. */
    uint64_t wake_dl = 0;
    if (kai_reactor_timer_first()) {
        wake_dl = kai_reactor_timer_first()->reactor_deadline_ns;
    }
    for (KaiFiber *f = kai_reactor_socket_read_waiters; f; f = f->reactor_next) {
        if (f->reactor_deadline_ns &&
            (wake_dl == 0 || f->reactor_deadline_ns < wake_dl)) {
            wake_dl = f->reactor_deadline_ns;
        }
    }
    int timeout_ms = -1;
    if (wake_dl) {
        uint64_t now = kai_reactor_now_ns();
        if (wake_dl <= now) {
            timeout_ms = 0;
        } else {
            uint64_t diff_ns = wake_dl - now;
            uint64_t ms = (diff_ns + 999999ULL) / 1000000ULL;  /* ceil */
            if (ms > (uint64_t) INT_MAX) ms = (uint64_t) INT_MAX;
            timeout_ms = (int) ms;
        }
    }

    /* Three self-pipes, stdin and one slot per socket waiter. Stack buffer,
     * heap fallback for large sets. */
    int nread  = kai_reactor_count_socket_waiters(kai_reactor_socket_read_waiters);
    int nwrite = kai_reactor_count_socket_waiters(kai_reactor_socket_write_waiters);
    int max_fds = 3 + 1 + nread + nwrite;
    struct pollfd  stack_pfds[16];
    struct pollfd *pfds = stack_pfds;
    int heap_alloced = 0;
    if (max_fds > (int) (sizeof(stack_pfds) / sizeof(stack_pfds[0]))) {
        pfds = (struct pollfd *) malloc((size_t) max_fds * sizeof(*pfds));
        if (!pfds) {
            kai_eprintf("kai: reactor pfds malloc failed\n");
            kai_exit(1);
        }
        heap_alloced = 1;
    }

    int nfds = 0;
    if (kai_reactor_sigchld_pipe[0] >= 0) {
        pfds[nfds].fd = kai_reactor_sigchld_pipe[0];
        pfds[nfds].events = POLLIN;
        pfds[nfds].revents = 0;
        nfds++;
    }
    if (kai_reactor_filepool_pipe[0] >= 0) {
        pfds[nfds].fd = kai_reactor_filepool_pipe[0];
        pfds[nfds].events = POLLIN;
        pfds[nfds].revents = 0;
        nfds++;
    }
    /* The signal self-pipe stays in the poll set for the life of the process;
     * the drain keeps an unclaimed signo for the next await. */
    if (kai_reactor_signal_pipe[0] >= 0) {
        pfds[nfds].fd = kai_reactor_signal_pipe[0];
        pfds[nfds].events = POLLIN;
        pfds[nfds].revents = 0;
        nfds++;
    }
    /* Register stdin only while a fiber is parked on it: otherwise every
     * keystroke would wake the reactor with no waiter to promote. */
    if (kai_reactor_stdin_waiter != NULL) {
        pfds[nfds].fd = STDIN_FILENO;
        pfds[nfds].events = POLLIN;
        pfds[nfds].revents = 0;
        nfds++;
    }
    /* Register every socket waiter's fd. An fd waited on in both directions
     * appears twice in the poll set with disjoint event masks; POSIX permits
     * this and reports revents per entry. */
    for (KaiFiber *f = kai_reactor_socket_read_waiters; f; f = f->reactor_next) {
        pfds[nfds].fd = f->reactor_wait_pid;
        pfds[nfds].events = POLLIN;
        pfds[nfds].revents = 0;
        nfds++;
    }
    for (KaiFiber *f = kai_reactor_socket_write_waiters; f; f = f->reactor_next) {
        pfds[nfds].fd = f->reactor_wait_pid;
        pfds[nfds].events = POLLOUT;
        pfds[nfds].revents = 0;
        nfds++;
    }
    /* Publish "reactor asleep with nothing armed" under the lock, so the
     * deadlock check (which reads it under kai_reactor_mu) sees a coherent
     * value. Cleared the instant poll() returns, before any drain/flush,
     * so a promotion in flight is never mistaken for a quiescent reactor. */
    if (kai_nthreads > 1)
        atomic_store(&kai_reactor_idle, kai_reactor_parked_count == 0 ? 1 : 0);
    kai_reactor_unlock();
    /* Parked workers never retry the deadlock check, so a reactor going
     * quiescent after the last worker parked must run it itself. */
    if (kai_nthreads > 1) kai_sched_check_deadlock();
    if (timeout_ms != 0 && kai_nthreads <= 1) kai_flush_stdout();
    /* A single-threaded program blocks here with nobody else to run: an idle
     * span longer than the grace period gives its cell pool back. */
    int grace = 0;
#ifdef KAI_CELL_POOL_ACTIVE
    if (kai_nthreads <= 1 && kai_cell_pool_trimmable() &&
        (timeout_ms < 0 || timeout_ms > KAI_CELL_POOL_IDLE_NS / 1000000L)) {
        timeout_ms = (int) (KAI_CELL_POOL_IDLE_NS / 1000000L);
        grace = 1;
    }
#endif
    int rc = poll(pfds, (nfds_t) nfds, timeout_ms);
#ifdef KAI_CELL_POOL_ACTIVE
    if (grace && rc == 0) kai_cell_pool_trim();
#endif
    if (kai_nthreads > 1) atomic_store(&kai_reactor_idle, 0);
    int poll_errno = rc < 0 ? kai_errno() : 0;
    if (rc < 0 && poll_errno != EINTR) {
        kai_eprintf("kai: reactor poll() failed: %s\n", strerror(poll_errno));
        kai_exit(1);
    }

    /* Drain in a fixed order under the lock again — the drains unlink
     * from the shared lists and decrement parked_count, and batch the
     * readied fibers (kai_reactor_mark_ready). Even on EINTR (rc < 0) the
     * timer wheel must be drained because a stray signal could have
     * coincided with a deadline expiry. */
    kai_reactor_lock();
    uint64_t now = kai_reactor_now_ns();
    kai_reactor_timer_drain(now);
    if (rc > 0) {
        /* Self-pipe and stdin paths first (these compare against the
         * fixed fds we know up front). */
        for (int i = 0; i < nfds; i++) {
            if (!(pfds[i].revents & (POLLIN | POLLHUP | POLLERR))) continue;
            if (pfds[i].fd == kai_reactor_sigchld_pipe[0]) {
                kai_reactor_sigchld_drain();
            } else if (pfds[i].fd == kai_reactor_filepool_pipe[0]) {
                kai_reactor_filepool_drain();
            } else if (pfds[i].fd == kai_reactor_signal_pipe[0]) {
                kai_reactor_signal_drain();
            } else if (pfds[i].fd == STDIN_FILENO &&
                       kai_reactor_stdin_waiter != NULL) {
                /* Readiness on stdin: promote the parked fiber. POLLHUP /
                 * POLLERR also count, so a closed pipe (EOF) does not strand
                 * the waiter. */
                KaiFiber *f = kai_reactor_stdin_waiter;
                kai_reactor_stdin_waiter = NULL;
                kai_reactor_parked_count--;
                kai_reactor_mark_ready(f);
            }
        }
        /* Socket waiters: separate drain pass because the same fd
         * may appear in both directions (and the read/write masks
         * are disjoint). Each drain handles only the matching list. */
        kai_reactor_socket_drain(&kai_reactor_socket_read_waiters,  pfds, nfds, POLLIN);
        kai_reactor_socket_drain(&kai_reactor_socket_write_waiters, pfds, nfds, POLLOUT);
    }
    /* Timeout-armed recv waiters whose deadline elapsed. Unconditional
     * (like the timer drain): a bare poll timeout with no revents still
     * has to expire them. Runs after the readiness drain above. */
    kai_reactor_socket_read_deadline_drain(now);
    /* A SIGCHLD delivered before we entered poll() may not appear
     * in revents (the signal handler ran but the byte arrived
     * after the kernel snapshot). Always attempt a non-blocking
     * waitpid drain too so children that exited during the
     * micro-window before poll() do not strand their fibers. */
    if (kai_reactor_pid_waiters) {
        kai_reactor_sigchld_drain();
    }
    kai_reactor_unlock();

    if (heap_alloced) free(pfds);

    /* Unpark the batch outside `kai_reactor_mu`, keeping each remote_unpark's
     * slot-lock work out of that critical section. No-op at N=1: the drains
     * unparked inline and the batch is empty. */
    kai_reactor_flush_ready();
#elif KAI_HOST_JS
    uint64_t wake_dl = kai_reactor_timer_first() ? kai_reactor_timer_first()->reactor_deadline_ns : 0;
    kai_flush_stdout();
    kai_wctx_mark();
    double slack_ms = kai_wctx_host_wait(wake_dl ? (double) wake_dl / 1e6 : -1.0);
    if (slack_ms < 0) {
        kai_web_wake_waiters();
        slack_ms = 0;
    }
    kai_reactor_timer_drain(kai_reactor_now_ns() + (uint64_t) (slack_ms * 1e6));
#elif defined(__wasm__) && KAI_HOST_FIBERS
    if (kai_reactor_timer_first() == NULL) {
        kai_eputs("kai: every fiber is parked and nothing can wake one\n");
        kai_exit(1);
    }
    kai_flush_stdout();
    uint64_t now = kai_reactor_now_ns();
    uint64_t wake_dl = kai_reactor_timer_first()->reactor_deadline_ns;
    if (wake_dl > now) {
        uint64_t ns = wake_dl - now;
        struct timespec nap = { (time_t) (ns / 1000000000), (long) (ns % 1000000000) };
        while (nanosleep(&nap, &nap) != 0 && kai_errno() == EINTR) {}
    }
    kai_reactor_timer_drain(kai_reactor_now_ns());
#else
    kai_host_absent("reactor");
#endif
}

/* Link a reactor-parking fiber into the waiter structure its park site stamped,
 * and mark it PARKED, both under `kai_reactor_mu`. Runs on the scheduler root
 * via `kai_drain_commit_stack` AFTER the fiber's exit swap finished writing its
 * ctx — never on the fiber's own stack — so the reactor drain can never resume
 * a half-saved context. The self-pipe poke re-arms a reactor already asleep in
 * poll() with a stale timeout (otherwise a timer linked while poll sleeps is
 * never drained). Only reached at N>1 (the N=1 park sites link inline). */
static void kai_reactor_thread_ensure(void);

static void kai_sched_commit_park(KaiFiber *f) {
    /* Non-reactor park: commit under f's slot lock, not reactor_mu. Its ctx
     * is now saved (the exit swap completed), so publishing it PARKED is
     * safe. Re-check wake_pending: a send that raced the pre-commit window
     * saw us RUNNING and bumped it instead of enqueuing — honour that here
     * by going straight to READY on the steal deque rather than parking. */
    if (f->pending_park == KAI_PARK_SLOT) {
        int home = kai_fiber_slot_lock(f);
        KaiSchedSlot *s = &kai_sched_slots[home];
        /* Clear pending_park before the unlock publishes the new state: a
         * woken fiber can re-park and stamp a fresh reason the instant the
         * state is visible, and a clear landing after that stomps it — the
         * next commit would then park the fiber on no structure at all. */
        f->pending_park = KAI_PARK_NONE;
        if (f->wake_pending > 0) {
            f->wake_pending--;
            f->state = KAI_FIBER_READY;
            f->sched_next = NULL;
            if (s->steal_tail) s->steal_tail->sched_next = f;
            else               s->steal_head = f;
            s->steal_tail = f;
        } else {
            f->state = KAI_FIBER_PARKED;
            atomic_fetch_add(&kai_blocked_fiber_count, 1);
            kai_park_trace(f, "park-slot");
        }
        kai_fiber_slot_unlock_at(home);
        return;
    }
    kai_reactor_thread_ensure();
    kai_reactor_lock();
    int reason = f->pending_park;
    int home = kai_fiber_slot_lock(f);
    f->pending_park = KAI_PARK_NONE;
    /* Cancel-vs-park race: the canceller sets cancel_requested and then
     * detaches+unparks under kai_reactor_mu. A cancel that lands in the
     * pre-commit window finds no waiter to detach, so committing this park
     * would sleep through the flag until the reactor event fires. Re-check
     * here and abort the park; the resume path runs the cancel yield-point
     * check. The gate mirrors kai_check_cancel_yield_point so a fiber whose
     * cancel cannot be delivered (already delivered, no pad) still parks. */
    int cancel_abort = kai_cancel_due(f);
    /* A signo delivered and drained between the park request and this commit
     * will not come through the self-pipe again: take it here. The ready batch
     * belongs to the reactor thread, so this wake does not go through it. */
    int signalled = !cancel_abort && reason == KAI_PARK_SIGNAL && kai_reactor_signal_pending != 0;
    if (signalled) {
        f->reactor_wait_status = kai_reactor_signal_pending;
        kai_reactor_signal_pending = 0;
        f->reactor_fired = 1;
    }
    if (f->wake_pending > 0 || cancel_abort || signalled) {
        /* A wake raced the pre-commit window (or a stale permit survived
         * an earlier park), or a pending cancel must not be slept through:
         * go READY instead of parking on the reactor. The site observes
         * reactor_fired == 0 and re-parks, or unwinds via the cancel pad. */
        if (f->wake_pending > 0) f->wake_pending--;
        f->state = KAI_FIBER_READY;
        f->sched_next = NULL;
        KaiSchedSlot *s = &kai_sched_slots[home];
        if (s->steal_tail) s->steal_tail->sched_next = f;
        else               s->steal_head = f;
        s->steal_tail = f;
        kai_park_trace(f, cancel_abort ? "commit-abort-cancel" : signalled ? "commit-signal" : "commit-abort-wake");
        kai_fiber_slot_unlock_at(home);
        kai_reactor_unlock();
        return;
    }
    f->state = KAI_FIBER_PARKED;
    if (f->pinned_main) atomic_store(&kai_main_on_reactor, 1);
    atomic_fetch_add(&kai_blocked_fiber_count, 1);
    kai_park_trace(f, "park-reactor");
    /* Publish PARKED under the slot lock so wakers (which classify state
     * under that lock) never read a torn transition; the reactor insert
     * below still happens under kai_reactor_mu, and a wake that flips us
     * READY right after the unlock serializes behind it for the disarm. */
    kai_fiber_slot_unlock_at(home);
    switch (reason) {
        case KAI_PARK_TIMER:
            kai_reactor_timer_insert(f);
            break;
        case KAI_PARK_PID:
            f->reactor_next = kai_reactor_pid_waiters;
            kai_reactor_pid_waiters = f;
            break;
        case KAI_PARK_SOCKET_READ:
            f->reactor_next = kai_reactor_socket_read_waiters;
            kai_reactor_socket_read_waiters = f;
            break;
        case KAI_PARK_SOCKET_WRITE:
            f->reactor_next = kai_reactor_socket_write_waiters;
            kai_reactor_socket_write_waiters = f;
            break;
        case KAI_PARK_STDIN:
            kai_reactor_stdin_waiter = f;
            break;
        case KAI_PARK_SIGNAL:
            kai_reactor_signal_waiter = f;
            break;
        case KAI_PARK_FILEPOOL:
            f->reactor_next = kai_reactor_filepool_waiters;
            kai_reactor_filepool_waiters = f;
            break;
        default:
            /* KAI_PARK_NONE should never reach the commit stack. */
            break;
    }
    kai_reactor_parked_count++;
    kai_reactor_unlock();
    kai_reactor_wake();
}

/* Drain the worker's pending-commit stack on its root. Called right after
 * each dispatch swap returns to the root, so every fiber that parked this
 * pass is linked before the loop looks for more work. LIFO order is
 * irrelevant — each fiber lands on its own waiter. */
static void kai_drain_commit_stack(KaiWorker *w) {
    while (w->commit_stack_head) {
        KaiFiber *f = w->commit_stack_head;
        w->commit_stack_head = f->commit_next;
        f->commit_next = NULL;
        kai_sched_commit_park(f);
    }
}

/* Lock the slot that owns fiber `f` and return that slot's index. This
 * guards `f`'s `state` + `awaiters_head` against a concurrent terminate:
 * both the awaiter (check state, link onto the chain) and the target's own
 * trampoline (set state, snapshot the chain) take THIS lock, closing the
 * check-then-link lost-wakeup — an awaiter either observes DONE and skips
 * parking, or is on the chain the terminate walk unparks.
 *
 * `f->home_thread` can change under a work-stealer, so we cannot just lock
 * `slots[f->home_thread]` and trust it: re-read after acquiring and retry
 * if it moved. Once we hold the lock of `f`'s current home, `f` cannot
 * migrate — a thief must take that same slot lock to steal it — so the
 * index stays valid until we release. The trampoline runs on `f`'s own
 * (RUNNING, non-stealable) thread, so it locks the same slot. N=1 has one
 * thread; callers gate these on nthreads>1 (single-thread path unchanged). */
static inline int kai_fiber_slot_lock(KaiFiber *f) {
    for (;;) {
        int home = f->home_thread;
        pthread_mutex_lock(&kai_sched_slots[home].mu);
        if (f->home_thread == home) return home;
        pthread_mutex_unlock(&kai_sched_slots[home].mu);
    }
}
static inline void kai_fiber_slot_unlock_at(int home) {
    pthread_mutex_unlock(&kai_sched_slots[home].mu);
}

/* The thread a fiber must stay on, or -1 when it may migrate. */
static int kai_fiber_pinned_to(KaiFiber *f) {
    if (f->pinned_main) return 0;
    return f->seg_pin ? f->home_thread : -1;
}

/* At N>1 the ready queue lives in the slot (`steal_head`/`steal_tail`), one
 * source of truth shared between the owner (both ends) and thieves (head only),
 * serialized by the slot lock. At N=1 it is a lock-free TLS FIFO. */
static void kai_sched_enqueue(KaiFiber *f) {
    KaiWorker *w = kai_worker_here();
    if (kai_nthreads > 1) {
        /* A pinned fiber goes on its thread's deque wherever the enqueue
         * runs from — routing it to the caller's slot would hand it to that
         * thread, which is exactly the migration the pin forbids. */
        int pin = kai_fiber_pinned_to(f);
        int owner = pin >= 0 ? pin : w->id;
        KaiSchedSlot *s = &kai_sched_slots[owner];
        pthread_mutex_lock(&s->mu);
        /* Publish ownership under the same lock that publishes the fiber
         * onto this slot's steal list: a reader that finds `f` here must
         * see home_thread pointing at this slot, or a cross-thread unpark
         * would lock a slot the fiber is not queued on. */
        f->home_thread = owner;
        f->sched_next = NULL;
        int was_empty = s->steal_tail == NULL;
        if (s->steal_tail) s->steal_tail->sched_next = f;
        else               s->steal_head = f;
        s->steal_tail = f;
        pthread_mutex_unlock(&s->mu);
        /* An owner at its root searches next and takes a lone fiber itself;
         * waking a peer to race it for that fiber is a wasted futex trip. */
        if (!(was_empty && owner == w->id && w->sched && w->active == &w->main_fiber))
            kai_sched_notify_work(owner);
        return;
    }
    f->sched_next = NULL;
    if (w->ready_tail) {
        w->ready_tail->sched_next = f;
    } else {
        w->ready_head = f;
    }
    w->ready_tail = f;
}

static KaiFiber *kai_sched_dequeue(KaiWorker *w) {
    if (kai_nthreads > 1) {
        KaiSchedSlot *s = &kai_sched_slots[w->id];
        pthread_mutex_lock(&s->mu);
        KaiFiber *f = s->steal_head;
        if (f) {
            s->steal_head = f->sched_next;
            if (!s->steal_head) s->steal_tail = NULL;
            f->sched_next = NULL;
        }
        pthread_mutex_unlock(&s->mu);
        if (f && f->pinned_main) atomic_store(&kai_main_on_reactor, 0);
        return f;
    }
    KaiFiber *f = w->ready_head;
    if (!f) return NULL;
    w->ready_head = f->sched_next;
    if (!w->ready_head) w->ready_tail = NULL;
    f->sched_next = NULL;
    return f;
}

/* Steal one fiber from the head of thread `victim`'s ready queue,
 * serialized against that thread's owner by the slot lock. Steal
 * granularity is one fiber (a pointer move). The stolen fiber's
 * home_thread is retargeted to the thief: it now runs, parks, and frees
 * on the thief's thread, so its non-atomic-RC heap stays single-threaded.
 * A fiber only migrates while READY — never mid-run — so nothing on its
 * suspended stack references the victim thread's TLS. */
static KaiFiber *kai_sched_steal_from(int victim, int thief) {
    KaiSchedSlot *s = &kai_sched_slots[victim];
    if (!s->live) return NULL;
    pthread_mutex_lock(&s->mu);
    KaiFiber *f = s->steal_head;
    /* A pinned fiber is not stealable: taking it would run it here. Only
     * the head is a steal candidate, so a pinned head just makes this
     * victim unstealable for now — its owner dequeues it next. A thief is
     * never its own victim, so no thread-id test is needed. */
    if (f && kai_fiber_pinned_to(f) >= 0) f = NULL;
    if (f) {
        s->steal_head = f->sched_next;
        if (!s->steal_head) s->steal_tail = NULL;
        f->sched_next = NULL;
        /* Stamp the new owner under the victim's slot lock so a concurrent
         * remote_unpark that reads home_thread sees a coherent value. */
        f->home_thread = thief;
    }
    pthread_mutex_unlock(&s->mu);
    return f;
}

/* Forward decl: the trampoline drives a fiber's body and walks its
 * awaiter chain on completion. Defined below so it can call the
 * scheduler primitives + kai_apply. */
#if KAI_HOST_FIBERS
static void kai_fiber_trampoline(void);
#endif

/* Fall-off-the-end landing for a fiber context. `uc_link` cannot name a
 * scheduler root directly: the address baked at spawn belongs to the
 * spawning worker, and a stolen fiber would resume a root another thread is
 * running on. Resolve the executing thread's root here instead. */
#if KAI_HOST_FIBERS
static void kai_fiber_uc_link_landing(void);
static ucontext_t *kai_uc_link_target(void);
#endif

/* Link propagation runs in the trampoline's termination tail; the helpers are
 * defined alongside the Link default handler. */
static void kai_fiber_detach_watchers(KaiFiber *self, KaiExitReason reason,
                                      KaiLinkNode **links, KaiMonitorNode **monitors);
static void kai_link_propagate_terminate(KaiFiber *self, KaiLinkNode *ln,
                                         KaiExitReason reason);
/* Observers learn of a target's termination through one push of `target_pid`
 * into observer->mailbox. Defined alongside the Monitor default handler. */
static void kai_monitor_propagate_terminate(KaiMonitorNode *mn);
/* Eager nursery cancel-on-fail — defined alongside the nursery ops
 * further down. */
static void kai_nursery_propagate_failure(KaiFiber *self);

#if defined(__APPLE__) || defined(__clang__)
#  pragma clang diagnostic push
#  pragma clang diagnostic ignored "-Wdeprecated-declarations"
#endif
#if KAI_HOST_STACK_GUARD
/* A slot is [guard page | stack_size bytes], low to high. MAP_NORESERVE keeps
 * a large stack a pure address reservation: pages are committed only as the
 * stack reaches them.
 *
 * Default-size slots come from chunks of KAI_STACK_CHUNK_SLOTS. Where the
 * kernel has MADV_GUARD_INSTALL a guard faults like PROT_NONE without
 * splitting the VMA, so a chunk is one VMA. Otherwise each guard is
 * PROT_NONE, two VMAs per stack; on Linux those are bounded by
 * vm.max_map_count, and past the bound allocation fails rather than hand out
 * an unguarded stack. Other sizes get a mapping and a PROT_NONE guard each. */
#define KAI_STACK_CHUNK_SLOTS 64
#ifndef MADV_GUARD_INSTALL
#  define MADV_GUARD_INSTALL 102
#endif

/* Mappings of other sizes than a fiber's are kept for reuse: mapping and
 * unmapping one per spawn flushes the TLB of every thread. A kept stack holds
 * at most the top KAI_STACK_KEEP_BYTES of what it touched. Linux only. */
#define KAI_STACK_KEPT 32
#define KAI_STACK_KEEP_BYTES ((size_t) 256 * 1024)

typedef struct KaiStackPool {
    pthread_mutex_t mu;
    void  **free_slots;
    size_t  n_free, cap_free;
    size_t  vmas_used, vma_budget;
    int     inited;
    int     madv_guard;
    struct { void *base; size_t size; } kept[KAI_STACK_KEPT];
    int     n_kept;
} KaiStackPool;

#if defined(KAI_SEPARATE_COMPILATION)
extern KaiStackPool kai_stack_pool;
#  if defined(KAI_RUNTIME_OWNER)
KaiStackPool kai_stack_pool = { .mu = PTHREAD_MUTEX_INITIALIZER };
#  endif
#else
static KaiStackPool kai_stack_pool = { .mu = PTHREAD_MUTEX_INITIALIZER };
#endif

static void kai_stack_oom(size_t bytes) {
    kai_eprintf("kai: mmap failed allocating fiber stack (%zu bytes)\n", bytes);
    kai_exit(1);
}

static void kai_stack_vma_exhausted(size_t budget) {
    kai_eprintf("kai: cannot allocate another fiber stack: the %zu-mapping budget "
                "(7/8 of vm.max_map_count) is used and this kernel has no "
                "MADV_GUARD_INSTALL; raise the limit with "
                "`sysctl -w vm.max_map_count=<larger>`\n", budget);
    kai_exit(1);
}

/* Mappings the stacks may hold: most of vm.max_map_count, the rest being for
 * the binary, libraries, heap and thread stacks. */
static size_t kai_stack_vma_budget(void) {
#if defined(__linux__)
    size_t maps = 65530;
    FILE *fp = fopen("/proc/sys/vm/max_map_count", "r");
    if (fp != NULL) {
        unsigned long v = 0;
        if (fscanf(fp, "%lu", &v) == 1 && v > 0) maps = (size_t) v;
        fclose(fp);
    }
    return maps - maps / 8;
#else
    return (size_t) -1;
#endif
}

/* Room for `extra` more free slots; the lock is held. */
static void kai_stack_reserve_free(KaiStackPool *pl, size_t extra) {
    if (pl->n_free + extra <= pl->cap_free) return;
    size_t ncap = pl->cap_free ? pl->cap_free * 2 : 1024;
    while (ncap < pl->n_free + extra) ncap *= 2;
    void **grown = (void **) realloc(pl->free_slots, ncap * sizeof(void *));
    if (grown == NULL) kai_stack_oom(ncap * sizeof(void *));
    pl->free_slots = grown;
    pl->cap_free = ncap;
}

/* Called with the pool lock held and the free list empty. */
static void kai_stack_new_chunk(size_t slot_bytes) {
    KaiStackPool *pl = &kai_stack_pool;
    size_t room = (pl->vma_budget - pl->vmas_used) / 2;
    size_t n = room < KAI_STACK_CHUNK_SLOTS ? room : KAI_STACK_CHUNK_SLOTS;
    if (n == 0) kai_stack_vma_exhausted(pl->vma_budget);
    char *chunk;
    /* A host that refuses the reservation (RLIMIT_AS, strict overcommit) gets
     * smaller chunks down to one slot. */
    for (;;) {
        chunk = (char *) mmap(NULL, slot_bytes * n, PROT_READ | PROT_WRITE, kai_stack_map_flags(), -1, 0);
        if (chunk != (char *) MAP_FAILED || n == 1) break;
        n /= 2;
    }
    if (chunk == (char *) MAP_FAILED) kai_stack_oom(slot_bytes * n);
    size_t page = kai_page_size();
    for (size_t i = 0; i < n; i++) {
        char *guard = chunk + i * slot_bytes;
        int rc = pl->madv_guard ? madvise(guard, page, MADV_GUARD_INSTALL)
                                : mprotect(guard, page, PROT_NONE);
        if (rc != 0) {
            kai_eprintf("kai: installing a fiber stack guard page failed\n");
            kai_exit(1);
        }
    }
    kai_stack_reserve_free(pl, n);
    for (size_t i = n; i-- > 0;) pl->free_slots[pl->n_free++] = chunk + i * slot_bytes;
    pl->vmas_used += 2 * n;
}

static int kai_stack_probe_madv_guard(void) {
#if defined(__linux__)
    size_t page = kai_page_size();
    void *p = mmap(NULL, 2 * page, PROT_READ | PROT_WRITE, kai_stack_map_flags(), -1, 0);
    if (p == MAP_FAILED) return 0;
    int ok = madvise(p, page, MADV_GUARD_INSTALL) == 0;
    munmap(p, 2 * page);
    return ok;
#else
    return 0;
#endif
}

static void kai_stack_pool_init(KaiStackPool *pl) {
    if (!pl->inited) {
        pl->madv_guard = kai_stack_probe_madv_guard();
        pl->vma_budget = pl->madv_guard ? (size_t) -1 : kai_stack_vma_budget();
        const char *report = getenv("KAI_FIBER_STACK_REPORT");
        if (report != NULL && *report == '1') {
            kai_eprintf("kai: fiber stack guards: %s\n", pl->vma_budget == (size_t) -1 ? "vma-free" : "prot-none");
        }
        pl->inited = 1;
    }
}

/* A kept mapping of that size, or NULL. The lock is held. */
static void *kai_stack_take_kept(KaiStackPool *pl, size_t stack_size) {
    for (int i = pl->n_kept; i-- > 0;) {
        if (pl->kept[i].size != stack_size) continue;
        void *base = pl->kept[i].base;
        pl->kept[i] = pl->kept[--pl->n_kept];
        return base;
    }
    return NULL;
}

/* Keeps the mapping if there is room; the caller unmaps it otherwise. */
static int kai_stack_keep(KaiStackPool *pl, void *base, size_t stack_size) {
#if defined(__linux__)
    if (stack_size > KAI_STACK_KEEP_BYTES) {
        madvise((char *) base + kai_page_size(), stack_size - KAI_STACK_KEEP_BYTES, MADV_DONTNEED);
    }
    pthread_mutex_lock(&pl->mu);
    int room = pl->n_kept < KAI_STACK_KEPT;
    if (room) {
        pl->kept[pl->n_kept].base = base;
        pl->kept[pl->n_kept++].size = stack_size;
    }
    pthread_mutex_unlock(&pl->mu);
    return room;
#else
    (void) pl; (void) base; (void) stack_size;
    return 0;
#endif
}

static void *kai_stack_map(size_t stack_size) {
    size_t page = kai_page_size();
    size_t total = stack_size + page;
    KaiStackPool *pl = &kai_stack_pool;
    pthread_mutex_lock(&pl->mu);
    kai_stack_pool_init(pl);
    if (stack_size != kai_fiber_stack_size()) {
        void *kept = kai_stack_take_kept(pl, stack_size);
        if (kept) {
            pthread_mutex_unlock(&pl->mu);
            return kept;
        }
        if (pl->vma_budget - pl->vmas_used < 2) kai_stack_vma_exhausted(pl->vma_budget);
        pl->vmas_used += 2;
        pthread_mutex_unlock(&pl->mu);
        void *region = mmap(NULL, total, PROT_READ | PROT_WRITE, kai_stack_map_flags(), -1, 0);
        if (region == MAP_FAILED) kai_stack_oom(total);
        if (mprotect(region, page, PROT_NONE) != 0) {
            kai_eprintf("kai: mprotect guard page failed for fiber stack\n");
            munmap(region, total);
            kai_exit(1);
        }
        return region;
    }
    if (pl->n_free == 0) kai_stack_new_chunk(total);
    void *slot = pl->free_slots[--pl->n_free];
    pthread_mutex_unlock(&pl->mu);
    return slot;
}

static void kai_stack_unmap(void *base, size_t stack_size) {
    size_t page = kai_page_size();
    KaiStackPool *pl = &kai_stack_pool;
    if (stack_size != kai_fiber_stack_size()) {
        if (kai_stack_keep(pl, base, stack_size)) return;
        munmap(base, stack_size + page);
        pthread_mutex_lock(&pl->mu);
        pl->vmas_used -= 2;
        pthread_mutex_unlock(&pl->mu);
        return;
    }
    /* The guard page is left alone; only the stack proper is released.
     * macOS keeps MADV_FREE pages resident until memory pressure, so a pooled
     * slot would hold every page it ever touched: map fresh pages over it. */
#if defined(__APPLE__)
    if (mmap((char *) base + page, stack_size, PROT_READ | PROT_WRITE,
             kai_stack_map_flags() | MAP_FIXED, -1, 0) == MAP_FAILED) {
        madvise((char *) base + page, stack_size, MADV_FREE);
    }
#else
    madvise((char *) base + page, stack_size, MADV_DONTNEED);
#endif
    pthread_mutex_lock(&pl->mu);
    kai_stack_reserve_free(pl, 1);
    pl->free_slots[pl->n_free++] = base;
    pthread_mutex_unlock(&pl->mu);
}
#elif defined(__wasm__)
/* The "guard" is the page-size prefix, which nothing protects here. */
static void *kai_stack_map(size_t stack_size) {
    void *region = malloc(stack_size + kai_page_size());
    if (region == NULL) {
        kai_eprintf("kai: out of memory allocating fiber stack (%zu bytes)\n", stack_size);
        kai_exit(1);
    }
    return region;
}
static void kai_stack_unmap(void *base, size_t stack_size) {
    (void) stack_size;
    free(base);
}
#endif

#if KAI_HOST_FIBERS
#define KAI_CTX_END_RECORD 16

#if defined(__APPLE__)
/* makecontext zeroes the whole uc_stack: hand it the smallest window the host
 * accepts. */
#define KAI_CTX_WINDOW ((size_t) 32 * 1024)
#endif

/* Point `c` at the stack [lo, lo + size). Its top record is kept out of the
 * context and zeroed: the entry's saved frame pointer leads there, and a
 * frame walker stops on it instead of reading past the stack. TRAP (macOS):
 * makecontext bzeroes the whole uc_stack, which commits every page of a
 * reserved stack up front. Hand it only the top window (the smallest the host
 * accepts) instead; the frames below grow on into the rest of the mapping,
 * down to the guard page. */
static void kai_ctx_set_stack(ucontext_t *c, void *lo, size_t size) {
    uintptr_t end = (((uintptr_t) lo + size) & ~(uintptr_t) 15) - KAI_CTX_END_RECORD;
    memset((void *) end, 0, KAI_CTX_END_RECORD);
    size = end - (uintptr_t) lo;
#if defined(__APPLE__)
    if (size > KAI_CTX_WINDOW) {
        lo = (char *) lo + (size - KAI_CTX_WINDOW);
        size = KAI_CTX_WINDOW;
    }
#endif
    c->uc_stack.ss_sp   = lo;
    c->uc_stack.ss_size = size;
}

/* `kai_ctx_set_stack` for the usable region of a fiber's slot, which is zero
 * above its frames. On macOS the window ends on a page boundary one page under
 * the top, whose untouched zeroes are the end record: a window that straddles
 * pages commits a third page per fiber. */
static void kai_ctx_set_fiber_stack(ucontext_t *c, void *lo, size_t size) {
#if defined(__APPLE__)
    size_t usable = size - kai_page_size();
    if (usable > KAI_CTX_WINDOW) {
        c->uc_stack.ss_sp   = (char *) lo + (usable - KAI_CTX_WINDOW);
        c->uc_stack.ss_size = KAI_CTX_WINDOW;
        return;
    }
#endif
    kai_ctx_set_stack(c, lo, size);
}
#endif

/* Initialise a freshly-allocated KaiFiber's ucontext + private stack. Sets
 * f->ctx so it can be a swapcontext target; fills uc_link as a fallback (the
 * trampoline always exits via setcontext, so uc_link is reachable only on a
 * runtime bug). The thunk slot must be filled by the caller before the fiber
 * runs. */
static void kai_fiber_init_ctx_sized(KaiFiber *f, size_t stack_size) {
#if KAI_HOST_FIBERS
#if defined(__wasm__)
    kai_wctx_mark();
#endif
    kai_install_fiber_sigsegv_handler();
    if (getcontext(&f->ctx) != 0) {
        kai_eprintf("kai: getcontext failed for new fiber\n");
        kai_exit(1);
    }
    {
        size_t ps = kai_page_size();
        if (stack_size % ps != 0) stack_size = ((stack_size / ps) + 1) * ps;
    }
    f->stack_size = stack_size;
    /* stack_base is the guard page (the mapping base); the usable region of
     * stack_size bytes starts one page above it. */
    void *region = kai_stack_map(f->stack_size);
    f->stack_base = region;
    kai_ctx_set_fiber_stack(&f->ctx, (char *) region + kai_page_size(), f->stack_size);
    f->ctx.uc_link          = kai_uc_link_target();
    makecontext(&f->ctx, kai_fiber_trampoline, 0);
#else
    (void) f; (void) stack_size;
    KAI_WASI_NEEDS_SWITCH();
    kai_fibers_absent();
#endif
}

static void kai_fiber_init_ctx(KaiFiber *f) {
    kai_fiber_init_ctx_sized(f, kai_fiber_stack_size());
}

