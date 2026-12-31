/* Machine-wide compile-slot budget: a GNU make jobserver client under
   `make -j`, else flock'ed slot files (a dead process frees its slot). */
#define _XOPEN_SOURCE 700
#define _DEFAULT_SOURCE
#define _DARWIN_C_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <unistd.h>

#define MAX_HELD 256

typedef struct { int fd; char tok; } Held;

static Held held[MAX_HELD];
static int in_use[MAX_HELD];
static int jr = -2, jw = -2;
static int implicit_taken;
static int armed;

/* 1 when there is a jobserver, its read and write ends left in jr and jw; else 0. */
static int jobserver(void) {
    if (jr != -2) return jr >= 0;
    jr = jw = -1;
    const char *mf = getenv("MAKEFLAGS");
    const char *p = mf ? strstr(mf, "--jobserver-auth=") : NULL;
    if (!p) p = mf ? strstr(mf, "--jobserver-fds=") : NULL;
    if (!p) return 0;
    p = strchr(p, '=') + 1;
    if (strncmp(p, "fifo:", 5) == 0) {
        char path[1024];
        size_t n = strcspn(p + 5, " \t");
        if (n >= sizeof(path)) return 0;
        memcpy(path, p + 5, n);
        path[n] = 0;
        int f = open(path, O_RDWR | O_NONBLOCK | O_CLOEXEC);
        if (f < 0) return 0;
        jr = jw = f;
        return 1;
    }
    int r, w;
    if (sscanf(p, "%d,%d", &r, &w) != 2 || r < 0 || w < 0) return 0;
    if (fcntl(r, F_GETFD) < 0 || fcntl(w, F_GETFD) < 0) return 0;
    jr = r;
    jw = w;
    return 1;
}

static void give_back(const Held *h) {
    if (h->fd < 0) {
        if (h->tok) {
            ssize_t w = write(jw, &h->tok, 1);
            (void) w;
        }
    } else {
        close(h->fd);
    }
}

static void release_all(void) {
    for (int i = 0; i < MAX_HELD; i++)
        if (in_use[i]) {
            in_use[i] = 0;
            give_back(&held[i]);
        }
}

static void on_signal(int sig) {
    release_all();
    signal(sig, SIG_DFL);
    raise(sig);
}

static void arm(void) {
    if (armed) return;
    armed = 1;
    atexit(release_all);
    if (jr >= 0) {
        signal(SIGINT, on_signal);
        signal(SIGTERM, on_signal);
        signal(SIGHUP, on_signal);
    }
}

static int64_t record(int fd, char tok) {
    for (int i = 0; i < MAX_HELD; i++)
        if (!in_use[i]) {
            in_use[i] = 1;
            held[i].fd = fd;
            held[i].tok = tok;
            arm();
            return i;
        }
    if (fd >= 0) close(fd);
    else if (tok) { ssize_t w = write(jw, &tok, 1); (void) w; }
    return -1;
}

static void on_alarm(int sig) { (void) sig; }

typedef struct { struct sigaction act; struct itimerval tick; } Alarm;

/* Until alarm_off, a signal every `usec` ends whatever call is blocked. */
static void alarm_on(Alarm *old, int64_t usec) {
    struct sigaction act;
    memset(&act, 0, sizeof act);
    act.sa_handler = on_alarm;
    sigemptyset(&act.sa_mask);
    struct timeval every = { usec / 1000000, usec % 1000000 };
    struct itimerval tick = { every, every };
    sigaction(SIGALRM, &act, &old->act);
    setitimer(ITIMER_REAL, &tick, &old->tick);
}

static void alarm_off(const Alarm *old) {
    setitimer(ITIMER_REAL, &old->tick, NULL);
    sigaction(SIGALRM, &old->act, NULL);
}

/* One token without waiting for it. The pipe may be a blocking one shared with
   make, so its flags are not ours to change, and another client can take the
   token between the poll and the read: a repeating alarm then ends the read. */
static int read_token(char *c) {
    struct pollfd pf = { jr, POLLIN, 0 };
    if (poll(&pf, 1, 0) <= 0) return 0;
    Alarm old;
    alarm_on(&old, 20 * 1000);
    int got = read(jr, c, 1) == 1;
    alarm_off(&old);
    return got;
}

