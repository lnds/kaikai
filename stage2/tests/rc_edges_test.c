/* The counts kai_incref and kai_decref tell apart: plain, immortal, atomic,
 * and the traps at the end of the plain and the atomic range. Each case runs
 * with the ledger off and on, since the ledger takes the out-of-line path. */

#include "runtime.h"
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

static int failed = 0;

static void check(const char *what, int cond) {
    if (!cond) {
        fprintf(stderr, "FAIL (ledger %s): %s\n", kai_rc_traffic_on ? "on" : "off", what);
        failed = 1;
    }
}

static KaiValue *cell(int32_t rc) {
    KaiValue *v = kai_cons(kai_int(1), kai_nil());
    v->rc = rc;
    return v;
}

static void release(KaiValue *v) {
    v->rc = 1;
    kai_decref(v);
}

static void steps(const char *what, int32_t from, int32_t up) {
    KaiValue *v = cell(from);
    check(what, kai_incref(v) == v && v->rc == up);
    kai_decref(v);
    check(what, v->rc == from);
    release(v);
}

static int incref_aborts(int32_t rc) {
    pid_t pid = fork();
    if (pid == 0) {
        signal(SIGABRT, SIG_DFL);
        if (!freopen("/dev/null", "w", stderr)) _exit(2);
        kai_incref(cell(rc));
        _exit(0);
    }
    int st = 0;
    waitpid(pid, &st, 0);
    return WIFSIGNALED(st) && WTERMSIG(st) == SIGABRT;
}

static int drops = 0;
static void count_drop(void *p) { (void) p; drops++; }

static void last_owner_frees(const char *what, int32_t rc) {
    static int target;
    KaiValue *v = kai_alloc(KAI_FOREIGN);
    v->as.foreign.ptr = &target;
    v->as.foreign.drop = count_drop;
    v->rc = rc;
    drops = 0;
    kai_incref(v);
    kai_decref(v);
    check(what, drops == 0);
    kai_decref(v);
    check(what, drops == 1);
}

static void counts_move_the_ledger(void) {
    KaiValue *v = cell(1);
    int64_t up = kai_rc_incref_total, down = kai_rc_decref_total;
    kai_incref(v);
    kai_decref(v);
    int64_t want = kai_rc_traffic_on ? 1 : 0;
    check("one dup and one drop are recorded once each",
          kai_rc_incref_total - up == want && kai_rc_decref_total - down == want);
    release(v);
}

int main(void) {
    for (kai_rc_traffic_on = 0; kai_rc_traffic_on < 2; kai_rc_traffic_on++) {
        steps("a plain count moves by one", 1, 2);
        steps("the last plain count is reachable", KAI_RC_SPECIAL - 2, KAI_RC_SPECIAL - 1);
        steps("an atomic count moves by one", KAI_RC_SPECIAL + 1, KAI_RC_SPECIAL + 2);
        steps("an immortal count stays", INT32_MAX, INT32_MAX);
        check("a plain count traps before the atomic range", incref_aborts(KAI_RC_SPECIAL - 1));
        check("an atomic count traps before the immortal one", incref_aborts(INT32_MAX - 1));
        last_owner_frees("a plain cell is freed by its last owner", 1);
        last_owner_frees("an atomic cell is freed by its last owner", KAI_RC_SPECIAL + 1);
        counts_move_the_ledger();
        check("no cell and an immediate pass through",
              kai_incref(NULL) == NULL && kai_incref(kai_int(3)) == kai_int(3));
        kai_decref(NULL);
        kai_decref(kai_int(3));
    }
    return failed;
}
