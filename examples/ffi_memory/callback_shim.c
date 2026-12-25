#include <stdint.h>

/* Calls `cb` on 0..n-1 and sums what it returns. */
int64_t cb_fold(int32_t n, int64_t (*cb)(int32_t, int64_t), int64_t k) {
    int64_t s = 0;
    for (int32_t i = 0; i < n; i++) s += cb(i, k);
    return s;
}

/* A callback C keeps and calls after the call that handed it over returned. */
static double (*kept)(double);
void cb_keep(double (*cb)(double)) { kept = cb; }
double cb_call_kept(double x) { return kept(x); }
