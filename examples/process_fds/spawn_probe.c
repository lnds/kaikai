#define _XOPEN_SOURCE 700
#include <pthread.h>
#include <signal.h>
#include <stdatomic.h>
#include <stdint.h>
#include <unistd.h>

static atomic_long forks;

static void count_fork(void) { atomic_fetch_add(&forks, 1); }

/* Counts every fork(2) the process makes from here on. */
int64_t spawn_probe_watch_forks(void) {
    return pthread_atfork(count_fork, NULL, NULL) == 0 ? 0 : -1;
}

int64_t spawn_probe_forks(void) { return atomic_load(&forks); }

/* Closed stdin makes the next pipe(2) land on descriptor 0; an ignored
 * SIGPIPE survives exec unless the spawn resets it. */
int64_t spawn_probe_hostile_parent(void) {
    if (close(STDIN_FILENO) != 0) return -1;
    return signal(SIGPIPE, SIG_IGN) == SIG_ERR ? -1 : 0;
}