static int64_t try_jobserver(void) {
    if (!implicit_taken) {
        implicit_taken = 1;
        return record(-1, 0);
    }
    char c;
    if (read_token(&c)) return record(-1, c);
    return -1;
}

#define SLOT_NONE (-1)
#define SLOT_UNAVAILABLE (-2)

#define MAX_KEPT 64
#define SCAN_MS 10
#define TURN_TICK_USEC (1000 * 1000)
#define REOPEN_SECONDS 10

static int open_lock(const char *dir, const char *kind, int64_t i) {
    char path[1100];
    snprintf(path, sizeof(path), "%s/%s-%lld", dir, kind, (long long) i);
    return open(path, O_RDWR | O_CREAT | O_CLOEXEC, 0644);
}

/* `kept`, when given, holds the descriptors of the first MAX_KEPT slots from one
   scan to the next (-1: not open): an open costs many times a failed flock.
   `from`, when given, is where the scan starts and is left after the slot taken. */
static int64_t try_flock(const char *dir, int64_t n, int *kept, int64_t *from) {
    int64_t lockable = 0;
    for (int64_t i = from ? *from : 0; i < n; i++) {
        int *keep = kept && i < MAX_KEPT ? &kept[i] : NULL;
        int f = keep && *keep >= 0 ? *keep : open_lock(dir, "slot", i);
        if (keep) *keep = -1;
        if (f < 0) continue;
        if (flock(f, LOCK_EX | LOCK_NB) == 0) {
            if (from) *from = i + 1;
            return record(f, 0);
        }
        if (errno == EWOULDBLOCK) lockable++;
        if (keep) *keep = f;
        else close(f);
    }
    return lockable ? SLOT_NONE : SLOT_UNAVAILABLE;
}

static void close_kept(int *kept) {
    for (int i = 0; i < MAX_KEPT; i++) {
        if (kept[i] >= 0) close(kept[i]);
        kept[i] = -1;
    }
}

static void sleep_ms(long ms) {
    struct timespec ts = { 0, ms * 1000 * 1000 };
    nanosleep(&ts, NULL);
}

static time_t seconds(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec;
}

/* Blocks in the kernel for the turn, a tick at most. A turn that cannot be locked
   counts as taken. */
static int take_turn(int turn) {
    Alarm old;
    alarm_on(&old, TURN_TICK_USEC);
    int taken = flock(turn, LOCK_EX) == 0 || errno != EINTR;
    alarm_off(&old);
    return taken;
}

/* Of the processes waiting on a pool only the one with the turn polls the slots. The
   others also look once per tick, since a suspended process keeps the turn. The turn
   is per pool size: a smaller pool may be full while a larger one has a free slot. */
static int64_t wait_flock(const char *dir, int64_t n) {
    int kept[MAX_KEPT];
    memset(kept, -1, sizeof kept);
    mkdir(dir, 0755);
    int turn = open_lock(dir, "turn", n);
    int polling = turn < 0;
    time_t opened = seconds();
    int64_t h;
    for (;;) {
        if (!polling) polling = take_turn(turn);
        /* A cache clean may have replaced the files. */
        if (seconds() - opened >= REOPEN_SECONDS) {
            close_kept(kept);
            mkdir(dir, 0755);
            opened = seconds();
        }
        h = try_flock(dir, n, kept, NULL);
        if (h != SLOT_NONE) break;
        if (polling) sleep_ms(SCAN_MS);
    }
    close_kept(kept);
    if (turn >= 0) close(turn);
    return h;
}

/* A slot handle (>= 0), -1 when every slot is held, -2 when no slot can be locked (read-only dir). */
static int64_t try_from = 0;

int64_t kaicli_slot_try(const char *dir, int64_t n) {
    if (jobserver()) return try_jobserver();
    mkdir(dir, 0755);
    return try_flock(dir, n, NULL, &try_from);
}

/* Waits for a slot; call only when holding none. A negative result means build without one. */
int64_t kaicli_slot_wait(const char *dir, int64_t n) {
    if (!jobserver()) return wait_flock(dir, n);
    int64_t h;
    while ((h = try_jobserver()) < 0) sleep_ms(25);
    return h;
}

void kaicli_slot_release(int64_t h) {
    if (h < 0 || h >= MAX_HELD || !in_use[h]) return;
    in_use[h] = 0;
    try_from = 0;
    if (held[h].fd < 0 && held[h].tok == 0) implicit_taken = 0;
    give_back(&held[h]);
}
