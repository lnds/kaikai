#include <stdint.h>

typedef struct { int64_t a; int64_t b; int64_t c; } Wide;
typedef struct { Wide *inner; } Holder;

void fm_wide_fill(Wide *t) { t->a = 1; t->b = 2; t->c = 3; }
void fm_wide_fill_arg(Wide *t) { fm_wide_fill(t); }
void fm_wide_fill_nested(const Holder *h) { fm_wide_fill(h->inner); }
void fm_int64(int64_t *out) { *out = -1; }
