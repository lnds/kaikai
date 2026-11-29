#ifndef KAI_RUNTIME_TIME_SCALE_H
#define KAI_RUNTIME_TIME_SCALE_H

/* KAI_TIME_SCALE: how many times faster than real time the program's clock
 * runs. The monotonic clock a program reads advances by that factor, and a wait
 * it asks for lasts its budget divided by it. The timer wheel and the
 * runtime's own pauses stay in real time. */

#if KAI_SCHED_DECL_ONLY
KAI_SCHED_FN uint64_t kai_time_scaled_now_ns(uint64_t real_ns);
KAI_SCHED_FN uint64_t kai_time_real_wait_ns(uint64_t ns);
#else
/* The ceiling keeps days of scaled time inside an `Int` of nanoseconds. */
#define KAI_TIME_SCALE_MIN 0.001
#define KAI_TIME_SCALE_MAX 10000.0
#define KAI_TIME_WAIT_MAX_NS 4000000000000000000ULL

static double   kai_time_scale     = 1.0;
static uint64_t kai_time_origin_ns = 0;

__attribute__((constructor)) static void kai_time_scale_init(void) {
    const char *env = getenv("KAI_TIME_SCALE");
    if (!env || !*env) return;
    char *end = NULL;
    double parsed = strtod(env, &end);
    struct timespec ts;
    if (end == env || *end != '\0' ||
        !(parsed >= KAI_TIME_SCALE_MIN && parsed <= KAI_TIME_SCALE_MAX)) {
        kai_eprintf("kai: KAI_TIME_SCALE=%s out of range [0.001, 10000]; using 1\n", env);
        return;
    }
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) return;
    kai_time_origin_ns = (uint64_t) ts.tv_sec * 1000000000ULL + (uint64_t) ts.tv_nsec;
    kai_time_scale = parsed;
}

/* Scales the time elapsed since startup, so readings stay near the real ones. */
KAI_SCHED_FN uint64_t kai_time_scaled_now_ns(uint64_t real_ns) {
    if (kai_time_scale == 1.0) return real_ns;
    return kai_time_origin_ns +
           (uint64_t) ((double) (real_ns - kai_time_origin_ns) * kai_time_scale);
}

/* Rounded up, so the scaled clock advances at least `ns` across the wait. */
KAI_SCHED_FN uint64_t kai_time_real_wait_ns(uint64_t ns) {
    if (kai_time_scale == 1.0 || ns == 0) return ns;
    double real = (double) ns / kai_time_scale;
    if (real >= (double) KAI_TIME_WAIT_MAX_NS) return KAI_TIME_WAIT_MAX_NS;
    return (uint64_t) real + 1;
}
#endif

#endif
