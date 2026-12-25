#include <stdint.h>
#include <stdlib.h>

typedef struct { int64_t id; } Res;

/* Atomic: a handle shared with fibers may be freed on any worker thread. */
static int64_t live, freed;

void *dr_open(int64_t id) {
    Res *r = malloc(sizeof *r);
    r->id = id;
    __atomic_add_fetch(&live, 1, __ATOMIC_SEQ_CST);
    return r;
}
void *dr_maybe(int64_t id) { return id < 0 ? NULL : dr_open(id); }
int32_t dr_open_out(void **out, int64_t id) {
    if (id < 0) return -1;
    *out = dr_open(id);
    return 0;
}
int64_t dr_id(void *r) { return ((Res *) r)->id; }
void dr_free(void *r) {
    __atomic_add_fetch(&freed, 1, __ATOMIC_SEQ_CST);
    __atomic_sub_fetch(&live, 1, __ATOMIC_SEQ_CST);
    free(r);
}
int64_t dr_live(void) { return __atomic_load_n(&live, __ATOMIC_SEQ_CST); }
int64_t dr_freed(void) { return __atomic_load_n(&freed, __ATOMIC_SEQ_CST); }
