#include <stddef.h>
#include <stdint.h>
#include <string.h>

typedef struct { uint8_t id[4]; int8_t tag[2]; } Oid;
typedef struct { const char *name; const char *email; int64_t born; } Sig;
typedef struct { size_t len; ptrdiff_t delta; } Span;
typedef struct { int32_t line; int32_t col; } Pos;
typedef struct {
    Pos pos;
    Sig *author;
    Sig *committer;
    void *owner;
    Oid oid;
} Commit;

static int64_t fm_cell = 7;

/* a result pointing into an argument */
const char *fm_suffix(const char *s, size_t n) { return s + strlen(s) - n; }

size_t fm_length(const char *s) { return strlen(s); }
size_t fm_twice(size_t n) { return n * 2; }
ptrdiff_t fm_distance(size_t a, size_t b) { return (ptrdiff_t) a - (ptrdiff_t) b; }
void fm_span(Span *s) { s->len = 4096; s->delta = -16; }
size_t fm_span_len(const Span *s) { return s->len; }

const char *fm_name(int32_t known) { return known ? "ada" : NULL; }
size_t fm_name_length(const char *s) { return s ? strlen(s) : 999; }
void *fm_handle(int32_t known) { return known ? &fm_cell : NULL; }
int64_t fm_read(void *h) { return h ? *(int64_t *) h : -1; }

void fm_scalars(int64_t *n, double *r, int32_t *b, uint32_t *c) {
    *n = -5; *r = 2.5; *b = 1; *c = 'k';
}
void fm_widths(uint8_t *a, int16_t *b, uint32_t *c, size_t *d) {
    *a = 250; *b = -300; *c = 4000000000u; *d = 12;
}
int32_t fm_open(void **out, int64_t value) { fm_cell = value; *out = &fm_cell; return 0; }
int32_t fm_lookup(int32_t known, void **out) {
    if (known) *out = &fm_cell;
    return known ? 0 : -3;
}
void fm_label(const char *prefix, const char **out) { *out = prefix; }
void fm_maybe_label(int32_t known, const char **out) { if (known) *out = "label"; }
int64_t fm_divmod(int64_t a, int64_t *q, int64_t b, int64_t *r) {
    *q = a / b; *r = a % b; return a;
}

static Sig fm_ada = { "ada", "ada@example.org", 1815 };
static Sig fm_bot = { "bot", NULL, 0 };
static Commit fm_head = {
    { 3, 14 }, &fm_ada, NULL, &fm_cell, { { 1, 2, 3, 4 }, { -1, 5 } }
};

const Commit *fm_commit(void) { return &fm_head; }
void fm_commit_out(Commit *c) { *c = fm_head; c->committer = &fm_bot; c->owner = NULL; }
void fm_commit_ptr(const Commit **out) { *out = &fm_head; }
void fm_rewrite_author(void) { fm_ada.born = 1; }

int64_t fm_commit_score(const Commit *c) {
    return c->pos.line + c->pos.col + c->author->born
         + (int64_t) strlen(c->author->name)
         + (c->author->email ? 1000 : 0)
         + (c->committer ? c->committer->born + 100000 : 0)
         + (c->owner ? *(int64_t *) c->owner : 0)
         + c->oid.id[3] + c->oid.tag[0];
}

const Sig *fm_find_sig(int32_t known) { return known ? &fm_bot : NULL; }
int64_t fm_sig_when(const Sig *s) { return s ? s->born : -1; }
int32_t fm_try_sig(int32_t known, const Sig **out) {
    if (known) *out = &fm_bot;
    return known;
}

void fm_oid(Oid *o) {
    for (int i = 0; i < 4; i++) o->id[i] = (uint8_t) (252 + i);
    o->tag[0] = -128; o->tag[1] = 127;
}
int64_t fm_oid_sum(const Oid *o) {
    return o->id[0] + o->id[1] + o->id[2] + o->id[3] + o->tag[0] + o->tag[1];
}

static const unsigned char fm_blob[5] = { 0, 127, 128, 255, 65 };
const void *fm_data(void) { return fm_blob; }
const void *fm_no_data(void) { return NULL; }
size_t fm_data_len(void) { return sizeof fm_blob; }

/* traps */
void fm_no_out(const char **out) { (void) out; }
static Sig fm_nameless = { NULL, NULL, 0 };
const Sig *fm_nameless_sig(void) { return &fm_nameless; }
