/* Waiting for a compile slot: what it costs, and that a freed slot is taken whoever waits.
   Usage: slot_wait <scratch-dir>. Exits non-zero after naming the case that failed. */
#include <fcntl.h>
#include <sys/file.h>
#include <sys/mman.h>
#include <sys/wait.h>

/* Lock calls and opens of every process, counted in shared memory. */
static long *calls;
static int counted_flock(int fd, int op) { __sync_fetch_and_add(calls, 1); return flock(fd, op); }
#define flock counted_flock
#define open(...) (__sync_fetch_and_add(calls, 1), open(__VA_ARGS__))
#include "../tools/kai/cli_budget.c"

#define SLOTS 16
#define WAITERS 40
#define LIMIT_SECONDS 20

static int64_t slot[SLOTS];
static pid_t child[WAITERS];
static int failed;

static void check(const char *name, int ok) {
    printf("%s slot wait: %s\n", ok ? "ok  " : "FAIL", name);
    if (!ok) failed = 1;
}

/* A child that waits for a slot of `n`, then exits with 0 when it got one. */
static pid_t waiter(const char *dir, int64_t n) {
    fflush(stdout);
    pid_t p = fork();
    if (p != 0) return p;
    for (int i = 0; i < MAX_HELD; i++)
        if (in_use[i]) { in_use[i] = 0; close(held[i].fd); }
    _exit(kaicli_slot_wait(dir, n) >= 0 ? 0 : 1);
}

/* 1 when `p` exits with 0 within the limit; a child that does not is killed. */
static int got_slot(pid_t p) {
    int st;
    for (int i = 0; i < LIMIT_SECONDS * 100; i++) {
        if (waitpid(p, &st, WNOHANG) == p) return WIFEXITED(st) && WEXITSTATUS(st) == 0;
        sleep_ms(10);
    }
    kill(p, SIGKILL);
    waitpid(p, &st, 0);
    return 0;
}

static void end(pid_t p) {
    kill(p, SIGKILL);
    waitpid(p, NULL, 0);
}

static void take_all(const char *dir) {
    for (int i = 0; i < SLOTS; i++) slot[i] = kaicli_slot_try(dir, SLOTS);
}

int main(int argc, char **argv) {
    if (argc != 2) return 2;
    const char *dir = argv[1];
    calls = mmap(NULL, sizeof *calls, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANON, -1, 0);
    if (calls == MAP_FAILED) return 2;
    take_all(dir);

    /* One poller scans every SCAN_MS and each other waiter once per tick; every waiter
       opens the pool once. Twice that, so only a cost per waiter and scan exceeds it. */
    long before = *calls;
    for (int i = 0; i < WAITERS; i++) child[i] = waiter(dir, SLOTS);
    sleep(3);
    long spent = *calls - before;
    long bound = 2 * (3 * (1000 / SCAN_MS) * SLOTS + WAITERS * SLOTS * (3 + 2));
    printf("     %d waiters, 3 s: %ld calls, at most %ld\n", WAITERS, spent, bound);
    check("many waiters cost about what one does", spent <= bound);
    kaicli_slot_release(slot[SLOTS - 1]);
    int all = 1;
    for (int i = 0; i < WAITERS; i++) all &= got_slot(child[i]);
    check("one freed slot serves every waiter in turn", all);
    slot[SLOTS - 1] = kaicli_slot_try(dir, SLOTS);

    pid_t first = waiter(dir, SLOTS);
    sleep_ms(500);
    pid_t second = waiter(dir, SLOTS);
    sleep_ms(500);
    end(first);
    kaicli_slot_release(slot[3]);
    check("a killed poller passes the turn on", got_slot(second));
    slot[3] = kaicli_slot_try(dir, SLOTS);

    first = waiter(dir, SLOTS);
    sleep_ms(500);
    kill(first, SIGSTOP);
    second = waiter(dir, SLOTS);
    sleep_ms(500);
    kaicli_slot_release(slot[5]);
    check("a suspended poller does not stop the others", got_slot(second));
    end(first);
    slot[5] = kaicli_slot_try(dir, SLOTS);

    first = waiter(dir, 1);
    sleep_ms(500);
    kaicli_slot_release(slot[7]);
    second = waiter(dir, SLOTS);
    check("a waiter on a smaller pool does not hold up a larger one", got_slot(second));
    end(first);

    check("an unusable directory is no slot, not a wait",
          kaicli_slot_wait("/dev/null/jobs", SLOTS) == SLOT_UNAVAILABLE);
    return failed;
}
