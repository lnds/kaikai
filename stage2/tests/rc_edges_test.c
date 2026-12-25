/* The counts kai_incref and kai_decref tell apart: plain, immortal, atomic,
 * and the traps at the end of the plain and the atomic range. Each case runs
 * with the ledger off and on, since the ledger takes the out-of-line path.
 * Then what the ledger reports: a name and a slot for every tag and, in the
 * trace build, the per-tag flags and one site table over every thread. */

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

static void every_tag_is_counted(void) {
    for (int t = 0; t < KAI_TAG_COUNT; t++) {
        check("every tag has a name", strcmp(kai_rc_tag_name(t), "?") != 0);
    }
    KaiRcLedgerSum before, after;
    kai_rc_ledger_sum(&before);
    release(kai_alloc(KAI_SEQ));
    kai_rc_ledger_sum(&after);
    check("the last tag has a counter", after.alloc_by_tag[KAI_SEQ] - before.alloc_by_tag[KAI_SEQ] == 1);
}

#ifdef KAI_TRACE_RC
/* What `report` writes to stderr. */
static char *reported(void (*report)(void)) {
    static char text[65536];
    FILE *tmp = tmpfile();
    fflush(stderr);
    int saved = dup(2);
    dup2(fileno(tmp), 2);
    report();
    fflush(stderr);
    dup2(saved, 2);
    close(saved);
    rewind(tmp);
    text[fread(text, 1, sizeof text - 1, tmp)] = '\0';
    fclose(tmp);
    return text;
}

static int line_has(const char *text, const char *key, const char *flag) {
    const char *at = strstr(text, key);
    if (!at) return 0;
    const char *end = strchr(at, '\n');
    const char *hit = strstr(at, flag);
    return hit && end && hit < end;
}

static void flags_follow_the_sign(void) {
    kai_rc_free_by_tag[KAI_SEQ] += 1000;
    check("more frees than allocations is DOUBLE", line_has(reported(kai_rc_strict_report), "tag=seq", "DOUBLE"));
    kai_rc_free_by_tag[KAI_SEQ] -= 2000;
    check("fewer frees than allocations is LEAK", line_has(reported(kai_rc_strict_report), "tag=seq", "LEAK"));
    kai_rc_free_by_tag[KAI_SEQ] += 1000;
}

static void *site_from_thread(void *site) {
    for (int i = 0; i < 5; i++) kai_rc_site_record_alloc(site, KAI_CONS);
    return NULL;
}

static void sites_of_every_thread_are_merged(void) {
    static int marker;
    pthread_t t;
    if (pthread_create(&t, NULL, site_from_thread, &marker) != 0) { check("thread", 0); return; }
    pthread_join(t, NULL);
    kai_rc_site_record_free(&marker, KAI_CONS);
    KaiRcSiteTable *sum = kai_rc_site_merge();
    KaiRcSite *s = kai_rc_site_lookup(sum, &marker, KAI_CONS);
    check("a site counts the allocations and frees of every thread", s->allocs == 5 && s->frees == 1);
    free(sum);
}
#endif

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
    every_tag_is_counted();
#ifdef KAI_TRACE_RC
    flags_follow_the_sign();
    sites_of_every_thread_are_merged();
#endif
    return failed;
}
