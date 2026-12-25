#include "layout.h"

int64_t pair_sum(struct pair p) { return (int64_t) p.a + p.b; }
struct pair pair_swap(struct pair p) { struct pair r = { p.b, p.a }; return r; }
int64_t event_total(Event e) { return e.type * 100 + e.count; }
void body_fill(Body *b) { b->pos.a = 3; b->pos.b = 4; b->weight = 2.5f; }
int64_t tagged_sum(Tagged t) { return t.tag + t.body.pos.a + t.body.pos.b; }
