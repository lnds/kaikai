/* C shim for the FFI v2 opaque-handle fixture. The opaque handle is an
 * ordinary `void *` the driver owns (malloc here, freed by `counter_free`).
 *
 * Standalone — depends only on <stdint.h> / <stdlib.h>, so it links
 * with the kaikai-emitted C without any kaikai headers. */

#include <stdint.h>
#include <stdlib.h>

/* Opaque handle: an external resource the kaikai side threads through
 * but never inspects. The driver owns the lifetime. */
typedef struct { long count; } Counter;

void *counter_new(void) {
    Counter *c = (Counter *) malloc(sizeof(Counter));
    c->count = 0;
    return c;
}

int64_t counter_bump(void *p, int64_t by) {
    Counter *c = (Counter *) p;
    c->count += by;
    return c->count;
}

void counter_free(void *p) { free(p); }
