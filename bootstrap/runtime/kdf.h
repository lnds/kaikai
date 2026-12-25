/* Password derivation: PBKDF2-HMAC-SHA-256 (RFC 8018) and scrypt (RFC 7914),
 * behind `stdlib/crypto/kdf.kai`. Every buffer that held key material is
 * wiped before it is released. */
#ifndef KAI_RUNTIME_KDF_H
#define KAI_RUNTIME_KDF_H

typedef struct {
    uint32_t h[8];
    uint64_t len;
    size_t fill;
    uint8_t buf[64];
} KaiSha256;

/* Volatile, so the store survives the release of the buffer that follows. */
static void kai_kdf_wipe(void *p, size_t n) {
    volatile uint8_t *b = (volatile uint8_t *) p;
    while (n-- > 0) *b++ = 0;
}

static uint32_t kai_kdf_rotr(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }
static uint32_t kai_kdf_rotl(uint32_t x, int n) { return (x << n) | (x >> (32 - n)); }

static void kai_sha256_compress(uint32_t h[8], const uint8_t *p) {
    static const uint32_t k[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
        0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
        0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
        0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
        0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
        0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
        0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
        0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
    };
    uint32_t w[64], v[8];
    for (int i = 0; i < 16; i++)
        w[i] = ((uint32_t) p[4 * i] << 24) | ((uint32_t) p[4 * i + 1] << 16)
             | ((uint32_t) p[4 * i + 2] << 8) | (uint32_t) p[4 * i + 3];
    for (int i = 16; i < 64; i++) {
        uint32_t s0 = kai_kdf_rotr(w[i - 15], 7) ^ kai_kdf_rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
        uint32_t s1 = kai_kdf_rotr(w[i - 2], 17) ^ kai_kdf_rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    for (int i = 0; i < 8; i++) v[i] = h[i];
    for (int i = 0; i < 64; i++) {
        uint32_t a = v[0], e = v[4];
        uint32_t t1 = v[7] + (kai_kdf_rotr(e, 6) ^ kai_kdf_rotr(e, 11) ^ kai_kdf_rotr(e, 25))
                    + ((e & v[5]) ^ (~e & v[6])) + k[i] + w[i];
        uint32_t t2 = (kai_kdf_rotr(a, 2) ^ kai_kdf_rotr(a, 13) ^ kai_kdf_rotr(a, 22))
                    + ((a & v[1]) ^ (a & v[2]) ^ (v[1] & v[2]));
        for (int j = 7; j > 0; j--) v[j] = v[j - 1];
        v[4] += t1;
        v[0] = t1 + t2;
    }
    for (int i = 0; i < 8; i++) h[i] += v[i];
}

static void kai_sha256_init(KaiSha256 *s) {
    static const uint32_t h0[8] = {
        0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19
    };
    memcpy(s->h, h0, sizeof h0);
    s->len = 0;
    s->fill = 0;
}

static void kai_sha256_update(KaiSha256 *s, const uint8_t *p, size_t n) {
    s->len += n;
    while (n > 0) {
        size_t take = 64 - s->fill < n ? 64 - s->fill : n;
        memcpy(s->buf + s->fill, p, take);
        s->fill += take;
        p += take;
        n -= take;
        if (s->fill == 64) {
            kai_sha256_compress(s->h, s->buf);
            s->fill = 0;
        }
    }
}

static void kai_sha256_final(KaiSha256 *s, uint8_t out[32]) {
    uint64_t bits = s->len * 8;
    s->buf[s->fill++] = 0x80;
    if (s->fill > 56) {
        memset(s->buf + s->fill, 0, 64 - s->fill);
        kai_sha256_compress(s->h, s->buf);
        s->fill = 0;
    }
    memset(s->buf + s->fill, 0, 56 - s->fill);
    for (int i = 0; i < 8; i++) s->buf[56 + i] = (uint8_t) (bits >> (56 - 8 * i));
    kai_sha256_compress(s->h, s->buf);
    for (int i = 0; i < 32; i++) out[i] = (uint8_t) (s->h[i / 4] >> (24 - 8 * (i % 4)));
}

/* The states of HMAC after its two key pads: every MAC under one key resumes
 * from a copy of them, so the pads are hashed once per derivation. */
typedef struct {
    KaiSha256 inner;
    KaiSha256 outer;
} KaiHmac256;

static void kai_hmac256_init(KaiHmac256 *m, const uint8_t *key, size_t n) {
    uint8_t block[64] = {0}, pad[64];
    if (n > 64) {
        kai_sha256_init(&m->inner);
        kai_sha256_update(&m->inner, key, n);
        kai_sha256_final(&m->inner, block);
    } else if (n > 0) {
        memcpy(block, key, n);
    }
    for (int i = 0; i < 64; i++) pad[i] = block[i] ^ 0x36;
    kai_sha256_init(&m->inner);
    kai_sha256_update(&m->inner, pad, 64);
    for (int i = 0; i < 64; i++) pad[i] = block[i] ^ 0x5c;
    kai_sha256_init(&m->outer);
    kai_sha256_update(&m->outer, pad, 64);
    kai_kdf_wipe(block, sizeof block);
    kai_kdf_wipe(pad, sizeof pad);
}

/* MAC of `a` followed by `b`. `out` may alias either. */
static void kai_hmac256(const KaiHmac256 *m, const uint8_t *a, size_t an,
                        const uint8_t *b, size_t bn, uint8_t out[32]) {
    KaiSha256 s = m->inner;
    kai_sha256_update(&s, a, an);
    kai_sha256_update(&s, b, bn);
    kai_sha256_final(&s, out);
    s = m->outer;
    kai_sha256_update(&s, out, 32);
    kai_sha256_final(&s, out);
    kai_kdf_wipe(&s, sizeof s);
}

static void kai_pbkdf2_sha256(const KaiHmac256 *m, const uint8_t *salt, size_t salt_n,
                              uint64_t iterations, uint8_t *out, size_t len) {
    uint8_t u[32], t[32];
    for (uint32_t block = 1; len > 0; block++) {
        uint8_t index[4] = {
            (uint8_t) (block >> 24), (uint8_t) (block >> 16), (uint8_t) (block >> 8), (uint8_t) block
        };
        kai_hmac256(m, salt, salt_n, index, 4, u);
        memcpy(t, u, 32);
        for (uint64_t i = 1; i < iterations; i++) {
            kai_hmac256(m, u, 32, NULL, 0, u);
            for (int j = 0; j < 32; j++) t[j] ^= u[j];
        }
        size_t take = len < 32 ? len : 32;
        memcpy(out, t, take);
        out += take;
        len -= take;
    }
    kai_kdf_wipe(u, sizeof u);
    kai_kdf_wipe(t, sizeof t);
}

/* Salsa20/8 of `b ^= in`, in place. */
static void kai_scrypt_salsa(uint32_t b[16], const uint32_t *in) {
    static const uint8_t quarter[8][4] = {
        {0, 4, 8, 12}, {5, 9, 13, 1}, {10, 14, 2, 6}, {15, 3, 7, 11},
        {0, 1, 2, 3}, {5, 6, 7, 4}, {10, 11, 8, 9}, {15, 12, 13, 14}
    };
    uint32_t x[16];
    for (int i = 0; i < 16; i++) x[i] = b[i] ^= in[i];
    for (int round = 0; round < 8; round += 2) {
        for (int q = 0; q < 8; q++) {
            const uint8_t *i = quarter[q];
            x[i[1]] ^= kai_kdf_rotl(x[i[0]] + x[i[3]], 7);
            x[i[2]] ^= kai_kdf_rotl(x[i[1]] + x[i[0]], 9);
            x[i[3]] ^= kai_kdf_rotl(x[i[2]] + x[i[1]], 13);
            x[i[0]] ^= kai_kdf_rotl(x[i[3]] + x[i[2]], 18);
        }
    }
    for (int i = 0; i < 16; i++) b[i] += x[i];
}

/* BlockMix of the `2r` 64-byte blocks of `in` into `out`. */
static void kai_scrypt_block_mix(const uint32_t *in, uint32_t *out, size_t r) {
    uint32_t x[16];
    memcpy(x, in + (2 * r - 1) * 16, sizeof x);
    for (size_t i = 0; i < 2 * r; i++) {
        kai_scrypt_salsa(x, in + i * 16);
        memcpy(out + (i / 2 + (i & 1) * r) * 16, x, sizeof x);
    }
}

/* ROMix of one `128r`-byte block; `v` holds `n` blocks and `xy` two. */
static void kai_scrypt_romix(uint8_t *block, size_t r, size_t n, uint32_t *v, uint32_t *xy) {
    size_t words = 32 * r;
    uint32_t *x = xy, *y = xy + words;
    for (size_t k = 0; k < words; k++)
        x[k] = (uint32_t) block[4 * k] | ((uint32_t) block[4 * k + 1] << 8)
             | ((uint32_t) block[4 * k + 2] << 16) | ((uint32_t) block[4 * k + 3] << 24);
    /* `n` is even, so each pair of steps leaves the block back in `x`. */
    for (size_t i = 0; i < n; i += 2) {
        memcpy(v + i * words, x, words * 4);
        kai_scrypt_block_mix(x, y, r);
        memcpy(v + (i + 1) * words, y, words * 4);
        kai_scrypt_block_mix(y, x, r);
    }
    for (size_t i = 0; i < n; i += 2) {
        const uint32_t *vj = v + (x[words - 16] & (n - 1)) * words;
        for (size_t k = 0; k < words; k++) x[k] ^= vj[k];
        kai_scrypt_block_mix(x, y, r);
        vj = v + (y[words - 16] & (n - 1)) * words;
        for (size_t k = 0; k < words; k++) y[k] ^= vj[k];
        kai_scrypt_block_mix(y, x, r);
    }
    for (size_t k = 0; k < 4 * words; k++) block[k] = (uint8_t) (x[k / 4] >> (8 * (k % 4)));
}

static int64_t kai_kdf_int(KaiValue *v) {
    int64_t n = kai_intf(v);
    kai_decref(v);
    return n;
}

/* A copy of the `[Int]` byte list `xs`, or NULL when it is not a list or
 * an element is not in 0..255. Checked in full before the copy: a range
 * can name more elements than memory holds. */
static uint8_t *kai_kdf_bytes(KaiValue *xs, size_t *len) {
    KaiSeqIt it;
    size_t n = 0;
    kai_seq_it_init(&it, xs);
    for (KaiValue *x = kai_seq_it_next(&it); x; x = kai_seq_it_next(&it), n++) {
        int64_t b = kai_kdf_int(x);
        if (b < 0 || b > 255) return NULL;
    }
    if (!kai_seq_it_at_end(&it)) return NULL;
    uint8_t *out = (uint8_t *) kai_heap_malloc(n > 0 ? n : 1);
    size_t i = 0;
    kai_seq_it_init(&it, xs);
    for (KaiValue *x = kai_seq_it_next(&it); x; x = kai_seq_it_next(&it))
        out[i++] = (uint8_t) kai_kdf_int(x);
    *len = n;
    return out;
}

static void kai_kdf_release(uint8_t *p, size_t n) {
    if (!p) return;
    kai_kdf_wipe(p, n);
    kai_heap_free(p);
}

/* RFC 8018 bounds a derived key to 2^32-1 blocks of the hash. */
static int kai_kdf_length_ok(int64_t len) {
    return len >= 1 && len <= (int64_t) UINT32_MAX * 32 && (uint64_t) len <= SIZE_MAX;
}

static KaiValue *kai_kdf_none(void) { return kai_variant_u(1, "None", 0, 0, NULL); }

/* `Some` of the bytes of `p` as a `[Int]`; wipes and releases `p`. */
static KaiValue *kai_kdf_some(uint8_t *p, size_t n) {
    KaiValue *acc = kai_nil();
    for (size_t i = n; i-- > 0;) acc = kai_cons(kai_int(p[i]), acc);
    kai_kdf_release(p, n);
    return kai_variant_u(0, "Some", 1, 0, (KaiVarSlot[]){{.ptr = acc}});
}

static KaiValue *kai_core_pbkdf2_hmac_sha256(KaiValue *password, KaiValue *salt,
                                             KaiValue *iterations_v, KaiValue *length_v) {
    int64_t iterations = kai_kdf_int(iterations_v), length = kai_kdf_int(length_v);
    size_t pw_n = 0, salt_n = 0;
    uint8_t *pw = kai_kdf_bytes(password, &pw_n);
    uint8_t *st = kai_kdf_bytes(salt, &salt_n);
    kai_decref(password);
    kai_decref(salt);
    KaiValue *result;
    if (pw && st && iterations >= 1 && kai_kdf_length_ok(length)) {
        uint8_t *out = (uint8_t *) kai_heap_malloc((size_t) length);
        KaiHmac256 m;
        kai_hmac256_init(&m, pw, pw_n);
        kai_pbkdf2_sha256(&m, st, salt_n, (uint64_t) iterations, out, (size_t) length);
        kai_kdf_wipe(&m, sizeof m);
        result = kai_kdf_some(out, (size_t) length);
    } else {
        result = kai_kdf_none();
    }
    kai_kdf_release(pw, pw_n);
    kai_kdf_release(st, salt_n);
    return result;
}

/* RFC 7914: `n` a power of two above 1 and below 2^(16r), `r * p` below
 * 2^30, and every working buffer addressable. */
static int kai_scrypt_params_ok(int64_t n, int64_t r, int64_t p) {
    const int64_t limit = (int64_t) 1 << 30;
    if (n < 2 || (n & (n - 1)) != 0 || n > ((int64_t) 1 << 32)) return 0;
    if (r < 1 || p < 1 || r >= limit || p >= limit || r * p >= limit) return 0;
    if (r == 1 && n >= 65536) return 0;
    return (uint64_t) n <= SIZE_MAX / 128 / (uint64_t) r
        && (uint64_t) (r * p) <= SIZE_MAX / 128;
}

static void kai_scrypt(const uint8_t *pw, size_t pw_n, const uint8_t *salt, size_t salt_n,
                       size_t n, size_t r, size_t p, uint8_t *out, size_t len) {
    size_t block = 128 * r;
    uint8_t *b = (uint8_t *) kai_heap_malloc(block * p);
    uint32_t *v = (uint32_t *) kai_heap_malloc(block * n);
    uint32_t *xy = (uint32_t *) kai_heap_malloc(block * 2);
    KaiHmac256 m;
    kai_hmac256_init(&m, pw, pw_n);
    kai_pbkdf2_sha256(&m, salt, salt_n, 1, b, block * p);
    for (size_t i = 0; i < p; i++) kai_scrypt_romix(b + i * block, r, n, v, xy);
    kai_pbkdf2_sha256(&m, b, block * p, 1, out, len);
    kai_kdf_wipe(&m, sizeof m);
    kai_kdf_release(b, block * p);
    kai_kdf_release((uint8_t *) v, block * n);
    kai_kdf_release((uint8_t *) xy, block * 2);
}

static KaiValue *kai_core_scrypt(KaiValue *password, KaiValue *salt, KaiValue *n_v,
                                 KaiValue *r_v, KaiValue *p_v, KaiValue *length_v) {
    int64_t n = kai_kdf_int(n_v), r = kai_kdf_int(r_v), p = kai_kdf_int(p_v);
    int64_t length = kai_kdf_int(length_v);
    size_t pw_n = 0, salt_n = 0;
    uint8_t *pw = kai_kdf_bytes(password, &pw_n);
    uint8_t *st = kai_kdf_bytes(salt, &salt_n);
    kai_decref(password);
    kai_decref(salt);
    KaiValue *result;
    if (pw && st && kai_scrypt_params_ok(n, r, p) && kai_kdf_length_ok(length)) {
        uint8_t *out = (uint8_t *) kai_heap_malloc((size_t) length);
        kai_scrypt(pw, pw_n, st, salt_n, (size_t) n, (size_t) r, (size_t) p, out, (size_t) length);
        result = kai_kdf_some(out, (size_t) length);
    } else {
        result = kai_kdf_none();
    }
    kai_kdf_release(pw, pw_n);
    kai_kdf_release(st, salt_n);
    return result;
}

KAI_CORE_THUNK4(pbkdf2_hmac_sha256)
KAI_CORE_THUNK6(scrypt)

#endif /* KAI_RUNTIME_KDF_H */
