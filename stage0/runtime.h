/*
 * kaikai-minimal runtime for stage 0.
 *
 * Header-only. Generated C files #include this and compile together in
 * one translation unit, so static storage and linkage are fine.
 *
 * All values are heap-allocated KaiValues with a reference-count header
 * and a discriminating tag. Uniform boxing per docs/stage0-design.md;
 * primitives (Int, Real, Bool, Char, Unit) are wrapped in the same
 * struct so the generated code does not branch on shape.
 *
 * Calling convention for functions emitted by stage 0:
 *   static KaiValue *kai_<name>(KaiValue *arg0, KaiValue *arg1, ...);
 * Arguments are handed to the callee as owned references (callee must
 * decref them or keep them alive as part of the returned value). The
 * return value is owned by the caller.
 *
 * Closures and higher-order core helpers (map/filter/reduce/each)
 * go through a dynamic dispatch path `kai_apply(closure, argc, argv)`
 * to keep the generated code uniform.
 */

/* m8.x cooperative scheduler substrate: ucontext.
 *
 * The _XOPEN_SOURCE feature-test macro must be defined BEFORE ANY
 * system header is included, otherwise sys/types.h (transitively
 * pulled in by stdio.h, time.h, etc.) freezes the legacy POSIX
 * ucontext_t layout (~56 bytes) instead of the full XSI shape
 * (~880 bytes on darwin arm64). swapcontext then writes 880 bytes
 * into a 56-byte buffer, silently corrupting whatever sits next to
 * the embedded ucontext_t — exactly what bit Phase 2 once
 * (kai_main_fiber.evidence_top got clobbered to a saved register
 * value because the static evidence nodes were laid out adjacent).
 * Spec: docs/fibers-impl.md §*macOS deprecation handling*. */
#define _XOPEN_SOURCE 600
/* mmap(MAP_ANON) is a BSD extension hidden by strict _XOPEN_SOURCE.
 * Re-expose it: _DARWIN_C_SOURCE on macOS, _DEFAULT_SOURCE on glibc.
 * The fiber stack allocator (m8.x guard pages) needs anonymous mmap. */
#if defined(__APPLE__)
#  define _DARWIN_C_SOURCE 1
#endif
#if defined(__linux__)
#  define _DEFAULT_SOURCE 1
#endif

#ifndef KAI_RUNTIME_H
#define KAI_RUNTIME_H

#include <dirent.h>
#include <math.h>
#include <setjmp.h>
#include <signal.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

/* net-tcp-v1 — sockets API for the NetTcp default handler.
 * POSIX everywhere we ship: macOS, Linux, *BSD. The handler is
 * blocking-only: the m8.x cooperative scheduler (landed v0.4.0)
 * suspends fibers on mailbox / await / yield, but we have no
 * readiness reactor yet, so socket reads/writes park the OS thread
 * rather than the fiber. kqueue / epoll integration is a Tier 2
 * follow-up tracked in docs/fibers-honesty-targets.md §Reactor. */
#include <arpa/inet.h>
#include <errno.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>

/* Phase reactor support. `poll()` is the wait
 * primitive (POSIX everywhere we ship), `pthread` powers the file
 * I/O worker pool, and `fcntl` toggles O_NONBLOCK on the self-pipes
 * so the SIGCHLD handler and worker threads never block on write.
 * Sockets stay on the blocking path until R2. */
#include <fcntl.h>
#include <limits.h>
#include <poll.h>
#include <pthread.h>

/* Stack buffer size for filesystem path operations (realpath, dirname,
 * join, etc.). Replaces the bare 4096 literal that was copy-pasted across
 * ~14 path sites. Floors at 4096 to preserve the historical buffer size
 * on every platform: darwin defines PATH_MAX as 1024 and Linux as 4096,
 * so a plain `PATH_MAX` would have *shrunk* the macOS buffer and started
 * truncating paths in [1024, 4096). The max() keeps the old behaviour
 * everywhere and only grows on systems with a larger PATH_MAX. POSIX lets
 * PATH_MAX be undefined when the max is unbounded (GNU/Hurd); the floor
 * covers that case too. */
#if defined(PATH_MAX) && PATH_MAX > 4096
#  define KAI_PATH_BUF PATH_MAX
#else
#  define KAI_PATH_BUF 4096
#endif

/* Stack buffer for environment-variable *names* (get_var/set_var/unset_var).
 * 1024 was copy-pasted across the three env entry points; named here so the
 * three stay in lock-step. POSIX does not bound env name length, but 1024 is
 * far past any real variable name; over-long names are truncated, matching
 * the prior behaviour. */
#define KAI_ENV_NAME_BUF 1024

/* Stack buffer for network host strings passed to getaddrinfo (connect and
 * listen sites). NI_MAXHOST is 1025 on most platforms; 256 is the historical
 * pragmatic bound shared by both call sites — kept as-is, just named. */
#define KAI_NET_HOST_BUF 256

/* Initial heap capacity for the grow-by-doubling stdin read buffers
 * (read_line and the stdin event loop). The buffer doubles via realloc, so
 * this is only the starting point, not a ceiling; 128 covers a typical line
 * without a first reallocation. */
#define KAI_READ_BUF_INIT 128

/* listen(2) backlog for server sockets. Linux caps the effective value at
 * net.core.somaxconn regardless; 128 is the conservative v1 bound shared by
 * every listen site. */
#define KAI_LISTEN_BACKLOG 128

/* Default permission bits for directories created by dir_create (rwxr-xr-x,
 * umask-masked by the kernel). Named to document intent; value unchanged. */
#define KAI_DIR_MODE 0755

/* Apple deprecated ucontext in macOS 10.6 (POSIX-2008 obsoletion).
 * The functions still work; the deprecation attribute on the
 * prototypes triggers -Wdeprecated-declarations, which the local
 * pragma silences. Same trick libco / libtask / Boost.Context use.
 * The same envelope wraps every swap/get/makecontext call site. */
#if defined(__APPLE__) || defined(__clang__)
#  pragma clang diagnostic push
#  pragma clang diagnostic ignored "-Wdeprecated-declarations"
#endif
#include <ucontext.h>
#if defined(__APPLE__) || defined(__clang__)
#  pragma clang diagnostic pop
#endif

/* Not every program uses every core function; silence the
   unused-function warnings that would otherwise pile up in `cc` output
   when stage 0 links only the parts a given program needs. */
#if defined(__GNUC__) || defined(__clang__)
#  pragma GCC diagnostic push
#  pragma GCC diagnostic ignored "-Wunused-function"
#endif

/* ---------- types ---------- */

typedef enum {
    KAI_UNIT,
    KAI_BOOL,
    KAI_INT,
    KAI_REAL,
    KAI_CHAR,
    KAI_STR,
    KAI_NIL,
    KAI_CONS,
    KAI_RECORD,
    KAI_VARIANT,
    KAI_CLOSURE,
    KAI_ARRAY,
    KAI_REF,        /* Ref[T]: single-cell mutable reference (Mutable effect).
                     * Distinct from KAI_ARRAY — a Ref is exactly one slot, with
                     * no length / capacity / indexing. The earlier hack backed
                     * Ref with a length-1 KAI_ARRAY; this is the
                     * "clean fix" the #257 retro flagged. ML/OCaml `ref`,
                     * Haskell `IORef` lineage. */
    KAI_FIBER,      /* Spawn / Fiber[T] handle (opaque) */
    KAI_PID,        /* Actor[Msg] / Pid[Msg] handle (opaque) */
    KAI_BYTE,         /* Lane 4: unsigned 8-bit integer, nominal */
    KAI_FOREIGN,      /* FFI v2: opaque C handle (extern "C" opaque T).
                       * Parks a raw `void *`; RC frees only the box, never
                       * the parked pointer. Identity-compared. */
    KAI_VEC           /* Vec[T]: pure value vector over one flat growable
                       * buffer. One RC header for the whole vector; elements
                       * stored unboxed (raw scalars / inline records) when
                       * the element shape allows, boxed otherwise. Writes
                       * mutate in place when the buffer is uniquely owned
                       * (rc == 1) and copy-on-write when shared. */
} KaiTag;

/* Head-type tags — single-dispatch protocol dispatch key.
 * See docs/variant-tags.md "Head-type tags — protocol dispatch key".
 *
 * Tags 0..15 are reserved for primitives + structural; stdlib sums
 * pin 16..19; user-declared nominal types start at 20. */
#define KAI_HEAD_ANON         0
#define KAI_HEAD_UNIT         1
#define KAI_HEAD_BOOL         2
#define KAI_HEAD_INT          3
#define KAI_HEAD_REAL         4
#define KAI_HEAD_CHAR         5
#define KAI_HEAD_STRING       6
#define KAI_HEAD_LIST         7
#define KAI_HEAD_ARRAY        8
#define KAI_HEAD_BYTE         9
#define KAI_HEAD_CLOSURE     10
#define KAI_HEAD_FIBER       11
#define KAI_HEAD_PID         12
#define KAI_HEAD_BYTES       13
#define KAI_HEAD_VEC         14
#define KAI_HEAD_OPTION      16
#define KAI_HEAD_RESULT      17
#define KAI_HEAD_SIGNAL      18
#define KAI_HEAD_PROCESS_EXIT 19
#define KAI_USER_HEAD_TAG_BASE 20

/* Protocol IDs — the stdlib protocols; user protocols start at
 * KAI_USER_PROTO_ID_BASE.
 * See docs/variant-tags.md "Protocol IDs". */
#define KAI_PROTO_SHOW          0
#define KAI_PROTO_EQ            1
#define KAI_PROTO_ORD           2
#define KAI_PROTO_HASH          3
#define KAI_PROTO_SERIALIZE     4
#define KAI_PROTO_BIN_SERIALIZE 5
#define KAI_PROTO_DEFAULT       6
#define KAI_PROTO_ADD           7
#define KAI_PROTO_SUB           8
#define KAI_PROTO_MUL           9
#define KAI_PROTO_DIV          10
#define KAI_PROTO_REM          11
#define KAI_PROTO_NUMERIC      12
#define KAI_PROTO_LAYOUT       13
#define KAI_PROTO_JSON         14
#define KAI_PROTO_NEG          15
#define KAI_USER_PROTO_ID_BASE 16

/* Operation index within a protocol (declaration order in
 * stdlib/protocols.kai). The impl table keys on (proto_id, op_id, head_tag):
 * a multi-op protocol (Ord, Numeric) registers one impl per op for the same
 * (proto_id, head_tag), so the op_id disambiguates which impl a dispatcher
 * or a bare-op-as-value lookup resolves. Single-op protocols use op 0. */
#define KAI_OP_ORD_CMP          0
#define KAI_OP_ORD_MIN          1
#define KAI_OP_ORD_MAX          2
#define KAI_OP_EQ_EQ            0

/* Variant-tag -> head-type-tag map. Set once at startup by codegen-
 * emitted main via kai_register_variant_heads(table, len). Until set,
 * the bootstrap table covers the 12 reserved builtin variants
 * (Some/None -> Option, Ok/Err -> Result, Sig* -> Signal,
 * Exited/Signaled -> ProcessExit). */
static const int32_t kai_variant_to_head_bootstrap[12] = {
    /* 0  */ KAI_HEAD_OPTION,        /* Some  */
    /* 1  */ KAI_HEAD_OPTION,        /* None  */
    /* 2  */ KAI_HEAD_RESULT,        /* Ok    */
    /* 3  */ KAI_HEAD_RESULT,        /* Err   */
    /* 4  */ KAI_HEAD_SIGNAL,        /* SigInt  */
    /* 5  */ KAI_HEAD_SIGNAL,        /* SigTerm */
    /* 6  */ KAI_HEAD_SIGNAL,        /* SigHup  */
    /* 7  */ KAI_HEAD_SIGNAL,        /* SigUsr1 */
    /* 8  */ KAI_HEAD_SIGNAL,        /* SigUsr2 */
    /* 9  */ KAI_HEAD_PROCESS_EXIT,  /* Exited   */
    /* 10 */ KAI_HEAD_PROCESS_EXIT,  /* Signaled */
    /* 11 */ KAI_HEAD_SIGNAL,        /* SigWinch */
};

static const int32_t *kai_variant_to_head     = kai_variant_to_head_bootstrap;
static int32_t        kai_variant_to_head_len = 12;

/* Impl-table entry — emitted by codegen as a static const array, then
 * loaded into the runtime hashmap at startup by kai_register_impls. */
typedef struct {
    int32_t proto_id;
    int32_t op_id;
    int32_t head_tag;
    void   *fn;
} KaiImplEntry;

/* Open-addressing hashmap, linear probing. Capacity is a power of 2.
 * Empty slot marked by fn == NULL (no impl ever has NULL function).
 * Key is (proto_id, op_id, head_tag): a multi-op protocol registers one
 * impl per op for the same (proto_id, head_tag), so op_id disambiguates. */
typedef struct {
    int32_t proto_id;
    int32_t op_id;
    int32_t head_tag;
    void   *fn;
} KaiImplSlot;

static KaiImplSlot *kai_impl_table  = NULL;
static int32_t      kai_impl_cap    = 0;
static int32_t      kai_impl_count  = 0;

static inline uint32_t kai_impl_hash(int32_t proto_id, int32_t op_id, int32_t head_tag) {
    /* FNV-1a-ish mix; keys are small ints so any cheap mix is fine. */
    uint32_t h = (uint32_t) proto_id * 2654435761u;
    h ^= (uint32_t) op_id * 2246822519u;
    h ^= (uint32_t) head_tag * 40503u;
    h ^= h >> 13;
    return h;
}

/* Lookup. Returns NULL when no impl is registered for the key.
 * The dispatcher panics on NULL with a meaningful message. */
static inline void *kai_lookup_impl(int32_t proto_id, int32_t op_id, int32_t head_tag) {
    if (kai_impl_cap == 0) return NULL;
    uint32_t mask = (uint32_t) (kai_impl_cap - 1);
    uint32_t i    = kai_impl_hash(proto_id, op_id, head_tag) & mask;
    while (kai_impl_table[i].fn != NULL) {
        if (kai_impl_table[i].proto_id == proto_id &&
            kai_impl_table[i].op_id == op_id &&
            kai_impl_table[i].head_tag == head_tag) {
            return kai_impl_table[i].fn;
        }
        i = (i + 1u) & mask;
    }
    return NULL;
}

typedef struct KaiValue KaiValue;

/* Dynamic-dispatch signature used for closures and higher-order calls. */
typedef KaiValue *(*KaiFn)(KaiValue *self, KaiValue **args, int n_args);

/* variant payload slot. One machine word. Mask bits in
 * `as.var.slot_mask` discriminate per-slot kind; see the `var`
 * substructure below for the encoding. Binary-compatible with
 * `KaiValue *` so legacy pointer-only callers (stage 0/1 emit,
 * immortal-variant cache hash/match, reuse-in-place memcmp) keep
 * working unchanged when mask=0. */
typedef union {
    KaiValue *ptr;
    int64_t   i64;
    double    r;
    uint32_t  c;
    int8_t    b;
} KaiVarSlot;

/* slot kind decoder. 2 bits per slot in
 * `slot_mask`; bit pair at position (2*i) encodes slot i's kind:
 *   0 = pointer (KaiValue *) — legacy
 *   1 = Int (int64_t, .i64)
 *   2 = Real (double, .r)
 *   3 = reserved
 * Variants with >16 slots fall back to mask=0 (all pointer) since the
 * encoding exhausts the 32-bit mask. */
#define KAI_VAR_SLOT_PTR  0u
#define KAI_VAR_SLOT_INT  1u
#define KAI_VAR_SLOT_REAL 2u

static inline uint32_t kai_var_slot_kind(uint32_t mask, int i) {
    return (mask >> (2 * (uint32_t) i)) & 3u;
}

struct KaiValue {
    /* Koka-packed header (kk_header_t shape): 8 bytes. Mirrors stage2's
     * packed header so the variant node is 48 B (8 header + 5×8 slots),
     * down from 80. `variant_tag` (uint16) and slot count (uint8) live in
     * the header; `slot_mask` / `variant_name` moved to tag→* tables. */
    int32_t  rc;
    uint8_t  tag;
    uint8_t  var_n_args;
    uint16_t variant_tag;
#ifdef KAI_TRACE_RC
    /* call-site attribution. Captured at kai_alloc as
     * __builtin_return_address(0); decremented from the per-site
     * histogram at kai_free_value. Only present under -DKAI_TRACE_RC=1
     * (vanilla builds keep the original two-word header — runtime
     * layout is otherwise unchanged). */
    void   *alloc_site;
#endif
#ifdef KAI_TRACE_RC_LEAKSITE
    /* kaikai-source attribution. Captured at
     * kai_alloc as the value of `kai_current_scope_fn`, set by the
     * stage-1 emitter at the top of every generated kaikai function
     * via `kai_set_scope_fn(<name>)`. Pairs with `alloc_site`
     * (return-address) to map every leaked chunk to the kaikai fn
     * whose body emitted (or should have emitted) the matching
     * decref. Only present under -DKAI_TRACE_RC_LEAKSITE=1. */
    const char *scope_fn;
#endif
    union {
        int      b;                                 /* KAI_BOOL */
        int64_t  i;                                 /* KAI_INT */
        double   r;                                 /* KAI_REAL */
        uint32_t c;                                 /* KAI_CHAR */
        uint8_t  byte_val;                                /* KAI_BYTE — Lane 4 */
        struct { size_t len; char *bytes; } s;      /* KAI_STR (heap, not NUL-terminated but we always allocate +1 byte for safety) */
        struct { KaiValue *head; KaiValue *tail; } cons;
        struct {
            int          n_fields;
            KaiValue   **fields;
            const char **names;                     /* static strings, not freed */
            int32_t      head_type_tag;             /* docs/variant-tags.md "Head-type tags" */
        } rec;
        /* Variant slots live INLINE overlapping the union (a variant uses
         * none of the named members). `variant_tag` / slot count are in the
         * header; `slot_mask` / `variant_name` in tag→* tables. Node = 8 B
         * header + n*8 slots = 48 B for 5 slots. The slots are NOT a union
         * member: a flexible array member in a union — or in an otherwise
         * empty wrapper struct — is rejected by C99 (Linux clang errors;
         * Apple clang silently accepts the GNU extension). Access them via
         * the `kai_var_slots(v)` macro below, which casts `&v->as` to
         * `KaiVarSlot *` — identical address (union offset), zero size cost. */
        struct {
            KaiFn       fn;
            int32_t     arity;
            int32_t     n_captures;
            KaiValue  **captures;
        } clo;
        /* Opaque mutable array. Used by the stage 2 inferencer to keep
           the HM substitution indexed by TyVar id, so apply_ty lookups
           are O(1) instead of O(k) over an association list. Set
           mutates in place and returns the same value (Perceus unaware
           — callers must not alias an array across logical versions). */
        struct {
            int64_t     len;
            int64_t     cap;
            KaiValue  **items;
        } arr;
        /* KAI_VEC: pure value vector. `data` is ONE heap block laid out
         * as [KaiVecMeta][cap * stride bytes of elements]. The meta
         * records how elements are stored (boxed pointers, raw scalars,
         * or inline all-scalar records); len/cap live here so reads
         * never touch the block for bounds. Writes go through the
         * rc==1 uniqueness check: in place when unique, copy-on-write
         * when shared — aliasing is never observable. */
        struct {
            int64_t     len;
            int64_t     cap;
            void       *data;
            KaiValue   *view_of;
        } vec;
        /* KAI_REF: a single mutable cell. Owns one strong reference to
         * `cell`. ref_set drops the old cell and steals the new value;
         * ref_get hands back an incref'd copy; ref_make steals its init.
         * No length, no indexing — the invariant "a Ref is one slot" is
         * in the representation, not just the surface type. */
        struct {
            KaiValue   *cell;
        } ref;
        /* opaque handle to a KaiFiber. The KaiFiber struct
         * itself is heap-allocated by Spawn.spawn and owned by this
         * value: when the value's RC drops to zero, kai_free_value
         * frees the KaiFiber and decrefs its result + thunk. */
        struct KaiFiber *fib;
        /* opaque handle to a KaiMailbox. Pid values share the
         * mailbox's lifetime through borrowed pointers — the mailbox
         * is owned by the with_mailbox / spawn_actor helper that
         * allocated it, not by the Pid value. RC on the Pid value
         * is just a handle count; freeing a Pid does not free the
         * mailbox (that happens when the with_mailbox / spawn_actor
         * scope exits). */
        struct KaiMailbox *mb;
        /* FFI v2: opaque C handle — borrowed external pointer,
         * never freed by RC (the driver owns the C resource). */
        void *foreign_ptr;
    } as;
};

/* Variant slots for a KAI_VARIANT node. The slots overlap the union
 * `as` at offset 0 (a variant uses none of the union's named members),
 * so `&v->as` cast to `KaiVarSlot *` IS the slot array. This replaces
 * the old `v->as.var.var_slots[i]` flexible-array member, which was a
 * GNU extension (FAM in a union / in an otherwise-empty wrapper struct)
 * that Linux clang rejects under -std=c99. Address and node layout are
 * byte-for-byte identical; only the spelling changes. */
#define kai_var_slots(v) ((KaiVarSlot *) (&(v)->as))

/* ---------- Vec[T] element-storage metadata ---------- */

/* How a KAI_VEC stores its elements. Decided once, from the first
 * element the vector ever holds; a vector's element type is static so
 * every later element has the same shape. */
#define KAI_VEC_EK_PENDING 0   /* empty vector, no element seen yet */
#define KAI_VEC_EK_BOXED   1   /* KaiValue* per element, each slot RC'd */
#define KAI_VEC_EK_RAW     2   /* one 8-byte scalar payload per element */
#define KAI_VEC_EK_REC     3   /* all-scalar record stored inline */

/* Inline-record field cap: a record with more fields (or any non-scalar
 * field) falls back to boxed storage, which is always sound. */
#define KAI_VEC_REC_MAX 8

/* Prefix of the single heap block behind a KAI_VEC: the block is
 * [KaiVecMeta][cap * stride bytes]. Field names are the static string
 * literals record constructors carry; the meta stores copies of the
 * pointers, never owns the strings. */
typedef struct {
    int32_t     ekind;
    int32_t     elem_tag;                     /* RAW: KaiTag reboxed on read */
    int64_t     stride;                       /* bytes per element */
    int32_t     n_fields;                     /* REC */
    int32_t     head_tag;                     /* REC: nominal head-type tag */
    uint8_t     field_tags[KAI_VEC_REC_MAX];  /* REC: per-field scalar KaiTag */
    const char *names[KAI_VEC_REC_MAX];       /* REC: field names (static) */
} KaiVecMeta;

/* Owner: `data` is the block start ([meta][elems]). View (`view_of`
 * set): `data` is the view's first element; the meta lives at the
 * owner's block. */
static inline KaiVecMeta *kai_vec_meta(KaiValue *v) {
    return (KaiVecMeta *) (v->as.vec.view_of ? v->as.vec.view_of->as.vec.data
                                             : v->as.vec.data);
}
static inline char *kai_vec_elems(KaiValue *v) {
    return v->as.vec.view_of ? (char *) v->as.vec.data
                             : (char *) v->as.vec.data + sizeof(KaiVecMeta);
}

/* ---------- head-type tag derivation ---------- */

/* kai_head_tag — single-dispatch protocol dispatch key for any value.
 * See docs/variant-tags.md "Head-type tags". O(1), cache-warm hot path. */
static inline int32_t kai_head_tag(KaiValue *v) {
    if (v == NULL) return KAI_HEAD_ANON;
    switch ((KaiTag) v->tag) {
        case KAI_UNIT:    return KAI_HEAD_UNIT;
        case KAI_BOOL:    return KAI_HEAD_BOOL;
        case KAI_INT:     return KAI_HEAD_INT;
        case KAI_REAL:    return KAI_HEAD_REAL;
        case KAI_CHAR:    return KAI_HEAD_CHAR;
        case KAI_STR:     return KAI_HEAD_STRING;
        case KAI_NIL:     return KAI_HEAD_LIST;
        case KAI_CONS:    return KAI_HEAD_LIST;
        case KAI_RECORD:  return v->as.rec.head_type_tag;
        case KAI_VARIANT: {
            int32_t vt = v->variant_tag;
            if (vt >= 0 && vt < kai_variant_to_head_len) {
                return kai_variant_to_head[vt];
            }
            return KAI_HEAD_ANON;
        }
        case KAI_CLOSURE: return KAI_HEAD_CLOSURE;
        case KAI_ARRAY:   return KAI_HEAD_ARRAY;
        case KAI_VEC:     return KAI_HEAD_VEC;
        case KAI_REF:     return KAI_HEAD_ANON;  /* Ref is not protocol-dispatchable */
        case KAI_FIBER:   return KAI_HEAD_FIBER;
        case KAI_PID:     return KAI_HEAD_PID;
        case KAI_FOREIGN: return KAI_HEAD_ANON;  /* opaque handle */
        case KAI_BYTE:    return KAI_HEAD_BYTE;
    }
    return KAI_HEAD_ANON;
}

/* ---------- allocation and refcounting ---------- */

/* Forward declarations used across sections. */
static int       kai_op_truthy(KaiValue *v);

/* Refcount tracing: always-compiled counters; the per-process
   report at exit is gated on the env var KAI_TRACE_RC. The counters
   add 4 increments per kai_alloc and 2 per kai_free_value — cheap
   enough that the always-on path costs ~ns per allocation, but small
   enough that we keep them on rather than ifdef'ing them in/out
   (otherwise a measurement run would need a runtime rebuild). */
static int64_t kai_rc_alloc_total = 0;
static int64_t kai_rc_free_total  = 0;
static int64_t kai_rc_live_now    = 0;
static int64_t kai_rc_live_peak   = 0;
#define KAI_RC_TAGS ((int) KAI_VEC + 1)
static int64_t kai_rc_alloc_by_tag[KAI_RC_TAGS] = {0};
/* opt-in Perceus regions. Dedicated arena counters,
 * distinct from kai_rc_alloc_total / kai_rc_free_total so a region's
 * bulk lifecycle is visible without polluting the per-value RC ledger.
 * kai_arena_alloc_total counts KaiValue headers stamped by
 * kai_arena_alloc; kai_arena_free_total counts the same headers
 * reclaimed in bulk by kai_arena_free. The two must converge at exit
 * exactly as alloc/free does — divergence flags a wrong-codegen silent
 * leak (a non-region value mistakenly arena-allocated, invisible to
 * ASAN because nothing is freed). Defined here, beside the RC ledger,
 * so kai_rc_report() / kai_rc_strict_report() (below) can read them
 * without a forward declaration; the arena machinery itself lives
 * after the singletons. */
static int64_t kai_arena_alloc_total = 0;
static int64_t kai_arena_free_total  = 0;
/* Perceus reuse-in-place counter. Bumped by every
 * successful in-place rewrite in kai_reuse_or_alloc_* (further down). */
static int64_t kai_rc_reuse_total = 0;

/* Vec uniqueness counters: writes that mutated a unique (rc == 1)
 * buffer in place vs. writes that had to copy a shared one. */
static int64_t kai_vec_inplace_total = 0;
static int64_t kai_vec_cow_total     = 0;
/* Phase 1.B.1 — incref/decref call counters (the ones that actually
 * touch `rc`; pinned/INT32_MAX short-circuits are NOT counted). Lets a
 * borrow optimisation that elides incref/decref pairs show its effect
 * directly (alloc_total is unchanged by a borrow — the head is never
 * allocated, only refcounted). the increments are ALWAYS compiled
 * (parallel to kai_rc_alloc_total), gated only by the KAI_TRACE_RC env var
 * at report time; previously they sat behind -DKAI_TRACE_RC, so any binary
 * built without that define (every `kai build` output) reported 0. */
static int64_t kai_rc_incref_total = 0;
static int64_t kai_rc_decref_total = 0;

static const char *kai_rc_tag_name(int t) {
    switch (t) {
        case KAI_UNIT:    return "unit";
        case KAI_BOOL:    return "bool";
        case KAI_INT:     return "int";
        case KAI_REAL:    return "real";
        case KAI_CHAR:    return "char";
        case KAI_STR:     return "str";
        case KAI_NIL:     return "nil";
        case KAI_CONS:    return "cons";
        case KAI_RECORD:  return "record";
        case KAI_VARIANT: return "variant";
        case KAI_CLOSURE: return "closure";
        case KAI_ARRAY:   return "array";
        case KAI_VEC:     return "vec";
        case KAI_REF:     return "ref";
        case KAI_BYTE:      return "Byte";
        case KAI_FIBER:   return "fiber";
        case KAI_PID:     return "pid";
        case KAI_FOREIGN: return "foreign";
        default:          return "?";
    }
}

static void kai_rc_report(void) {
    if (!getenv("KAI_TRACE_RC")) return;
    int64_t leaked = kai_rc_alloc_total - kai_rc_free_total;
    fprintf(stderr,
        "[KAI_TRACE_RC] alloc_total=%lld free_total=%lld leaked=%lld live_peak=%lld\n",
        (long long) kai_rc_alloc_total,
        (long long) kai_rc_free_total,
        (long long) leaked,
        (long long) kai_rc_live_peak);
    for (int i = 0; i < KAI_RC_TAGS; i++) {
        if (kai_rc_alloc_by_tag[i] > 0) {
            fprintf(stderr, "[KAI_TRACE_RC]   tag %-7s allocs=%lld\n",
                    kai_rc_tag_name(i),
                    (long long) kai_rc_alloc_by_tag[i]);
        }
    }
    /* Perceus reuse-in-place counter. */
    if (kai_rc_reuse_total > 0) {
        fprintf(stderr, "[KAI_TRACE_RC]   reuse_in_place=%lld\n",
                (long long) kai_rc_reuse_total);
    }
    if (kai_vec_inplace_total > 0 || kai_vec_cow_total > 0) {
        fprintf(stderr, "[KAI_TRACE_RC]   vec_inplace=%lld vec_cow=%lld\n",
                (long long) kai_vec_inplace_total,
                (long long) kai_vec_cow_total);
    }
    /* Phase 1.B.1 — RC traffic (rc-touching incref/decref calls). */
    fprintf(stderr, "[KAI_TRACE_RC]   incref_total=%lld decref_total=%lld\n",
            (long long) kai_rc_incref_total,
            (long long) kai_rc_decref_total);
    /* region arena lifecycle. arena_live != 0 at exit
     * flags a wrong-codegen silent leak (a non-region value mistakenly
     * arena-allocated, which never frees and which ASAN cannot see). */
    if (kai_arena_alloc_total > 0 || kai_arena_free_total > 0) {
        fprintf(stderr,
            "[KAI_TRACE_RC]   arena_alloc=%lld arena_free=%lld arena_live=%lld\n",
            (long long) kai_arena_alloc_total,
            (long long) kai_arena_free_total,
            (long long) (kai_arena_alloc_total - kai_arena_free_total));
    }
}

static int kai_rc_registered = 0;
static void kai_rc_register_once(void) {
    if (kai_rc_registered) return;
    kai_rc_registered = 1;
    atexit(kai_rc_report);
}

/* Strict alloc tracing — Track #2 of issue #291.
 *
 * Build with `-DKAI_TRACE_RC=1` to enable diagnostics that surface RC
 * imbalances on macOS the same way glibc's tcache strict check does on
 * Linux (`malloc(): unaligned tcache chunk detected`). Without the
 * flag, the runtime keeps the cheap always-on counters above and adds
 * zero overhead.
 *
 * Three facilities, layered:
 *
 * 1. Per-tag free counters (kai_rc_free_by_tag). Pairs with
 *    kai_rc_alloc_by_tag so the report can show allocs/frees/live
 *    per tag at exit. live != 0 → leak. frees > allocs → double-free.
 *
 * 2. Sentinel-on-free. Just before free(v) in kai_free_value the
 *    chunk's bytes are stamped with 0xDEADBEEFDEADBEEF. macOS's
 *    malloc happily reuses the chunk, but any read through a stale
 *    pointer that was already decref'd surfaces the recognizable
 *    poison pattern (e.g. `tag = 0xEFBE...`, `rc = 0xDEADBEEF`)
 *    instead of stale-but-plausible content.
 *
 * 3. Optional per-chunk history (KAI_RC_HISTORY=1 env var). Records
 *    a small ring buffer of (chunk, op, tag) tuples covering alloc /
 *    incref / decref / free. Heavy — opt-in only — but lets a post
 *    mortem trace which tag's RC drifted.
 *
 * Reporting:
 * - Without -DKAI_TRACE_RC=1: existing env-gated KAI_TRACE_RC=1
 *   report (allocs only).
 * - With -DKAI_TRACE_RC=1: report fires unconditionally at exit
 *   unless KAI_TRACE_RC_QUIET=1 is set; per-tag allocs, frees, and
 *   live are all printed.
 */
#ifdef KAI_TRACE_RC

static int64_t kai_rc_free_by_tag[KAI_RC_TAGS] = {0};

#define KAI_RC_SENTINEL_U64 ((uint64_t) 0xDEADBEEFDEADBEEFULL)

/* Optional per-chunk history. Ring buffer; KAI_RC_HISTORY=1 enables
 * recording. Capacity is generous enough for the kaic2 self-compile
 * working set without ballooning memory. Indexed by (counter %
 * KAI_RC_HISTORY_CAP) so older entries get overwritten. */
#define KAI_RC_HISTORY_CAP 65536
typedef struct {
    void   *chunk;
    int32_t op;     /* 0=alloc, 1=incref, 2=decref, 3=free */
    int32_t tag;
} KaiRcHistoryEntry;
static KaiRcHistoryEntry kai_rc_history[KAI_RC_HISTORY_CAP];
static uint64_t kai_rc_history_count = 0;
static int      kai_rc_history_enabled_cached = -1; /* lazy: -1 unread, 0 off, 1 on */

static int kai_rc_history_enabled(void) {
    if (kai_rc_history_enabled_cached < 0) {
        const char *e = getenv("KAI_RC_HISTORY");
        kai_rc_history_enabled_cached = (e && e[0] && e[0] != '0') ? 1 : 0;
    }
    return kai_rc_history_enabled_cached;
}

static void kai_rc_history_log(void *chunk, int32_t op, int32_t tag) {
    if (!kai_rc_history_enabled()) return;
    uint64_t i = kai_rc_history_count++ % KAI_RC_HISTORY_CAP;
    kai_rc_history[i].chunk = chunk;
    kai_rc_history[i].op    = op;
    kai_rc_history[i].tag   = tag;
}

static const char *kai_rc_op_name(int32_t op) {
    switch (op) {
        case 0: return "alloc";
        case 1: return "incref";
        case 2: return "decref";
        case 3: return "free";
        default: return "?";
    }
}

static void kai_rc_strict_report(void) {
    if (getenv("KAI_TRACE_RC_QUIET")) return;
    int64_t leaked = kai_rc_alloc_total - kai_rc_free_total;
    fprintf(stderr,
        "[KAI_TRACE_RC] STRICT alloc_total=%lld free_total=%lld leaked=%lld live_peak=%lld\n",
        (long long) kai_rc_alloc_total,
        (long long) kai_rc_free_total,
        (long long) leaked,
        (long long) kai_rc_live_peak);
    for (int i = 0; i < KAI_RC_TAGS; i++) {
        int64_t a = kai_rc_alloc_by_tag[i];
        int64_t f = kai_rc_free_by_tag[i];
        if (a == 0 && f == 0) continue;
        int64_t live = a - f;
        const char *flag =
            (live > 0) ? " LEAK" :
            (live < 0) ? " DOUBLE" : "";
        fprintf(stderr,
            "[KAI_TRACE_RC] tag=%-7s allocs=%lld frees=%lld live=%lld%s\n",
            kai_rc_tag_name(i),
            (long long) a, (long long) f, (long long) live, flag);
    }
    /* region arena lifecycle under strict tracing. A
     * non-zero arena_live is the ONLY visible signal of a wrong-codegen
     * silent leak: arena memory is reclaimed in bulk without a free
     * walk, so ASAN sees no use-after-free and the per-tag table above
     * never moves for arena values. */
    if (kai_arena_alloc_total > 0 || kai_arena_free_total > 0) {
        int64_t arena_live = kai_arena_alloc_total - kai_arena_free_total;
        const char *aflag = (arena_live > 0) ? " LEAK"
                          : (arena_live < 0) ? " DOUBLE"
                          : "";
        fprintf(stderr,
            "[KAI_TRACE_RC] arena   allocs=%lld frees=%lld live=%lld%s\n",
            (long long) kai_arena_alloc_total,
            (long long) kai_arena_free_total,
            (long long) arena_live, aflag);
    }
    if (kai_rc_history_enabled() && kai_rc_history_count > 0) {
        uint64_t total = kai_rc_history_count;
        uint64_t shown = total < KAI_RC_HISTORY_CAP ? total : KAI_RC_HISTORY_CAP;
        fprintf(stderr,
            "[KAI_TRACE_RC] history total=%llu showing last=%llu\n",
            (unsigned long long) total, (unsigned long long) shown);
        uint64_t start = total > KAI_RC_HISTORY_CAP ? total - KAI_RC_HISTORY_CAP : 0;
        for (uint64_t k = start; k < total; k++) {
            KaiRcHistoryEntry *e = &kai_rc_history[k % KAI_RC_HISTORY_CAP];
            fprintf(stderr, "[KAI_TRACE_RC] hist %s chunk=%p tag=%s\n",
                kai_rc_op_name(e->op), e->chunk,
                kai_rc_tag_name(e->tag));
        }
    }
}

static int kai_rc_strict_registered = 0;
static void kai_rc_strict_register_once(void) {
    if (kai_rc_strict_registered) return;
    kai_rc_strict_registered = 1;
    atexit(kai_rc_strict_report);
}

/* ---------- per-call-site leak attribution ----------
 *
 * Open-addressing hash table from caller return-address to per-site
 * (alloc, free) counters. Keyed by `void *` (the return address of
 * the kai_alloc invocation, captured via __builtin_return_address(0)
 * inside each wrapper that calls kai_alloc — wrappers are marked
 * KAI_RC_NOINLINE so the address is the real emit site, not an
 * inlined parent).
 *
 * Sized at 16 K buckets — empirically the kaic2 selfhost emits
 * fewer than ~3 K distinct alloc sites, so load factor stays under
 * 20 %. Linear probing; the table is never resized. Saturates if
 * full (drops the site silently — the histogram becomes lossy
 * rather than corrupt).
 *
 * Per-chunk attribution: the alloc site is stored in the chunk's
 * `alloc_site` field (added under #ifdef KAI_TRACE_RC at the top
 * of struct KaiValue). On free, kai_free_value reads it back to
 * decrement the matching site's free counter. Cost: one extra word
 * per chunk under KAI_TRACE_RC (vanilla builds keep the original
 * two-word header). */

#define KAI_RC_SITE_BUCKETS 16384

typedef struct {
    void   *site;     /* return address; NULL = empty bucket */
    int32_t tag;      /* dominant tag observed at this site */
    int64_t allocs;
    int64_t frees;
} KaiRcSite;

static KaiRcSite kai_rc_sites[KAI_RC_SITE_BUCKETS];
static int       kai_rc_sites_count = 0;
static int       kai_rc_sites_full  = 0;  /* sticky: a probe overflowed */

/* Hash a pointer using a fast mix (Knuth-style). The high bits of
 * a return address carry the most variance, so we shift before
 * masking. */
static uint32_t kai_rc_site_hash(void *p) {
    uintptr_t x = (uintptr_t) p;
    x ^= x >> 33;
    x *= (uintptr_t) 0xff51afd7ed558ccdULL;
    x ^= x >> 33;
    return (uint32_t) (x & (KAI_RC_SITE_BUCKETS - 1));
}

/* Find or insert. Returns NULL on overflow (table saturated).
 * Otherwise returns a pointer to the bucket (caller may mutate). */
static KaiRcSite *kai_rc_site_lookup(void *site, int32_t tag, int insert) {
    if (site == NULL) return NULL;
    uint32_t mask = KAI_RC_SITE_BUCKETS - 1;
    uint32_t h = kai_rc_site_hash(site);
    for (uint32_t i = 0; i < KAI_RC_SITE_BUCKETS; i++) {
        uint32_t k = (h + i) & mask;
        KaiRcSite *b = &kai_rc_sites[k];
        if (b->site == site) return b;
        if (b->site == NULL) {
            if (!insert) return NULL;
            b->site = site;
            b->tag  = tag;
            kai_rc_sites_count++;
            return b;
        }
    }
    kai_rc_sites_full = 1;
    return NULL;
}

static void kai_rc_site_record_alloc(void *site, int32_t tag) {
    KaiRcSite *b = kai_rc_site_lookup(site, tag, 1);
    if (b) b->allocs++;
}

static void kai_rc_site_record_free(void *site) {
    KaiRcSite *b = kai_rc_site_lookup(site, 0, 0);
    if (b) b->frees++;
}

/* qsort comparator: descending by leak count (allocs - frees). */
static int kai_rc_site_cmp_leak(const void *a, const void *b) {
    const KaiRcSite *x = (const KaiRcSite *) a;
    const KaiRcSite *y = (const KaiRcSite *) b;
    int64_t lx = x->allocs - x->frees;
    int64_t ly = y->allocs - y->frees;
    if (ly > lx) return 1;
    if (ly < lx) return -1;
    return 0;
}

/* On macOS, addresses captured via __builtin_return_address(0) are
 * post-ASLR. Print the dyld slide so post-mortem symbolization with
 * `atos -l <load>` can recover symbol names. On other platforms the
 * slide is treated as 0. */
#ifdef __APPLE__
#include <mach-o/dyld.h>
static intptr_t kai_rc_aslr_slide(void) {
    return _dyld_get_image_vmaddr_slide(0);
}
#else
static intptr_t kai_rc_aslr_slide(void) { return 0; }
#endif

static void kai_rc_site_report(void) {
    if (getenv("KAI_TRACE_RC_QUIET")) return;
    if (kai_rc_sites_count == 0) return;

    /* Default top 20; KAI_TRACE_RC_TOP=N overrides. */
    int top_n = 20;
    const char *e = getenv("KAI_TRACE_RC_TOP");
    if (e && e[0]) {
        int n = atoi(e);
        if (n > 0) top_n = n;
    }

    /* Compact non-empty buckets into a contiguous array for sort. */
    KaiRcSite *flat = (KaiRcSite *) malloc(
        (size_t) kai_rc_sites_count * sizeof(KaiRcSite));
    if (!flat) return;
    int n = 0;
    int64_t total_leak = 0;
    for (int i = 0; i < KAI_RC_SITE_BUCKETS; i++) {
        if (kai_rc_sites[i].site != NULL) {
            flat[n++] = kai_rc_sites[i];
            int64_t live = kai_rc_sites[i].allocs - kai_rc_sites[i].frees;
            if (live > 0) total_leak += live;
        }
    }
    qsort(flat, (size_t) n, sizeof(KaiRcSite), kai_rc_site_cmp_leak);

    fprintf(stderr,
        "[KAI_TRACE_RC] top sites by leak (showing %d of %d distinct sites; total_leak=%lld%s)\n",
        top_n < n ? top_n : n, n, (long long) total_leak,
        kai_rc_sites_full ? "; TABLE SATURATED" : "");
    fprintf(stderr,
        "[KAI_TRACE_RC] aslr_slide=%p (subtract from site addresses for static symbolization)\n",
        (void *) kai_rc_aslr_slide());
    int limit = top_n < n ? top_n : n;
    for (int i = 0; i < limit; i++) {
        KaiRcSite *s = &flat[i];
        int64_t live = s->allocs - s->frees;
        double pct = s->allocs > 0
            ? (100.0 * (double) live / (double) s->allocs) : 0.0;
        double share = total_leak > 0
            ? (100.0 * (double) live / (double) total_leak) : 0.0;
        fprintf(stderr,
            "[KAI_TRACE_RC] site %2d %p tag=%-7s allocs=%lld frees=%lld leak=%lld leak%%=%.1f share%%=%.1f\n",
            i + 1, s->site, kai_rc_tag_name(s->tag),
            (long long) s->allocs, (long long) s->frees, (long long) live,
            pct, share);
    }
    free(flat);
}

static int kai_rc_site_registered = 0;
static void kai_rc_site_register_once(void) {
    if (kai_rc_site_registered) return;
    kai_rc_site_registered = 1;
    atexit(kai_rc_site_report);
}

/* Wrappers that ultimately call kai_alloc must NOT be inlined when
 * tracing is enabled — otherwise __builtin_return_address(0) inside
 * the wrapper points at the wrapper's parent's parent, not the
 * real emit site. Vanilla builds drop the attribute (zero overhead). */
#define KAI_RC_NOINLINE __attribute__((noinline))

/* ---------- Lane DIAG: per-leak-site attribution ----------
 *
 * Aim: map every leaked chunk back to the kaikai source function that
 * allocated it, so the fix lane (Lane FIX) can rank scope_fns by leak
 * volume and patch the missing decrefs in their emit shapes.
 *
 * Two pieces of state at alloc time:
 *  - `kai_current_scope_fn`: the kaikai fn currently executing,
 *    set by the emitter via `kai_set_scope_fn(<name>)` at the top
 *    of every generated body. Static (the kaic2 self-compile is
 *    single-threaded). Inherits from the caller for fns that don't
 *    yet carry the hook (dispatch from core / FFI), so the
 *    attribution remains stable across mixed call paths.
 *  - allocator tag (KAI_VARIANT, KAI_RECORD, …): captured from
 *    `kai_alloc_traced`'s `tag` parameter.
 *
 * Aggregation is keyed on `(scope_fn, tag)`. Per-chunk metadata stays
 * to one extra pointer (`scope_fn` field on KaiValue under
 * KAI_TRACE_RC_LEAKSITE); the agg table is a fixed open-addressed
 * hash sized at 8 K buckets — empirically the kaic2 self-compile
 * has ≤ ~600 unique kaikai fn names, so worst-case load factor is
 * ~8 % across (fn × 13 tags). */
#ifdef KAI_TRACE_RC_LEAKSITE

static const char *kai_current_scope_fn = "<root>";

static void kai_set_scope_fn(const char *name) {
    kai_current_scope_fn = (name != NULL) ? name : "<root>";
}

/* The scope is restored on the way out: without it a leaf callee's name
 * stays current and the caller's later allocations are billed to the
 * leaf, which silently invents alloc sites and hides real ones. */
typedef struct { const char *prev; } KaiScopeGuard;

static KaiScopeGuard kai_scope_enter(const char *name) {
    KaiScopeGuard g;
    g.prev = kai_current_scope_fn;
    kai_set_scope_fn(name);
    return g;
}

static KaiValue *kai_scope_leave(KaiScopeGuard g, KaiValue *v) {
    kai_current_scope_fn = g.prev;
    return v;
}

#define KAI_LEAKSITE_BUCKETS 8192

typedef struct {
    const char *scope_fn;   /* NULL = empty bucket */
    int32_t     tag;
    int64_t     allocs;
    int64_t     frees;
} KaiLeakSite;

static KaiLeakSite kai_leaksites[KAI_LEAKSITE_BUCKETS];
static int         kai_leaksites_count = 0;
static int         kai_leaksites_full  = 0;

static uint32_t kai_leaksite_hash(const char *scope, int32_t tag) {
    uintptr_t x = (uintptr_t) scope;
    x ^= (uintptr_t) ((uint32_t) tag * 0x9E3779B1u);
    x ^= x >> 33;
    x *= (uintptr_t) 0xff51afd7ed558ccdULL;
    x ^= x >> 33;
    return (uint32_t) (x & (KAI_LEAKSITE_BUCKETS - 1));
}

static KaiLeakSite *kai_leaksite_lookup(const char *scope, int32_t tag, int insert) {
    if (scope == NULL) scope = "<unknown>";
    uint32_t mask = KAI_LEAKSITE_BUCKETS - 1;
    uint32_t h = kai_leaksite_hash(scope, tag);
    for (uint32_t i = 0; i < KAI_LEAKSITE_BUCKETS; i++) {
        uint32_t k = (h + i) & mask;
        KaiLeakSite *b = &kai_leaksites[k];
        if (b->scope_fn == scope && b->tag == tag) return b;
        if (b->scope_fn == NULL) {
            if (!insert) return NULL;
            b->scope_fn = scope;
            b->tag      = tag;
            kai_leaksites_count++;
            return b;
        }
    }
    kai_leaksites_full = 1;
    return NULL;
}

static void kai_leaksite_record_alloc(const char *scope, int32_t tag) {
    KaiLeakSite *b = kai_leaksite_lookup(scope, tag, 1);
    if (b) b->allocs++;
}

static void kai_leaksite_record_free(const char *scope, int32_t tag) {
    KaiLeakSite *b = kai_leaksite_lookup(scope, tag, 0);
    if (b) b->frees++;
}

static const char *kai_leaksite_alloc_fn(int32_t tag) {
    switch (tag) {
        case KAI_VARIANT: return "kai_variant";
        case KAI_RECORD:  return "kai_record";
        case KAI_CONS:    return "kai_cons";
        case KAI_STR:     return "kai_str";
        case KAI_INT:     return "kai_int";
        case KAI_REAL:    return "kai_real";
        case KAI_CHAR:    return "kai_char";
        case KAI_CLOSURE: return "kai_closure";
        case KAI_ARRAY:   return "kai_array";
        case KAI_VEC:     return "kai_vec";
        case KAI_BOOL:    return "kai_bool";
        case KAI_UNIT:    return "kai_unit";
        case KAI_NIL:     return "kai_nil";
        case KAI_FIBER:   return "kai_fiber";
        case KAI_PID:     return "kai_pid";
        case KAI_BYTE:      return "kai_byte";
        default:          return "kai_alloc";
    }
}

static int kai_leaksite_cmp_leak(const void *a, const void *b) {
    const KaiLeakSite *x = (const KaiLeakSite *) a;
    const KaiLeakSite *y = (const KaiLeakSite *) b;
    int64_t lx = x->allocs - x->frees;
    int64_t ly = y->allocs - y->frees;
    if (ly > lx) return 1;
    if (ly < lx) return -1;
    return 0;
}

static void kai_leaksite_report(void) {
    if (getenv("KAI_TRACE_RC_QUIET")) return;
    if (kai_leaksites_count == 0) return;

    int top_n = 20;
    const char *e = getenv("KAI_TRACE_RC_LEAKSITE_TOP");
    if (e && e[0]) {
        int n = atoi(e);
        if (n > 0) top_n = n;
    }

    KaiLeakSite *flat = (KaiLeakSite *) malloc(
        (size_t) kai_leaksites_count * sizeof(KaiLeakSite));
    if (!flat) return;
    int n = 0;
    int64_t total_leak = 0;
    int64_t per_tag_leak[KAI_RC_TAGS] = {0};
    for (int i = 0; i < KAI_LEAKSITE_BUCKETS; i++) {
        if (kai_leaksites[i].scope_fn != NULL) {
            flat[n++] = kai_leaksites[i];
            int64_t live = kai_leaksites[i].allocs - kai_leaksites[i].frees;
            if (live > 0) {
                total_leak += live;
                int t = kai_leaksites[i].tag;
                if (t >= 0 && t < KAI_RC_TAGS) per_tag_leak[t] += live;
            }
        }
    }
    qsort(flat, (size_t) n, sizeof(KaiLeakSite), kai_leaksite_cmp_leak);

    int limit = top_n < n ? top_n : n;
    fprintf(stderr,
        "[KAI_TRACE_RC_LEAKSITE] top sites by leak (showing %d of %d distinct (scope_fn,tag); total_leak=%lld%s)\n",
        limit, n, (long long) total_leak,
        kai_leaksites_full ? "; TABLE SATURATED" : "");
    fprintf(stderr,
        "[KAI_TRACE_RC_LEAKSITE] columns: rank | alloc_fn | scope_fn | allocs | frees | leak | leak%% | share%%\n");
    for (int i = 0; i < limit; i++) {
        KaiLeakSite *s = &flat[i];
        int64_t live = s->allocs - s->frees;
        double pct = s->allocs > 0
            ? (100.0 * (double) live / (double) s->allocs) : 0.0;
        double share = total_leak > 0
            ? (100.0 * (double) live / (double) total_leak) : 0.0;
        fprintf(stderr,
            "[KAI_TRACE_RC_LEAKSITE] %2d | %-11s | %-40s | %10lld | %10lld | %10lld | %5.1f | %5.1f\n",
            i + 1,
            kai_leaksite_alloc_fn(s->tag),
            s->scope_fn,
            (long long) s->allocs,
            (long long) s->frees,
            (long long) live,
            pct, share);
    }
    /* Per-tag totals so checkpoint 2 (sum-by-alloc_fn vs per-tag totals)
     * can be verified at a glance from the same dump. */
    fprintf(stderr,
        "[KAI_TRACE_RC_LEAKSITE] per-tag leak totals (sum across all scope_fns):\n");
    for (int t = 0; t < KAI_RC_TAGS; t++) {
        if (per_tag_leak[t] != 0) {
            fprintf(stderr,
                "[KAI_TRACE_RC_LEAKSITE]   tag=%-7s leak=%lld\n",
                kai_rc_tag_name(t), (long long) per_tag_leak[t]);
        }
    }
    free(flat);
}

static int kai_leaksite_registered = 0;
static void kai_leaksite_register_once(void) {
    if (kai_leaksite_registered) return;
    kai_leaksite_registered = 1;
    atexit(kai_leaksite_report);
}

#define KAI_SCOPE_LEAVE(v) kai_scope_leave(_kai_sg, (v))

#endif /* KAI_TRACE_RC_LEAKSITE */

#endif /* KAI_TRACE_RC */

#ifndef KAI_SCOPE_LEAVE
#define KAI_SCOPE_LEAVE(v) (v)
#endif

#ifndef KAI_TRACE_RC
#define KAI_RC_NOINLINE
#endif

/* ---------- KAI_PROFILE_RC — per-category wall breakdown
 *
 * Independent of KAI_TRACE_RC. Times the four hot RC functions with
 * `clock_gettime(CLOCK_MONOTONIC)` and prints a per-category summary
 * at exit. Used to attribute the 16× C wall on the RB-tree benchmark
 * (docs/benchmarks/rb_tree_2026-05-09.md) to alloc / free / non-free
 * RC traffic, so the team can scope Phase 4 (variant-field unboxing)
 * vs drop-specialisation correctly.
 *
 * Build with `-DKAI_PROFILE_RC=1` to compile the wrappers in. Output
 * gates on env var KAI_PROFILE_RC=1 at run time so a single binary
 * can be timed with and without the report. Vanilla builds compile
 * to empty hooks and add zero overhead.
 *
 * Categories:
 *   - alloc    — time inside `kai_alloc` (the leaf calloc + bookkeep).
 *   - free     — time inside `kai_free_value` (the actual free + the
 *                cascading decrefs on contained children).
 *   - decref   — time inside `kai_decref` for every call that reaches
 *                the rc-- path (skips NULL and singleton early exits).
 *                Includes time spent calling `kai_free_value`; subtract
 *                the free total to get pure non-free RC traffic.
 *   - incref   — time inside `kai_incref` for every call that reaches
 *                the rc++ path (skips NULL and singleton early exits).
 *
 * clock_gettime(CLOCK_MONOTONIC) costs ~30 ns per call on macOS — at
 * ~25 M decrefs the instrumentation inflates the wall by ~1.5 s on
 * the RB-tree benchmark. Per-category PROPORTIONS remain robust;
 * absolute milliseconds under -DKAI_PROFILE_RC are not directly
 * comparable to the un-instrumented wall. The exit report prints the
 * instrumented wall alongside the categories so the gap is visible.
 *
 * Match dispatch is NOT a separate category — pattern test and
 * field-extract are emitted inline by the codegen (see
 * `_scr->variant_tag` reads in compiler-emitted C), so there
 * is no central function to wrap. It folds into the un-attributed
 * "other" bucket alongside everything else (calls, arithmetic,
 * stack management).
 */
#ifdef KAI_PROFILE_RC
#include <time.h>

static int64_t kai_prof_alloc_ns   = 0;
static int64_t kai_prof_free_ns    = 0;
static int64_t kai_prof_incref_ns  = 0;
static int64_t kai_prof_decref_ns  = 0;
static int64_t kai_prof_alloc_n    = 0;
static int64_t kai_prof_free_n     = 0;
static int64_t kai_prof_incref_n   = 0;
static int64_t kai_prof_decref_n   = 0;
static int64_t kai_prof_decref_to_zero_n = 0;
static struct timespec kai_prof_t0;
static int kai_prof_init_done = 0;
static int kai_prof_enabled = 0;

/* Exclusive-time stack. The four hot RC functions call each other
 * (kai_decref → kai_free_value → kai_decref → ...). Naive timing
 * double-counts nested time. To get exclusive (self-only) time per
 * category, every active call records its start_ns and accumulates
 * the gross duration of any child instrumented call into a `child_ns`
 * slot; on exit, exclusive = (now - start) - child_ns is added to the
 * category counter, and gross time is bubbled to the parent's slot.
 *
 * Stack depth 32 is overkill — the deepest realistic chain is decref
 * → free_value → decref → free_value → ... bounded by tree depth (~30
 * for 1M nodes). Static fixed array; saturates on overflow (very
 * defensively — if it ever fires we silently mis-attribute, no crash). */
#define KAI_PROF_STACK_CAP 64
typedef struct {
    int64_t start_ns;
    int64_t child_ns;
} KaiProfFrame;
static KaiProfFrame kai_prof_stack[KAI_PROF_STACK_CAP];
static int kai_prof_sp = 0;

static inline int64_t kai_prof_now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t) ts.tv_sec * 1000000000LL + (int64_t) ts.tv_nsec;
}

static inline int kai_prof_push(void) {
    if (kai_prof_sp >= KAI_PROF_STACK_CAP) return -1;  /* saturate */
    int idx = kai_prof_sp++;
    kai_prof_stack[idx].start_ns = kai_prof_now_ns();
    kai_prof_stack[idx].child_ns = 0;
    return idx;
}

static inline int64_t kai_prof_pop_exclusive(int idx) {
    if (idx < 0) return 0;
    int64_t end = kai_prof_now_ns();
    int64_t gross = end - kai_prof_stack[idx].start_ns;
    int64_t self  = gross - kai_prof_stack[idx].child_ns;
    if (self < 0) self = 0;  /* clock noise can produce tiny negatives */
    kai_prof_sp = idx;  /* unwind any deeper saturated frames defensively */
    /* Bubble gross time to parent so its exclusive subtraction works. */
    if (idx > 0) kai_prof_stack[idx - 1].child_ns += gross;
    return self;
}

static void kai_prof_report(void) {
    if (!getenv("KAI_PROFILE_RC")) return;
    struct timespec t1;
    clock_gettime(CLOCK_MONOTONIC, &t1);
    int64_t wall_ns =
        ((int64_t) t1.tv_sec - (int64_t) kai_prof_t0.tv_sec) * 1000000000LL
      + ((int64_t) t1.tv_nsec - (int64_t) kai_prof_t0.tv_nsec);
    int64_t alloc_ns  = kai_prof_alloc_ns;
    int64_t free_ns   = kai_prof_free_ns;
    int64_t incref_ns = kai_prof_incref_ns;
    int64_t decref_ns = kai_prof_decref_ns;
    /* Categories are exclusive (self-only) — no overlap. */
    int64_t rc_traffic_ns = incref_ns + decref_ns;
    int64_t accounted_ns  = alloc_ns + free_ns + rc_traffic_ns;
    int64_t other_ns      = wall_ns - accounted_ns;
    fprintf(stderr,
        "[KAI_PROFILE_RC] wall_ms=%lld alloc_ms=%lld free_ms=%lld "
        "rc_traffic_ms=%lld other_ms=%lld\n",
        (long long) (wall_ns / 1000000),
        (long long) (alloc_ns / 1000000),
        (long long) (free_ns  / 1000000),
        (long long) (rc_traffic_ns / 1000000),
        (long long) (other_ns / 1000000));
    fprintf(stderr,
        "[KAI_PROFILE_RC] decref_ms=%lld (self) incref_ms=%lld (self)\n",
        (long long) (decref_ns / 1000000),
        (long long) (incref_ns / 1000000));
    fprintf(stderr,
        "[KAI_PROFILE_RC] calls alloc=%lld free=%lld incref=%lld "
        "decref=%lld decref_to_zero=%lld\n",
        (long long) kai_prof_alloc_n,
        (long long) kai_prof_free_n,
        (long long) kai_prof_incref_n,
        (long long) kai_prof_decref_n,
        (long long) kai_prof_decref_to_zero_n);
    if (wall_ns > 0) {
        fprintf(stderr,
            "[KAI_PROFILE_RC] share alloc=%.1f%% free=%.1f%% "
            "rc_traffic=%.1f%% other=%.1f%%\n",
            100.0 * alloc_ns / wall_ns,
            100.0 * free_ns / wall_ns,
            100.0 * rc_traffic_ns / wall_ns,
            100.0 * other_ns / wall_ns);
    }
}

static void kai_prof_init(void) {
    if (kai_prof_init_done) return;
    kai_prof_init_done = 1;
    const char *e = getenv("KAI_PROFILE_RC");
    kai_prof_enabled = (e && e[0] && e[0] != '0') ? 1 : 0;
    if (!kai_prof_enabled) return;
    clock_gettime(CLOCK_MONOTONIC, &kai_prof_t0);
    atexit(kai_prof_report);
}

#define KAI_PROF_ENTER()           \
    int _kai_prof_idx = -1;        \
    do {                           \
        if (!kai_prof_init_done) kai_prof_init(); \
        if (kai_prof_enabled) _kai_prof_idx = kai_prof_push(); \
    } while (0)

#define KAI_PROF_EXIT(category)                                              \
    do {                                                                     \
        if (kai_prof_enabled) {                                              \
            kai_prof_##category##_ns += kai_prof_pop_exclusive(_kai_prof_idx); \
            kai_prof_##category##_n++;                                       \
        }                                                                    \
    } while (0)

#else /* !KAI_PROFILE_RC */

#define KAI_PROF_ENTER()        ((void) 0)
#define KAI_PROF_EXIT(category) ((void) 0)

#endif /* KAI_PROFILE_RC */

/* ---------- variant_name histogram
 *
 * Independent of KAI_TRACE_RC. Counts variant alloc/free traffic keyed on
 * the `variant_name` string-literal pointer (stable across runs, immune to
 * the tail-call ABI bug that contaminates address-keyed attribution).
 *
 * Opt-in: build with `-DKAI_TRACE_VAR_NAMES=1`. Vanilla builds compile to
 * empty hooks; emitted IR (and selfhost byte-identity) is unchanged.
 *
 * Output: at exit a destructor dumps `[VAR_NAME] <name> allocs=A frees=F
 * leak=A-F` lines sorted by leak desc to stderr. Suppressed by
 * KAI_TRACE_RC_QUIET=1 (shared with the address-keyed tracer).
 */
#ifdef KAI_TRACE_VAR_NAMES

#define KAI_VAR_NAME_BUCKETS 4096

typedef struct {
    const char *name;
    int64_t allocs;       /* invocation count: every kai_variant_u(_, name, ...) call */
    int64_t real_allocs;  /* physical allocs: invocations that miss singleton/immortal cache */
    int64_t frees;
} KaiVarNameBucket;

static KaiVarNameBucket kai_var_names[KAI_VAR_NAME_BUCKETS];
static int kai_var_names_count;

static KaiVarNameBucket *kai_var_name_lookup(const char *name) {
    if (name == NULL) return NULL;
    uintptr_t k = (uintptr_t) name;
    uint32_t h = (uint32_t) ((k ^ (k >> 16)) * 0x9e3779b1u);
    for (int probe = 0; probe < KAI_VAR_NAME_BUCKETS; ++probe) {
        int i = (int) ((h + probe) & (KAI_VAR_NAME_BUCKETS - 1));
        if (kai_var_names[i].name == NULL) {
            kai_var_names[i].name = name;
            kai_var_names_count++;
            return &kai_var_names[i];
        }
        if (kai_var_names[i].name == name) return &kai_var_names[i];
    }
    return NULL; /* table full — silently drop */
}

static void kai_var_name_record_alloc(const char *name) {
    KaiVarNameBucket *b = kai_var_name_lookup(name);
    if (b) b->allocs++;
}

static void kai_var_name_record_real_alloc(const char *name) {
    KaiVarNameBucket *b = kai_var_name_lookup(name);
    if (b) b->real_allocs++;
}

static void kai_var_name_record_free(const char *name) {
    KaiVarNameBucket *b = kai_var_name_lookup(name);
    if (b) b->frees++;
}

#define KAI_VAR_NAME_ALLOC(name)      kai_var_name_record_alloc(name)
#define KAI_VAR_NAME_REAL_ALLOC(name) kai_var_name_record_real_alloc(name)
#define KAI_VAR_NAME_FREE(name)       kai_var_name_record_free(name)

#else /* !KAI_TRACE_VAR_NAMES */

#define KAI_VAR_NAME_ALLOC(name)      ((void) 0)
#define KAI_VAR_NAME_REAL_ALLOC(name) ((void) 0)
#define KAI_VAR_NAME_FREE(name)       ((void) 0)

#endif /* KAI_TRACE_VAR_NAMES */

/* Koka-packed header: per-node variant_name / slot_mask are gone; tag→*
 * tables recover them (populated at first construction). Mirrors stage2. */
#define KAI_VARNAME_TABLE_INIT 256
static const char **kai_varname_table = NULL;
static int kai_varname_table_cap = 0;
static void kai_varname_register(int32_t tag, const char *name) {
    if (tag < 0 || name == NULL) return;
    if (tag >= kai_varname_table_cap) {
        int newcap = kai_varname_table_cap == 0 ? KAI_VARNAME_TABLE_INIT : kai_varname_table_cap;
        while (tag >= newcap) newcap *= 2;
        kai_varname_table = (const char **) realloc(kai_varname_table, (size_t) newcap * sizeof(char *));
        for (int i = kai_varname_table_cap; i < newcap; ++i) kai_varname_table[i] = NULL;
        kai_varname_table_cap = newcap;
    }
    if (kai_varname_table[tag] == NULL) kai_varname_table[tag] = name;
}
static const char *kai_variant_name_of(int32_t tag) {
    if (tag >= 0 && tag < kai_varname_table_cap && kai_varname_table[tag] != NULL) return kai_varname_table[tag];
    return "";
}
static uint32_t *kai_slotmask_table = NULL;
static int kai_slotmask_table_cap = 0;
static uint8_t *kai_slotmask_seen = NULL;
static void kai_slotmask_register(int32_t tag, uint32_t mask) {
    if (tag < 0) return;
    if (tag >= kai_slotmask_table_cap) {
        int newcap = kai_slotmask_table_cap == 0 ? KAI_VARNAME_TABLE_INIT : kai_slotmask_table_cap;
        while (tag >= newcap) newcap *= 2;
        kai_slotmask_table = (uint32_t *) realloc(kai_slotmask_table, (size_t) newcap * sizeof(uint32_t));
        kai_slotmask_seen  = (uint8_t *)  realloc(kai_slotmask_seen,  (size_t) newcap * sizeof(uint8_t));
        for (int i = kai_slotmask_table_cap; i < newcap; ++i) { kai_slotmask_table[i] = 0; kai_slotmask_seen[i] = 0; }
        kai_slotmask_table_cap = newcap;
    }
    if (!kai_slotmask_seen[tag]) { kai_slotmask_table[tag] = mask; kai_slotmask_seen[tag] = 1; }
}
static uint32_t kai_slot_mask_of(int32_t tag) {
    if (tag >= 0 && tag < kai_slotmask_table_cap) return kai_slotmask_table[tag];
    return 0;
}

/* ---------- KAI_MAX_HEAP: process heap ceiling (host containment) ----------
 *
 * Caps total committed heap so a runaway aborts clean instead of dragging
 * the host into an OOM hang (on macOS the RAM compressor masks exhaustion;
 * RLIMIT_AS / `ulimit -v` are no-ops, so there is no OS ceiling at all).
 * Set `KAI_MAX_HEAP` to a byte count or a k/m/g-suffixed size (e.g. `4g`).
 * Unset/empty/unparseable -> no cap, one predicted branch per grow point.
 *
 * The counter is monotonic high-water (commit, not live). stage0 has no
 * slab allocator, so it is charged per object at each grow point — cell
 * calloc, variant block, slot array, arena chunk, and string/array
 * payloads — so no allocation path grows past the ceiling uncounted.
 * Single OS thread (fibers share it), so a plain global needs no sync. */
static size_t kai_heap_limit_cached = 0;   /* 0 = no cap */
static int    kai_heap_inited       = 0;
static size_t kai_heap_committed    = 0;

static size_t kai_heap_limit(void) {
    if (!kai_heap_inited) {
        kai_heap_inited = 1;
        const char *raw = getenv("KAI_MAX_HEAP");
        if (raw && *raw) {
            char *end = NULL;
            unsigned long long n = strtoull(raw, &end, 10);
            unsigned long long mul = 1;
            if (end && *end) {
                switch (*end) {
                    case 'k': case 'K': mul = 1024ULL; break;
                    case 'm': case 'M': mul = 1024ULL * 1024ULL; break;
                    case 'g': case 'G': mul = 1024ULL * 1024ULL * 1024ULL; break;
                    default: mul = 0; break;   /* junk suffix -> no cap */
                }
                if (mul && end[1]) mul = 0;    /* trailing junk after suffix -> no cap */
            }
            if (mul && n > 0 && n <= (unsigned long long) ((size_t) -1) / mul) {
                kai_heap_limit_cached = (size_t) (n * mul);
            }
        }
    }
    return kai_heap_limit_cached;
}

static void kai_heap_charge(size_t sz) {
    size_t limit = kai_heap_limit();
    if (limit && kai_heap_committed + sz > limit) {
        fprintf(stderr,
            "kai: heap limit exceeded (KAI_MAX_HEAP=%s, used %zu bytes)\n",
            getenv("KAI_MAX_HEAP"), kai_heap_committed);
        exit(1);
    }
    kai_heap_committed += sz;
}

/* malloc/realloc that charge the payload against the ceiling and fold in
 * the OOM check shared by every value-heap allocation. */
static void *kai_heap_malloc(size_t sz) {
    kai_heap_charge(sz);
    void *p = malloc(sz);
    if (!p) { fprintf(stderr, "kai: out of memory\n"); exit(1); }
    return p;
}

static void *kai_heap_realloc(void *ptr, size_t old_sz, size_t new_sz) {
    if (new_sz > old_sz) kai_heap_charge(new_sz - old_sz);
    void *p = realloc(ptr, new_sz);
    if (!p) { fprintf(stderr, "kai: out of memory\n"); exit(1); }
    return p;
}

#ifdef KAI_TRACE_RC
static void kai_slots_free(KaiVarSlot *slots, int n) { (void) n; free(slots); }
static KaiValue *kai_alloc_traced(KaiTag tag, void *site) {
#else
/* fixed-size cell free-list (Koka/mimalloc
 * model). Every KaiValue is the same size, so a freed cell can host the
 * next allocation without a malloc/free round-trip. This is the
 * size-keyed reuse Koka gets implicitly from its heap: the functional
 * rebuild's discarded spine cells are recycled by the very next
 * constructor of the same size, WITHOUT any compiler-level token
 * threading. Bounded so a transient spike does not pin memory forever.
 *
 * Disabled under KAI_TRACE_RC / KAI_PROFILE_RC: those modes poison freed
 * cells and rely on exact malloc/free pairing for leak attribution, so
 * recycling would corrupt their bookkeeping. The free-list is a pure
 * production-path allocator optimisation — RC semantics and emitted code
 * are byte-identical; only the malloc/free traffic changes. */
#if !defined(KAI_TRACE_RC) && !defined(KAI_PROFILE_RC) && !defined(KAI_NO_CELL_POOL)
#define KAI_CELL_POOL_ACTIVE 1
/* Cap sized for the functional-rebuild working set. The rb-tree churns
 * a ~1M-cell live set with a deep free/realloc cycle; a cap below the
 * peak free-list depth spills to libc and the wall destabilises around
 * the 10× target (measured: 262Ki oscillates 9.9–10.3× by run, 1Mi
 * holds a stable 9.8–9.9×). 1Mi entries (8 MB of pointers, lazy .bss)
 * keep the recycle hit-rate high; beyond it we fall through to
 * malloc/free. */
#define KAI_CELL_POOL_CAP 1048576
static KaiValue *kai_cell_pool[KAI_CELL_POOL_CAP];
static int kai_cell_pool_n = 0;

/* Companion free-list for the variant `slots[]` arrays, keyed by arity
 * (the dominant per-node malloc alongside the cell header). Arity 1..8
 * covers every variant the functional rebuild churns; larger arities
 * fall through to malloc/free. Sized to match the cell pool's working
 * set so slot reuse does not become the spill bottleneck. */
#define KAI_SLOT_POOL_MAXN 8
#define KAI_SLOT_POOL_CAP  1048576
static KaiVarSlot *kai_slot_pool[KAI_SLOT_POOL_MAXN + 1][KAI_SLOT_POOL_CAP];
static int kai_slot_pool_n[KAI_SLOT_POOL_MAXN + 1];

static void kai_slots_free(KaiVarSlot *slots, int n) {
    if (slots == NULL) return;
#ifndef KAI_NO_SLOT_POOL
    if (n >= 1 && n <= KAI_SLOT_POOL_MAXN && kai_slot_pool_n[n] < KAI_SLOT_POOL_CAP) {
        kai_slot_pool[n][kai_slot_pool_n[n]++] = slots;
        return;
    }
#endif
    free(slots);
}
#else
static void kai_slots_free(KaiVarSlot *slots, int n) { (void) n; free(slots); }
#endif

static KaiValue *kai_alloc(KaiTag tag) {
#endif
    KAI_PROF_ENTER();
#ifdef KAI_CELL_POOL_ACTIVE
    KaiValue *v;
    if (kai_cell_pool_n > 0) {
        v = kai_cell_pool[--kai_cell_pool_n];
        /* Zero the struct so callers see calloc-equivalent state (the
         * union, slots ptr, etc. must start clean). */
        memset(v, 0, sizeof(KaiValue));
    } else {
        kai_heap_charge(sizeof(KaiValue));
        v = (KaiValue *) calloc(1, sizeof(KaiValue));
    }
#else
    kai_heap_charge(sizeof(KaiValue));
    KaiValue *v = (KaiValue *) calloc(1, sizeof(KaiValue));
#endif
    if (!v) { fprintf(stderr, "kai: out of memory\n"); exit(1); }
    v->rc = 1;
    v->tag = (uint8_t) tag;
    /* trace */
    kai_rc_alloc_total++;
    kai_rc_live_now++;
    if (kai_rc_live_now > kai_rc_live_peak) kai_rc_live_peak = kai_rc_live_now;
    if ((int) tag >= 0 && (int) tag < KAI_RC_TAGS) kai_rc_alloc_by_tag[(int) tag]++;
#ifdef KAI_TRACE_RC
    v->alloc_site = site;
    kai_rc_site_record_alloc(site, (int32_t) tag);
    kai_rc_site_register_once();
    kai_rc_history_log(v, /* op=alloc */ 0, (int32_t) tag);
#endif
#ifdef KAI_TRACE_RC_LEAKSITE
    v->scope_fn = kai_current_scope_fn;
    kai_leaksite_record_alloc(kai_current_scope_fn, (int32_t) tag);
    kai_leaksite_register_once();
#endif
    KAI_PROF_EXIT(alloc);
    return v;
}

#ifdef KAI_TRACE_RC
/* Macro shim: every call to kai_alloc(tag) inside a wrapper captures
 * the wrapper's caller (the real emit site) via
 * __builtin_return_address(0). Wrappers must be marked
 * KAI_RC_NOINLINE for this to point at the right frame. */
#define kai_alloc(tag) kai_alloc_traced((tag), __builtin_return_address(0))
#endif

/* Variant block: header + n inline slots in one allocation (Koka-packed,
 * 48 B for 5 slots). Slots overlap the union at `offsetof(KaiValue, as)`,
 * so the block size is that offset + n slots. Mirrors stage2's allocator.
 * Using `offsetof` (rather than the old `&((KaiValue*)1)->...` bogus-pointer
 * trick) is both portable and free of the UBSan misaligned-pointer warning. */
static size_t kai_var_block_size(int n) {
    size_t base = offsetof(KaiValue, as);
    size_t need = base + (size_t) n * sizeof(KaiVarSlot);
    return need < sizeof(KaiValue) ? sizeof(KaiValue) : need;
}

static KaiValue *kai_alloc_var(int n) {
    kai_heap_charge(kai_var_block_size(n));
    KaiValue *v = (KaiValue *) calloc(1, kai_var_block_size(n));
    if (!v) { fprintf(stderr, "kai: out of memory\n"); exit(1); }
    v->rc = 1;
    v->tag = (uint8_t) KAI_VARIANT;
    kai_rc_alloc_total++;
    kai_rc_live_now++;
    if (kai_rc_live_now > kai_rc_live_peak) kai_rc_live_peak = kai_rc_live_now;
    if ((int) KAI_VARIANT >= 0 && (int) KAI_VARIANT < KAI_RC_TAGS) kai_rc_alloc_by_tag[(int) KAI_VARIANT]++;
    return v;
}

/* m5 #7: constant pool for nullary primitives.
 *
 * `kai_unit()`, `kai_bool(true)`, `kai_bool(false)`, `kai_nil()` are
 * the four nullary constructors that dominated the per-tag alloc
 * breakdown on kaic2 self-compile (~78% combined). Returning shared
 * static singletons collapses every call to those factories into a
 * pointer to .data, eliminating the calloc and the four
 * `kai_rc_alloc_total` / `kai_rc_alloc_by_tag[]` increments per call.
 *
 * Singletons carry `rc = INT32_MAX` as a saturation sentinel.
 * `kai_incref` / `kai_decref` short-circuit when they see the
 * sentinel, so RC bookkeeping skips the singletons entirely:
 *   - incref leaves rc as-is (no overflow toward zero).
 *   - decref never triggers `kai_free_value` on a static, which
 *     would otherwise call `free()` on .data and crash.
 * The sentinel costs one extra `int` compare in the hot RC path;
 * the saved alloc/free traffic dominates by orders of magnitude.
 *
 * Selfhost stays byte-identical because the emitted text is
 * unchanged — only the runtime semantics shift.
 */
static KaiValue kai_singleton_unit  = { .rc = INT32_MAX, .tag = KAI_UNIT, .as = { .b = 0 } };
static KaiValue kai_singleton_true  = { .rc = INT32_MAX, .tag = KAI_BOOL, .as = { .b = 1 } };
static KaiValue kai_singleton_false = { .rc = INT32_MAX, .tag = KAI_BOOL, .as = { .b = 0 } };
static KaiValue kai_singleton_nil   = { .rc = INT32_MAX, .tag = KAI_NIL,  .as = { .b = 0 } };

/* opt-in Perceus regions: bump-arena primitive (P0).
 *
 * A `region { ... }` block bump-allocates every value constructed
 * inside it into an arena and frees the whole arena in one shot when
 * the brace closes — no per-value RC traffic, no per-value free walk.
 * This pays where allocation is tight LIFO scratch (lexer / parser /
 * formatter buffers): issue #120.
 *
 * KEY TRICK (asu + linus, docs/issue-120-regions-design.md): an arena
 * value carries `rc = INT32_MAX`, the EXISTING saturation sentinel the
 * runtime already short-circuits in kai_incref / kai_decref /
 * kai_check_unique. So to the RC machinery an arena value is
 * indistinguishable from a singleton:
 *   - decref is a no-op (kai_decref returns early on INT32_MAX) — FREE.
 *   - reuse-in-place auto-disables (kai_check_unique returns 0 for
 *     INT32_MAX) — FREE, no Perceus pass change.
 * No new tag, no new branch in the hot RC path, no struct growth.
 *
 * BOOKKEEPING LANDMINE: because kai_arena_free reclaims in bulk
 * WITHOUT walking values, kai_rc_live_now is never decremented per
 * value. Left alone, KAI_TRACE_RC leaked-vs-iterations gates would
 * report false leaks. Fix: a SEPARATE per-arena live count
 * (`n_live`) is subtracted from kai_rc_live_now on free, and the
 * dedicated kai_arena_alloc_total / kai_arena_free_total counters are
 * surfaced in kai_rc_report() so a wrong-codegen silent leak (a
 * non-region value mistakenly arena-allocated — invisible to ASAN
 * because nothing is freed) shows up as alloc/free divergence.
 *
 * PORTABILITY: malloc-backed chunks, NOT mmap — stage0 must build on
 * any ANSI cc with zero deps (CLAUDE.md "no deps in stage0"). The
 * arena stack is a plain global, not __thread: kaikai fibers each run
 * to a suspension point on the OS thread that dispatched them, so a
 * region never spans a fiber switch in v1. A per-fiber arena stack is
 * the natural follow-up once regions are allowed to straddle await
 * (see docs/lane-experience-issue-120.md). */

#define KAI_ARENA_CHUNK_BYTES (64 * 1024)
#define KAI_ARENA_ALIGN       16

typedef struct KaiArenaChunk {
    struct KaiArenaChunk *next;   /* grow-only singly-linked list */
    size_t                used;   /* bytes consumed in `data` */
    size_t                cap;    /* usable bytes in `data` */
    unsigned char        *data;   /* malloc-backed payload */
} KaiArenaChunk;

typedef struct KaiArena {
    KaiArenaChunk *head;          /* current (most-recently-grown) chunk */
    int64_t        n_live;        /* KaiValue headers stamped into this arena */
} KaiArena;

/* Lexical region stack. `region { ... }` pushes a fresh arena on
 * entry and pops+frees it on exit; constructors inside the block call
 * kai_arena_alloc on the current top. Nesting is bounded by lexical
 * block depth — 64 is far beyond any realistic region nesting and
 * keeps the stack a flat global with no allocation of its own. */
#define KAI_ARENA_STACK_MAX 64
static KaiArena kai_arena_stack[KAI_ARENA_STACK_MAX];
static int      kai_arena_sp = 0;

static size_t kai_arena_align_up(size_t n) {
    return (n + (KAI_ARENA_ALIGN - 1)) & ~((size_t) (KAI_ARENA_ALIGN - 1));
}

static KaiArenaChunk *kai_arena_chunk_new(size_t need) {
    size_t cap = KAI_ARENA_CHUNK_BYTES;
    if (need > cap) cap = need;               /* oversized single object */
    kai_heap_charge(sizeof(KaiArenaChunk) + cap);
    KaiArenaChunk *c = (KaiArenaChunk *) malloc(sizeof(KaiArenaChunk));
    if (!c) { fprintf(stderr, "kai: out of memory (arena chunk)\n"); exit(1); }
    c->data = (unsigned char *) malloc(cap);
    if (!c->data) { fprintf(stderr, "kai: out of memory (arena data)\n"); exit(1); }
    c->next = NULL;
    c->used = 0;
    c->cap  = cap;
    return c;
}

static void kai_arena_init(KaiArena *a) {
    a->head   = NULL;
    a->n_live = 0;
}

/* Raw aligned bump for interior storage (record `fields`, variant
 * `slots`, array `items`, KAI_STR `bytes`) so an aggregate built in a
 * region keeps ALL of its memory inside the arena — otherwise the
 * interior arrays would dangle on bulk free. Returns uninitialised
 * memory; the caller writes it. Not refcounted, not a KaiValue. */
static void *kai_arena_raw(KaiArena *a, size_t nbytes) {
    size_t need = kai_arena_align_up(nbytes ? nbytes : 1);
    if (!a->head || a->head->used + need > a->head->cap) {
        KaiArenaChunk *c = kai_arena_chunk_new(need);
        c->next = a->head;
        a->head = c;
    }
    void *p = a->head->data + a->head->used;
    a->head->used += need;
    return p;
}

/* Bump a KaiValue header into the arena, stamped with the immortal
 * sentinel so RC skips it. Mirrors kai_alloc's header init (rc, tag,
 * zeroed union) but never calls calloc/free and never touches the
 * per-value RC counters — only the dedicated arena counters. Live-now
 * is bumped so live_peak stays honest mid-region; kai_arena_free
 * subtracts the whole batch back. */
static KaiValue *kai_arena_alloc(KaiArena *a, KaiTag tag) {
    KaiValue *v = (KaiValue *) kai_arena_raw(a, sizeof(KaiValue));
    memset(v, 0, sizeof(KaiValue));
    v->rc  = INT32_MAX;                 /* immortal sentinel: decref no-op */
    v->tag = (uint8_t) tag;
    a->n_live++;
    kai_arena_alloc_total++;
    kai_rc_live_now++;
    if (kai_rc_live_now > kai_rc_live_peak) kai_rc_live_peak = kai_rc_live_now;
    return v;
}

/* Bulk reclaim: free every chunk WITHOUT walking values (the whole
 * point — no per-value free, no per-value decref). Balance the trace
 * ledger by subtracting this arena's live count from kai_rc_live_now
 * and crediting kai_arena_free_total, then reset so the arena can be
 * reused. */
static void kai_arena_free(KaiArena *a) {
    KaiArenaChunk *c = a->head;
    while (c) {
        KaiArenaChunk *next = c->next;
        free(c->data);
        free(c);
        c = next;
    }
    kai_arena_free_total += a->n_live;
    kai_rc_live_now      -= a->n_live;
    a->head   = NULL;
    a->n_live = 0;
}


static KaiArena *kai_arena_push(void) {
    if (kai_arena_sp >= KAI_ARENA_STACK_MAX) {
        fprintf(stderr, "kai: region nesting exceeds %d\n", KAI_ARENA_STACK_MAX);
        exit(1);
    }
    KaiArena *a = &kai_arena_stack[kai_arena_sp++];
    kai_arena_init(a);
    return a;
}

static KaiArena *kai_arena_current(void) {
    if (kai_arena_sp == 0) return NULL;     /* not inside a region */
    return &kai_arena_stack[kai_arena_sp - 1];
}

static void kai_arena_pop(void) {
    if (kai_arena_sp == 0) return;
    kai_arena_free(&kai_arena_stack[--kai_arena_sp]);
}


/* Reuse-in-place predicate: true only for a uniquely owned, non-immortal value. */
static int kai_check_unique(KaiValue *v) {
    return v != NULL && v->rc == 1 && v->rc != INT32_MAX;
}

static KaiValue *kai_incref(KaiValue *v) {
    if (!v || v->rc == INT32_MAX) {
#ifdef KAI_TRACE_RC
        if (v) kai_rc_history_log(v, /* op=incref */ 1, v->tag);
#endif
        return v;
    }
    KAI_PROF_ENTER();
    v->rc++;
    /* counter is ALWAYS compiled (parallels kai_rc_alloc_total),
     * reported only under the KAI_TRACE_RC env var at exit. Keeping it
     * behind `#ifdef KAI_TRACE_RC` made every `kai build`-produced binary
     * report incref_total=0 (the wrapper does not pass -DKAI_TRACE_RC),
     * so every "RC balanced" gate that read this line passed vacuously. */
    kai_rc_incref_total++;
#ifdef KAI_TRACE_RC
    kai_rc_history_log(v, /* op=incref */ 1, v->tag);
#endif
    KAI_PROF_EXIT(incref);
    return v;
}
static void       kai_decref(KaiValue *v);

/* m8 #1/#3: KaiFiber definitions sit here (before kai_free_value)
 * because KAI_FIBER values own their KaiFiber struct and the free
 * path needs the full layout. The handler-stack runtime
 * (KaiEvidence + push/pop/lookup) lives further down; KaiFiber only
 * holds a `KaiEvidence *`, so a forward declaration is enough. The
 * Spawn default handlers (kai_default_spawn_*) come later in the
 * file too — they reach the struct through this declaration and use
 * kai_apply (defined further down) to invoke spawned thunks. */
typedef struct KaiEvidence KaiEvidence;

/* fiber lifecycle states. The pre-v0.4.0 runtime ran
 * `spawn` synchronously and only ever needed NEW/DONE; the m8.x
 * cooperative scheduler (landed v0.4.0) adds READY (enqueued in the
 * run queue), RUNNING (currently dispatched), and PARKED (blocked
 * on await / receive / send). Spec: docs/fibers-impl.md §*Fiber
 * state machine*. The numeric values are not stable across versions
 * — no ABI commitment yet (CLAUDE.md "Backward compatibility — not
 * promised until post-MVP"). */
typedef enum {
    KAI_FIBER_NEW       = 0,
    KAI_FIBER_READY     = 1,  /* m8.x */
    KAI_FIBER_RUNNING   = 2,  /* m8.x */
    KAI_FIBER_PARKED    = 3,  /* m8.x */
    KAI_FIBER_DONE      = 4,
    KAI_FIBER_CANCELLED = 5
} KaiFiberState;

typedef struct KaiFiber   KaiFiber;
typedef struct KaiNursery KaiNursery;     /* defined below */
typedef struct KaiLinkNode KaiLinkNode;  /* Phase 5 — defined below */
typedef struct KaiMonitorNode KaiMonitorNode;  /* Tier 2 Monitor — defined below */

struct KaiFiber {
    KaiEvidence    *evidence_top;
    int             cancel_requested;  /* Spawn.cancel(target) sets this */
    int             cancel_delivered;  /* Cancel.raise() injected once   */
    KaiFiber       *sched_next;        /* intrusive ready-queue link          */
    KaiFiber       *parent;            /* spawning fiber, NULL for the root   */
    KaiFiberState   state;
    KaiValue       *thunk;             /* held alive while the fiber runs     */
    KaiValue       *result;            /* set on DONE; what await returns     */
    /* m8.x cooperative scheduler additions. Spec: docs/fibers-impl.md
     * §*Scheduler*. main_fiber leaves ctx zero-initialised (filled in
     * by getcontext on first dispatch); spawned fibers fill ctx via
     * makecontext + a heap-allocated stack. */
    ucontext_t      ctx;               /* swapcontext target              */
    void           *stack_base;        /* heap-allocated; freed on RC=0   */
    size_t          stack_size;        /* set per fiber (env-configurable) */
    KaiFiber       *awaiters_head;     /* per-fiber awaiter chain head    */
    KaiFiber       *awaiters_next;     /* link into another fiber's chain */
    /* Cancel delivery at yield points. The trampoline
     * sets up cancel_pad with setjmp before running the body; the
     * yield-point hook in kai_evidence_lookup* longjmps here when the
     * fiber's cancel_requested flag fires, unwinding the body to the
     * trampoline's cancel branch (state=CANCELLED). cancel_pad_set
     * gates the longjmp so it's only attempted while the pad is live
     * — main_fiber never runs through the trampoline, so its
     * cancel_pad stays unset and Cancel.raise() in main falls back to
     * exit(0) (the m8 v1 behaviour for unhandled root cancellation). */
    jmp_buf         cancel_pad;
    int             cancel_pad_set;
    /* Fiber-level trap isolation. A recoverable trap (index out of
     * range, divide by zero, non-exhaustive match) unwinds to
     * cancel_pad like Cancel does, but sets `trapped` so the
     * trampoline reports KAI_EXIT_TRAPPED instead of CRASHED — a
     * program bug, distinguishable from cooperative cancellation.
     * trap_msg is a static C string (never freed). With no pad
     * installed (main_fiber) a trap terminates the process. */
    int             trapped;
    const char     *trap_msg;
    /* Phase 5 — intrusive list of linked peer fibers. Walked at
     * trampoline termination (DONE or CANCELLED branches) to set
     * cancel_requested on each peer. Owned by the fiber; nodes are
     * freed during the propagation walk and as a safety net in
     * kai_free_value's KAI_FIBER branch. */
    KaiLinkNode    *linked_head;
    /* m8 bug #12 (per-fiber dispatch state). Points at the evidence
     * node whose clause body is currently on this fiber's stack, or
     * NULL otherwise. `kai_evidence_lookup_node` skips it so a
     * `Eff.op(...)` invoked from inside the clause resolves to the
     * outer handler instead of recursing. Lives on the fiber (not
     * the node) because spawned fibers inherit the parent's
     * evidence_top — the same node is shared across fibers, so the
     * "in dispatch right now" state must be per-fiber. The op-call
     * site saves the previous value, sets this to its own node,
     * runs the clause, then restores. */
    KaiEvidence    *in_dispatch_node;
    /* back-pointer to the KaiValue wrapper that owns this
     * fiber struct. Set in kai_fiber_value when the wrapper is
     * allocated; the scheduler holds an incref on the wrapper from
     * spawn-enqueue until the trampoline's DONE/CANCELLED tail, which
     * `kai_decref`s `value`. Pairing the scheduler-side ref with the
     * caller-side ref makes `let _ = fiber_spawn(…)` (discarding the
     * Fiber value) safe: the wrapper stays alive while the struct is
     * still referenced from the run queue. NULL on `kai_main_fiber`,
     * which has no wrapper (it represents the OS thread). */
    KaiValue       *value;
    /* Tier 2 — trap-exit semantics. When 0 (default), a linked peer's
     * termination sets cancel_requested on this fiber (the v1 uniform
     * propagation). When 1, the propagation walk pushes a String into
     * this fiber's mailbox instead — "Normal" if the peer terminated
     * via DONE, "Crashed" if via CANCELLED — and leaves
     * cancel_requested untouched. Toggled by Spawn.set_trap_exit;
     * spec: docs/actors.md §*Supervision: links and monitors* /
     * *Trap-exit semantics*. The flag is per-fiber, not per-link, so
     * it must be set before the link that should respect it; later
     * toggles affect future propagations only. */
    int             trap_exit;
    /* Tier 2 — most-recently-allocated mailbox owned by this fiber.
     * Set by kai_mailbox_alloc[_bounded] and cleared by
     * kai_mailbox_free. Read by kai_link_propagate_terminate when
     * trap_exit=1 to find a delivery target for the Exit string.
     * v1 simplification: nested with_mailbox is not tracked — the
     * inner allocation overwrites and the inner free clears the
     * slot, leaving the outer mailbox unreachable to the trap-exit
     * walker until the inner scope exits. Demos do not nest.
     * Forward-declared as struct KaiMailbox * because the full
     * KaiMailbox typedef sits below KaiFiber in this header. */
    struct KaiMailbox *mailbox;
    /* Tier 2 — intrusive list of fibers monitoring this one. Each
     * Monitor.monitor(target_pid) call from an observer fiber
     * appends a node here on the *target* fiber. At trampoline
     * termination (DONE or CANCELLED) the walker pops every entry
     * and pushes the original target_pid value into the observer's
     * mailbox, leaving the observer's cancel_requested untouched
     * (monitors do not propagate faults — `docs/actors.md` §*Fault
     * propagation*). Owned by the target fiber; nodes are freed in
     * the propagation walk and as a safety net in
     * kai_free_value's KAI_FIBER branch. */
    KaiMonitorNode *monitor_head;
    /* Phase reactor metadata. A parked fiber lives
     * on exactly one reactor list at a time (timer wheel, pid waiter
     * map, or file-pool waiter list), so a single intrusive link slot
     * is sufficient. The companion data members carry the wakeup
     * payload that the parking op needs to read on resume:
     *   reactor_deadline_ns — monotonic deadline for timer-wheel parks.
     *   reactor_wait_pid    — pid the fiber is waiting on (Process.wait).
     *   reactor_wait_status — waitpid status filled by the SIGCHLD drain.
     *   reactor_data        — generic pointer slot used by the file
     *                         thread-pool offload to publish the
     *                         completed `KaiValue *` result before
     *                         waking the parked fiber.
     * The slots are read once on resume; nothing else in the runtime
     * touches them. Zero is a valid "not parked here" sentinel for
     * all four. */
    KaiFiber       *reactor_next;
    uint64_t        reactor_deadline_ns;
    int             reactor_wait_pid;
    int             reactor_wait_status;
    void           *reactor_data;
    /* structured-concurrency scope. `nursery_top` is the
     * innermost open nursery on THIS fiber (a per-fiber stack so a
     * spawned child opening its own nursery does not collide with the
     * parent's; nesting composes Trio-style). `Spawn.spawn` registers
     * the new child on `kai_active_fiber->nursery_top`'s children list
     * via `scope_sibling_next`. `nursery_exit` joins every child on
     * that list before returning, cancelling the rest and re-raising
     * on the first child that terminated CANCELLED. NULL when no
     * nursery is open (bare spawns then have no scope to join). */
    struct KaiNursery *nursery_top;
    KaiFiber          *scope_sibling_next;
};

/* one open structured-concurrency scope. Children spawned
 * while this scope is the active fiber's `nursery_top` are pushed on
 * `children_head` (intrusive via the child's `scope_sibling_next`).
 * `parent` chains to the enclosing nursery so a nested `nursery { }`
 * restores it on exit. The scope holds one extra ref on each child's
 * wrapper (taken at registration, released at join) so a discarded
 * `Fiber[T]` handle cannot free the struct before the scope joins it. */
struct KaiNursery {
    KaiFiber   *children_head;
    KaiNursery *parent;
};

/* m7a #5 + m8.x: kai_main_fiber starts as the OS-thread context,
 * representing the dispatch loop. Its ctx is filled lazily on first
 * yield (getcontext at the moment we suspend the dispatch loop into
 * a fiber). The active-fiber pointer (kai_active_fiber) tracks
 * whoever is currently executing; kai_current_fiber returns it.
 * Spec: docs/fibers-impl.md §*Dispatch loop*. */
static KaiFiber kai_main_fiber = {
    NULL,                /* evidence_top */
    0, 0,                /* cancel_requested, cancel_delivered */
    NULL, NULL,          /* sched_next, parent */
    KAI_FIBER_RUNNING,   /* state — main starts running on the OS thread */
    NULL, NULL,          /* thunk, result */
    {0},                 /* ctx — getcontext fills it on first swap */
    NULL, 0,             /* stack_base, stack_size — main uses the OS stack */
    NULL, NULL,          /* awaiters_head, awaiters_next */
    {0}, 0,              /* cancel_pad, cancel_pad_set — main has no pad */
    0, NULL,             /* trapped, trap_msg — main starts untrapped */
    NULL,                /* linked_head */
    NULL,                /* in_dispatch_node */
    NULL,                /* value — main has no wrapper */
    0,                   /* trap_exit — main starts opted out */
    NULL,                /* mailbox — set by with_mailbox if main uses one */
    NULL,                /* monitor_head — Monitor.monitor(...) appends here */
    NULL, 0, 0, 0, NULL, /* reactor_next, _deadline_ns, _wait_pid, _wait_status, _data */
    NULL, NULL           /* nursery_top, scope_sibling_next */
};

static KaiFiber *kai_active_fiber = &kai_main_fiber;

static KaiFiber *kai_current_fiber(void) {
    return kai_active_fiber;
}

/* A recoverable runtime trap (index out of range, divide by zero,
 * non-exhaustive match). With a fiber pad installed, unwind to it
 * like Cancel — the trampoline reports the fiber TRAPPED and a
 * supervisor contains the fault. With no pad (main_fiber, or before
 * runtime init) terminate the process, preserving the pre-existing
 * top-level behaviour. `msg` must be a static string. */
static void kai_trap_abort(const char *msg) {
    KaiFiber *f = kai_current_fiber();
    if (f && f->cancel_pad_set) {
        f->trapped  = 1;
        f->trap_msg = msg;
        longjmp(f->cancel_pad, 1);
        /* Unreachable. */
    }
    fprintf(stderr, "kai: trap: %s\n", msg ? msg : "runtime trap");
    exit(1);
}

/* ready queue (intrusive singly-linked, head/tail).
 * Fibers go on the queue when spawned (NEW→READY) or unparked
 * (PARKED→READY); off the queue when dispatched (READY→RUNNING).
 * The dispatch loop drains it; deadlock detection panics when the
 * queue is empty *and* parked fibers exist with no wakeup path. */
static KaiFiber *kai_ready_head = NULL;
static KaiFiber *kai_ready_tail = NULL;
static int       kai_parked_count = 0;  /* deadlock detection */

/* single-slot pending-free for fiber structs whose wrappers
 * went to RC=0 while the fiber itself was still the current fiber
 * (the trampoline tail's `kai_decref(self->value)` is the producer).
 * Drained at every entry point that follows a context switch (top of
 * trampoline, post-swapcontext in yield/park) so the freed stack is
 * never the one we are running on. */
static KaiFiber *kai_pending_free = NULL;

/* Forward decl — defined alongside the m8.x fiber stack allocator
 * later in the file, but used here by the free path (munmap needs the
 * stack_size + page_size total). */
static size_t kai_page_size(void);

/* Linux's <sys/mman.h> exposes MAP_ANONYMOUS; older BSD-style headers
 * (and the legacy macOS spelling) use MAP_ANON. Define whichever the
 * platform omits in terms of the other so the fiber stack mmap call
 * compiles on both. */
#if !defined(MAP_ANON) && defined(MAP_ANONYMOUS)
#  define MAP_ANON MAP_ANONYMOUS
#endif

static void kai_drain_pending_free(void) {
    KaiFiber *f = kai_pending_free;
    if (!f) return;
    kai_pending_free = NULL;
    /* thunk / result / linked_head were handled at wrapper-free time;
     * only stack + struct remain. The stack is an mmap region of
     * size stack_size + one guard page; pair the call with munmap
     * (free would corrupt the heap). */
    if (f->stack_base) {
        munmap(f->stack_base, f->stack_size + kai_page_size());
    }
    free(f);
}

/* mailbox runtime. A KaiMailbox is a singly-linked
 * list of heap-allocated KaiValue messages (head = next-to-pop,
 * tail = next-to-enqueue). Send pushes at the tail; receive pops
 * the head. Receive on an empty mailbox parks the caller on
 * recv_waiter (`kai_mailbox_pop`) and yields to the cooperative
 * scheduler; the next push wakes the head waiter (FIFO). All four
 * overflow policies (Unbounded / DropOldest / DropNewest /
 * BlockSender) reach the runtime: DropOldest / DropNewest mutate
 * the buffer in place; BlockSender parks the sender on
 * send_waiter when full and resumes when a receiver pops a slot. */
typedef struct KaiMboxNode KaiMboxNode;
struct KaiMboxNode {
    KaiValue    *msg;
    KaiMboxNode *next;
};

/* mailbox overflow policy codes (matched in
 * stdlib/actor.kai by the MailboxPolicy enum). 0 = Unbounded,
 * 1 = Bounded+DropOldest, 2 = Bounded+DropNewest,
 * 3 = Bounded+BlockSender. All four policies are implemented:
 * `kai_mailbox_alloc_bounded` accepts every code; `kai_mailbox_push`
 * dispatches on the policy and parks the sender on `send_waiter`
 * for BlockSender via the cooperative scheduler. */
#define KAI_OVERFLOW_UNBOUNDED    0
#define KAI_OVERFLOW_DROP_OLDEST  1
#define KAI_OVERFLOW_DROP_NEWEST  2
#define KAI_OVERFLOW_BLOCK_SENDER 3

typedef struct KaiMailbox KaiMailbox;
struct KaiMailbox {
    KaiMboxNode *head;
    KaiMboxNode *tail;
    int          len;
    int          cap;       /* 0 = unbounded; >0 = bounded */
    int          overflow;  /* KAI_OVERFLOW_* code */
    /* Phase 4 — blocking primitives. Waiter queues for fibers
     * parked on empty receive (head==NULL) or on full BlockSender
     * push (len>=cap). Linked through each fiber's awaiters_next
     * field — a fiber is in exactly one waiter chain at a time
     * (await chain, receiver chain, or sender chain), so the
     * single field is sufficient. */
    KaiFiber    *recv_waiter_head;
    KaiFiber    *recv_waiter_tail;
    KaiFiber    *send_waiter_head;
    KaiFiber    *send_waiter_tail;
    /* Phase 5 — owner fiber for the Link/Monitor runtime.
     * Set to kai_current_fiber() at allocation. Link.link(pid)
     * resolves pid->mb->owner_fiber to find the target fiber to
     * link to. v1 maps each mailbox to exactly one owning fiber
     * (the one that called mailbox_alloc); spawn_actor (when it
     * lands in m8.x #6) will set owner_fiber to the spawned
     * fiber instead. */
    KaiFiber    *owner_fiber;
};

/* Phase 5 — intrusive linked-peer chain on KaiFiber. A bidirectional
 * link between two fibers consists of one KaiLinkNode in each
 * fiber's linked_head chain pointing at the other peer. On fiber
 * termination (DONE or CANCELLED in the trampoline), the chain is
 * walked and each peer's cancel_requested flag is set. The doc
 * spec distinguishes Normal vs Crashed termination for link
 * propagation; v1 propagates on both DONE and CANCELLED (BEAM
 * trap-exit semantics is queued for post-MVP).
 *
 * The forward typedef is at the KaiFiber declaration above so
 * KaiFiber can hold a `KaiLinkNode *linked_head`. */
struct KaiLinkNode {
    KaiFiber    *peer;
    KaiLinkNode *next;
};

/* Tier 2 Monitor — intrusive node sitting on the *target* fiber's
 * monitor_head chain. observer = the fiber that called
 * Monitor.monitor(target_pid); target_pid = the same KaiValue *
 * the user passed to monitor(...) (the runtime owns one ref via
 * kai_incref so the value survives until the target terminates).
 * On termination, the propagate walker pushes target_pid into
 * observer->mailbox and frees the node.
 *
 * The forward typedef is at the KaiFiber declaration above so
 * KaiFiber can hold a `KaiMonitorNode *monitor_head`. */
struct KaiMonitorNode {
    KaiFiber       *observer;
    KaiValue       *target_pid;
    KaiMonitorNode *next;
};

/* Phase 4 forward decls: mailbox push/pop park/wake the calling
 * fiber via the scheduler primitives, which are defined further
 * down (after the handler-stack runtime). The decls here let the
 * mailbox ops compile in their natural file location. */
static void kai_sched_park(void);
static void kai_sched_unpark(KaiFiber *target);
/* park sites in the reactor call this after wake to
 * observe a sibling-triggered cancel before retrying their syscall.
 * Body lives near the op-call lookup prologue at line 8868+. */
static void kai_check_cancel_yield_point(void);
/* Dispatch a pending cancellation through the innermost user `with
 * Cancel` handler on this fiber. Does not return when one is in scope;
 * returns 0 when there is none. Body sits beside the yield-point hook. */
static int kai_cancel_dispatch_user_handler(void);

/* Phase reactor forward decls. The default Clock /
 * File / Process handlers live above the reactor implementation
 * but call into it through the small API below to park their
 * fibers. Bodies sit alongside the scheduler primitives a few
 * thousand lines further down. */
typedef struct KaiFilepoolItem KaiFilepoolItem;
static void     kai_reactor_init(void);
static void     kai_reactor_park_timer(KaiFiber *f, uint64_t deadline_ns);
static void     kai_reactor_park_pid(KaiFiber *f, int pid);
static KaiValue *kai_reactor_run_in_pool(KaiValue *(*work)(void *), void *arg);
static uint64_t kai_reactor_now_ns(void);
/* Timeout-receive dual-park: arm a deadline alongside the mailbox park
 * and disarm it if a message wins. Bodies sit with the timer wheel. */
static void     kai_reactor_timer_insert(KaiFiber *f);
static int      kai_reactor_timer_remove(KaiFiber *f);

/* Phase reactor forward decls. The default Stdin
 * handlers live ~1700 lines above the reactor implementation. They
 * call into the small park-stdin helper which encapsulates the
 * single-fiber slot, the parked-count bump, and the kai_sched_park
 * yield. The nonblock-once helper is also forward-declared. */
static int       kai_reactor_park_stdin(KaiFiber *f);
static void      kai_reactor_stdin_set_nonblocking(void);

/* Phase reactor forward decls. The six NetTcp
 * default handlers live ~1000 lines above the reactor; they call
 * these helpers to park on read/write readiness of a socket fd.
 * A fiber sits on at most one socket-direction list at a time
 * (a single op is either reading or writing, never both), so the
 * existing `reactor_next` intrusive slot is sufficient. The fd is
 * stashed in `reactor_wait_pid` (the slot is otherwise unused while
 * a fiber is parked on a socket — pids and sockets are mutually
 * exclusive park reasons). */
static void      kai_reactor_park_socket_read(KaiFiber *f, int fd);
static void      kai_reactor_park_socket_write(KaiFiber *f, int fd);
/* Read-readiness park with a deadline: parks on the read-waiter list
 * carrying `deadline_ns` in the fiber's own slot (single-list dual-park,
 * no second intrusive link). Returns 1 if readiness woke us, 0 if the
 * deadline fired first. */
static int       kai_reactor_park_socket_read_timeout(KaiFiber *f, int fd, uint64_t deadline_ns);
static void      kai_socket_set_nonblock(int fd);

/* Phase R4: park `f` on the singleton signal waiter
 * slot and yield. Returns 0 on success, -1 if a second fiber is
 * already parked (concurrent `Signal.await()` is undefined — v1
 * panics at the call site with a clear diagnostic, mirroring the
 * R3 stdin-multiplex contract). The signo arrives on resume via
 * `f->reactor_wait_status`. */
static int       kai_reactor_park_signal(KaiFiber *f);

/* Phase R4: async-signal-safe handler installed for
 * every subscribed signal. Forward-declared because it is used by
 * `kai_default_signal_on` (~line 6300) but its body lives down in
 * the reactor block (~line 7030, alongside kai_reactor_sigchld_handler). */
static void      kai_reactor_signal_handler(int sig);

/* Phase 4 helper: link a fiber into a waiter chain at the tail. */
static void kai_mailbox_waiter_enqueue(KaiFiber **head, KaiFiber **tail, KaiFiber *f) {
    f->awaiters_next = NULL;
    if (*tail) {
        (*tail)->awaiters_next = f;
    } else {
        *head = f;
    }
    *tail = f;
}

/* Phase 4 helper: pop the head waiter from a chain (FIFO wakeup). */
static KaiFiber *kai_mailbox_waiter_dequeue(KaiFiber **head, KaiFiber **tail) {
    KaiFiber *f = *head;
    if (!f) return NULL;
    *head = f->awaiters_next;
    if (!*head) *tail = NULL;
    f->awaiters_next = NULL;
    return f;
}

static void kai_mailbox_push(KaiMailbox *mb, KaiValue *msg) {
    /* + Phase 4: enforce policy on full. */
    if (mb->cap > 0 && mb->len >= mb->cap) {
        if (mb->overflow == KAI_OVERFLOW_DROP_NEWEST) {
            kai_decref(msg);
            return;
        } else if (mb->overflow == KAI_OVERFLOW_DROP_OLDEST) {
            /* Pop and discard the head; fall through to enqueue. */
            KaiMboxNode *old = mb->head;
            mb->head = old->next;
            if (!mb->head) { mb->tail = NULL; }
            kai_decref(old->msg);
            free(old);
            mb->len--;
        } else if (mb->overflow == KAI_OVERFLOW_BLOCK_SENDER) {
            /* Park sender until a receiver pops a slot. The cooperative
             * scheduler guarantees forward progress: the receiver that
             * eventually pops will wake one parked sender (FIFO). The
             * loop re-checks because between unpark and resume another
             * sender could have refilled the slot. */
            while (mb->len >= mb->cap) {
                kai_mailbox_waiter_enqueue(&mb->send_waiter_head,
                                            &mb->send_waiter_tail,
                                            kai_current_fiber());
                kai_sched_park();
            }
        }
    }
    KaiMboxNode *node = (KaiMboxNode *) calloc(1, sizeof(KaiMboxNode));
    if (!node) { fprintf(stderr, "kai: out of memory\n"); exit(1); }
    node->msg  = msg;
    node->next = NULL;
    if (mb->tail) { mb->tail->next = node; }
    else          { mb->head       = node; }
    mb->tail = node;
    mb->len++;
    /* Phase 4: wake one parked receiver if any. */
    KaiFiber *waiter = kai_mailbox_waiter_dequeue(&mb->recv_waiter_head,
                                                    &mb->recv_waiter_tail);
    if (waiter) kai_sched_unpark(waiter);
}

/* recycle-this-cell tail shared by kai_free_value's
 * non-cons cases and kai_free_cons_spine's per-cell reclaim. (stage0
 * has no FAM variant block pool, so the recycle is the uniform
 * cell-pool-or-free.) Reads `_kc->tag` before the poison stamp. */
#define KAI_RECYCLE_CELL(cell) do {                                          \
    KaiValue *_kc = (cell);                                                  \
    KAI_RC_RECYCLE_TRACE(_kc);                                               \
    KAI_RC_RECYCLE_POOL(_kc);                                                \
    kai_rc_free_total++;                                                     \
    kai_rc_live_now--;                                                       \
} while (0)

#ifdef KAI_TRACE_RC
#define KAI_RC_RECYCLE_TRACE(_kc) do {                                       \
    int32_t freed_tag = (_kc)->tag;                                          \
    if (freed_tag >= 0 && freed_tag < KAI_RC_TAGS) kai_rc_free_by_tag[freed_tag]++;   \
    kai_rc_site_record_free((_kc)->alloc_site);                              \
    kai_rc_history_log((_kc), /* op=free */ 3, freed_tag);                   \
    KAI_RC_RECYCLE_LEAKSITE(_kc, freed_tag);                                 \
    { uint64_t *p64 = (uint64_t *) (_kc);                                    \
      size_t nq = sizeof(KaiValue) / sizeof(uint64_t);                       \
      for (size_t i = 0; i < nq; i++) p64[i] = KAI_RC_SENTINEL_U64; }        \
} while (0)
#ifdef KAI_TRACE_RC_LEAKSITE
#define KAI_RC_RECYCLE_LEAKSITE(_kc, ft) kai_leaksite_record_free((_kc)->scope_fn, (ft))
#else
#define KAI_RC_RECYCLE_LEAKSITE(_kc, ft) ((void) 0)
#endif
#else
#define KAI_RC_RECYCLE_TRACE(_kc) ((void) 0)
#endif

#ifdef KAI_CELL_POOL_ACTIVE
#define KAI_RC_RECYCLE_POOL(_kc) do {                                        \
    if (kai_cell_pool_n < KAI_CELL_POOL_CAP) {                              \
        kai_cell_pool[kai_cell_pool_n++] = (_kc);                            \
    } else {                                                                 \
        free(_kc);                                                           \
    }                                                                        \
} while (0)
#else
#define KAI_RC_RECYCLE_POOL(_kc) free(_kc)
#endif

/* iterative unique-cons-spine free; O(1) stack for a long
 * list (the recursive `kai_decref(tail)` overflowed a 64 KiB fiber stack
 * once filter/map stopped leaking the spine). Precondition: `v` is a
 * KAI_CONS cell whose rc just hit 0. Heads and shared/non-cons tails go
 * through `kai_decref` (counters + cascade intact); the unique spine is
 * consumed by the loop, each cell reclaimed via KAI_RECYCLE_CELL. */
static void kai_free_cons_spine(KaiValue *v) {
    for (;;) {
        KaiValue *head = v->as.cons.head;
        KaiValue *tail = v->as.cons.tail;   /* capture BEFORE recycle poisons v */
        kai_decref(head);
        KAI_RECYCLE_CELL(v);
        /* stage0 does not tag immediates, so no kai_is_value guard; a
         * null / saturated-singleton / non-cons / shared tail hands off
         * to kai_decref. */
        if (!tail ||
            tail->rc == INT32_MAX ||
            tail->tag != (int32_t) KAI_CONS ||
            tail->rc != 1) {
            kai_decref(tail);
            return;
        }
        kai_rc_decref_total++;
#ifdef KAI_TRACE_RC
        kai_rc_history_log(tail, /* op=decref */ 2, tail->tag);
#endif
        tail->rc = 0;
        v = tail;
    }
}

/* Iterative unique-variant tree free — the tree analogue of
 * kai_free_cons_spine. Entered from kai_free_value's KAI_VARIANT case
 * only once a unique (rc==1) variant child (`first`) is found: `v` has
 * rc 0, its name-free already recorded, and its slots below `next_slot`
 * already released. A unique variant child transfers ownership to the
 * walk (rc set to 0, no decref — that per-node decrement is the traffic
 * this path deletes) through a worklist bounded by tree depth; shared,
 * saturated, primitive, and non-variant slots cascade through
 * kai_decref, and a full worklist falls back to kai_decref's recursive
 * path. Out of line on purpose: the worklist frame (and its stack
 * guard) must not tax the common shared-children free. Slots are inline
 * (overlap the union) — each block frees whole via KAI_RECYCLE_CELL,
 * exactly once per cell. */
#define KAI_VARIANT_SPINE_CAP 128
static KAI_RC_NOINLINE void kai_free_variant_spine(KaiValue *v, int next_slot,
                                                   KaiValue *first) {
    KaiValue *pending[KAI_VARIANT_SPINE_CAP];
    int n_pending = 0;
    first->rc = 0;
    pending[n_pending++] = first;
    for (;;) {
        uint32_t mask = kai_slot_mask_of(v->variant_tag);
        int n_args = v->var_n_args;
        for (int i = next_slot; i < n_args; ++i) {
            if (mask != 0 && kai_var_slot_kind(mask, i) != KAI_VAR_SLOT_PTR) continue;
            KaiValue *c = kai_var_slots(v)[i].ptr;
            if (!c) continue;
            int32_t rc = c->rc;
            if (rc == INT32_MAX) continue;        /* saturated singleton */
            if (rc == 1) {
                if (c->tag == (int32_t) KAI_VARIANT &&
                    n_pending < KAI_VARIANT_SPINE_CAP) {
                    c->rc = 0;
                    pending[n_pending++] = c;
                    continue;
                }
                kai_decref(c);                    /* unique non-variant: own free path */
                continue;
            }
            /* Shared: kai_decref's rc>1 arm unfolded — one rc load, no
             * re-checks. Must stay behaviourally identical to kai_decref. */
            kai_rc_decref_total++;
#ifdef KAI_TRACE_RC
            kai_rc_history_log(c, /* op=decref */ 2, c->tag);
#endif
            c->rc = rc - 1;
        }
        KAI_RECYCLE_CELL(v);
        if (n_pending == 0) return;
        v = pending[--n_pending];
        next_slot = 0;
        KAI_VAR_NAME_FREE(kai_variant_name_of(v->variant_tag));
    }
}

static void kai_free_value(KaiValue *v) {
    KAI_PROF_ENTER();
    switch ((KaiTag) v->tag) {
        case KAI_STR:
            free(v->as.s.bytes);
            break;
        case KAI_CONS:
            /* iterative spine free (reclaims v + the unique
             * tail spine, then returns; must NOT fall to the post-switch
             * tail, which would double-free v). */
            kai_free_cons_spine(v);
            KAI_PROF_EXIT(free);
            return;
        case KAI_RECORD:
            for (int i = 0; i < v->as.rec.n_fields; ++i) kai_decref(v->as.rec.fields[i]);
            free(v->as.rec.fields);
            free((void *) v->as.rec.names);
            break;
        case KAI_VARIANT: {
            /* Only pointer slots carry RC (mask kind PTR; mask==0 means
             * all-PTR). A unique variant child hands the whole subtree
             * to the iterative walk, which recycles v and returns —
             * must NOT fall to the post-switch tail (that would
             * double-free v). Shared children take kai_decref's rc>1
             * arm unfolded: one rc load, no re-checks. Slots are INLINE
             * (overlap the union) — freed with the block. */
            KAI_VAR_NAME_FREE(kai_variant_name_of(v->variant_tag));
            uint32_t fmask = kai_slot_mask_of(v->variant_tag);
            int fn_args = v->var_n_args;
            for (int i = 0; i < fn_args; ++i) {
                if (fmask != 0 && kai_var_slot_kind(fmask, i) != KAI_VAR_SLOT_PTR) continue;
                KaiValue *c = kai_var_slots(v)[i].ptr;
                if (!c) continue;
                int32_t crc = c->rc;
                if (crc == INT32_MAX) continue;
                if (crc == 1) {
                    if (c->tag == (int32_t) KAI_VARIANT) {
                        kai_free_variant_spine(v, i + 1, c);
                        KAI_PROF_EXIT(free);
                        return;
                    }
                    kai_decref(c);
                    continue;
                }
                kai_rc_decref_total++;
#ifdef KAI_TRACE_RC
                kai_rc_history_log(c, /* op=decref */ 2, c->tag);
#endif
                c->rc = crc - 1;
            }
        }
            break;
        case KAI_CLOSURE:
            for (int i = 0; i < v->as.clo.n_captures; ++i) kai_decref(v->as.clo.captures[i]);
            free(v->as.clo.captures);
            break;
        case KAI_ARRAY:
            for (int64_t i = 0; i < v->as.arr.len; ++i) kai_decref(v->as.arr.items[i]);
            free(v->as.arr.items);
            break;
        case KAI_VEC: {
            /* Only boxed elements carry RC; raw / inline-record elements
             * are plain bytes freed with the block. The meta prefix and
             * the elements are ONE allocation (see kai_vec_meta). */
            if (v->as.vec.view_of) {
                /* A view owns nothing but its ref on the owner. */
                kai_decref(v->as.vec.view_of);
                break;
            }
            if (kai_vec_meta(v)->ekind == KAI_VEC_EK_BOXED) {
                KaiValue **items = (KaiValue **) kai_vec_elems(v);
                for (int64_t i = 0; i < v->as.vec.len; ++i) kai_decref(items[i]);
            }
            free(v->as.vec.data);
            break;
        }
        case KAI_REF:
            /* A Ref owns one strong reference to its cell. */
            kai_decref(v->as.ref.cell);
            break;
        case KAI_FIBER:
            if (v->as.fib) {
                kai_decref(v->as.fib->thunk);
                kai_decref(v->as.fib->result);
                /* Phase 5: free any remaining link nodes. Normally
                 * the trampoline's kai_link_propagate_terminate
                 * empties this chain; the safety net here covers
                 * fibers that died without going through the
                 * trampoline (or through this path before the
                 * trampoline ran). */
                {
                    KaiLinkNode *ln = v->as.fib->linked_head;
                    while (ln) {
                        KaiLinkNode *next = ln->next;
                        free(ln);
                        ln = next;
                    }
                    v->as.fib->linked_head = NULL;
                }
                /* Tier 2 Monitor — same safety net as the link chain.
                 * Each entry holds an owning ref on its target_pid via
                 * kai_monitor_add; we release that ref before freeing
                 * the node so values referenced only by the monitor
                 * chain can be reclaimed. */
                {
                    KaiMonitorNode *mn = v->as.fib->monitor_head;
                    while (mn) {
                        KaiMonitorNode *next = mn->next;
                        if (mn->target_pid) kai_decref(mn->target_pid);
                        free(mn);
                        mn = next;
                    }
                    v->as.fib->monitor_head = NULL;
                }
                /* when the trampoline drops the scheduler's
                 * ref on its own wrapper at DONE/CANCELLED, the wrapper
                 * may go to RC=0 here while we are still running on
                 * the fiber's private stack. Freeing the stack now
                 * would yank the ground out from under the trampoline
                 * tail. Defer the struct + stack free to the next
                 * fiber's drain hook (top of trampoline / post-swap
                 * in yield/park). The single-slot pending pointer is
                 * sufficient because the only producer is the
                 * trampoline tail, and every consumer drains before
                 * any other produce can run. */
                if (v->as.fib == kai_current_fiber()) {
                    v->as.fib->value = NULL;
                    kai_pending_free = v->as.fib;
                } else {
                    /* m8.x: release the private stack. Main fiber has
                     * stack_base == NULL (uses the OS thread stack)
                     * and is statically allocated; spawned fibers own
                     * an mmap region of stack_size + guard page bytes
                     * and must release it via munmap. */
                    if (v->as.fib->stack_base) {
                        munmap(v->as.fib->stack_base,
                               v->as.fib->stack_size + kai_page_size());
                    }
                    free(v->as.fib);
                }
            }
            break;
        case KAI_PID:
            /* The mailbox is owned by the with_mailbox / spawn_actor
             * scope, NOT by the Pid value. Dropping a Pid handle
             * does not free the mailbox. */
            break;
        case KAI_BYTE:
            /* Lane 4: Byte is a 1-byte scalar embedded directly
             * in the KaiValue. No heap payload. The base free(v)
             * below reclaims the whole value. */
            break;
        default: break;
    }
    /* recycle this cell (trace+poison+pool+counters); the
     * same path kai_free_cons_spine uses per spine cell. */
    KAI_RECYCLE_CELL(v);
    KAI_PROF_EXIT(free);
}

static void kai_decref(KaiValue *v) {
    if (!v) return;
    if (v->rc == INT32_MAX) return;   /* m5 #7 — singleton, saturated */
    KAI_PROF_ENTER();
    /* always-compiled counter (see kai_incref). */
    kai_rc_decref_total++;
#ifdef KAI_TRACE_RC
    kai_rc_history_log(v, /* op=decref */ 2, v->tag);
#endif
    if (--v->rc == 0) {
#ifdef KAI_PROFILE_RC
        kai_prof_decref_to_zero_n++;
#endif
        kai_free_value(v);
    }
    KAI_PROF_EXIT(decref);
}

/* m5 #4 — Perceus dup/drop wrappers callable as KaiValue-returning fns.
 *
 * `__perceus_dup` and `__perceus_drop` are AST-level magic names the
 * `perceus_pass` rewrites onto non-last EVar reads (dup) and unused-
 * binding scope ends (drop). The emitter lowers them to these
 * wrappers so the pass operates entirely through the core path
 * without bespoke C generation.
 *
 * `kai_internal_dup` is `kai_incref` with a typed return; the AST
 * rewrite wraps `EVar(x)` as `ECall(EVar("__perceus_dup"), [EVar(x)])`
 * and the emitter sees a normal call.
 *
 * `kai_internal_drop` decrefs and returns `unit`. Drops emit as
 * `SExprStmt(ECall(EVar("__perceus_drop"), [EVar(x)]))` so the unit
 * return goes into the discarded `KaiValue *_` slot of the existing
 * `SExprStmt` lowering. */
static KaiValue *kai_internal_dup(KaiValue *v) { return kai_incref(v); }
static KaiValue *kai_internal_drop(KaiValue *v) { kai_decref(v); return &kai_singleton_unit; }

/* ---------- constructors ---------- */

static KaiValue *kai_unit(void) { return &kai_singleton_unit; }

static KaiValue *kai_bool(int b) {
    return b ? &kai_singleton_true : &kai_singleton_false;
}

/* m5.x flip Phase 4 (small-int + char cache). Same idea as the
 * m5 #7 singleton pool — every cached entry carries
 * `rc = INT32_MAX` so `kai_incref` / `kai_decref` skip them.
 * The flag lazily initializes the table on first call so the
 * constructor stays trivial when the program never reaches one
 * of these constructors (e.g., a fizzbuzz that only allocates
 * strings).
 *
 * Phase 1.A (perceus-int-cache, 2026-05-29): widened the Int range
 * from [-128..127] to [-65536..65535] (131072 entries). Measurement
 * (docs/benchmarks/perceus_promise_2026-05-29.md) showed that once
 * reuse-in-place eliminates cons-cell allocation, the entire residual
 * cost of a hot scalar workload is the `kai_int(...)` box minted for
 * every arithmetic result — and the typical values (loop indices,
 * lengths, tags, modest compute) all fall under 64Ki. Widening the
 * cache makes those values value-immediate-ish (a pinned shared box,
 * never freed, never re-alloc'd) WITHOUT touching the ABI or the
 * emitted text — so selfhost stays byte-identical. This is NOT
 * value-immediate / tagged-pointer scalars: ints outside the range
 * still allocate. It removes the alloc for the measured typical case,
 * nothing more. Tagged pointers + raw-slot extract (Phase 1.B) remain
 * the real follow-up for full scalar Perceus.
 *
 * The ranges:
 *   - Int  [-65536..65535]: covers loop indices, list lengths, AST
 *     tag ints, and most modest arithmetic. ~5 MB static .bss table.
 *   - Char [0..127]: ASCII printable + control. UTF-8 multibyte
 *     codepoints fall through to a fresh alloc.
 * The table is lazily warmed on first in-range `kai_int` (O(size)
 * one-shot, ~131k trivial stores, well under 1 ms — kept lazy so a
 * program that never mints an in-range Int pays nothing). */
#define KAI_INT_CACHE_LO   ((int64_t) -65536)
#define KAI_INT_CACHE_HI   ((int64_t) 65535)
#define KAI_INT_CACHE_SIZE 131072
#define KAI_CHAR_CACHE_HI  ((uint32_t) 127)
#define KAI_CHAR_CACHE_SIZE 128

static KaiValue kai_int_cache[KAI_INT_CACHE_SIZE];
static KaiValue kai_char_cache[KAI_CHAR_CACHE_SIZE];
static int kai_char_cache_init = 0;

/* Per-entry lazy warm for the Int cache (Phase 1.A, 2026-05-29).
 *
 * The widened range (131072 entries x 48 B = 6 MB) makes a one-shot
 * O(size) warm a 6 MB RSS hit on the FIRST in-range int — paid even
 * by a program that only ever mints `0` and `1`. Measured: a hello
 * world jumped 1.5 MB -> 6.8 MB under the eager warm.
 *
 * Instead we initialize each cache slot the first time its exact value
 * is requested. A never-warmed slot is all-zero (.bss), i.e.
 * rc == 0 != INT32_MAX, so the `rc != INT32_MAX` test detects it. This
 * touches only the OS pages (4 KB) backing the int values actually
 * used, so RSS scales with the program's working set of small ints,
 * not with the cache range. The pinned `rc = INT32_MAX` still makes
 * `kai_incref` / `kai_decref` short-circuit, and the returned pointer
 * is stable for the process lifetime (slots are never re-warmed once
 * pinned). One extra branch per in-range `kai_int`, predictably taken
 * after the slot is hot. (CPython's small-int cache warms eagerly; we
 * warm lazily because our range — and entry size — is far larger.) */
static void kai_char_cache_warm(void) {
    for (int k = 0; k < KAI_CHAR_CACHE_SIZE; k++) {
        kai_char_cache[k].rc = INT32_MAX;
        kai_char_cache[k].tag = KAI_CHAR;
        kai_char_cache[k].as.c = (uint32_t) k;
    }
    kai_char_cache_init = 1;
}

static KAI_RC_NOINLINE KaiValue *kai_int(int64_t i) {
    if (i >= KAI_INT_CACHE_LO && i <= KAI_INT_CACHE_HI) {
        KaiValue *slot = &kai_int_cache[i - KAI_INT_CACHE_LO];
        if (slot->rc != INT32_MAX) {       /* cold .bss slot -> warm it */
            slot->rc = INT32_MAX;
            slot->tag = KAI_INT;
            slot->as.i = i;
        }
        return slot;
    }
    KaiValue *v = kai_alloc(KAI_INT);
    v->as.i = i;
    return v;
}

static KAI_RC_NOINLINE KaiValue *kai_real(double r) {
    KaiValue *v = kai_alloc(KAI_REAL);
    v->as.r = r;
    return v;
}

static KAI_RC_NOINLINE KaiValue *kai_byte(uint8_t n) {
    KaiValue *v = kai_alloc(KAI_BYTE);
    v->as.byte_val = n;
    return v;
}

static KAI_RC_NOINLINE KaiValue *kai_char(uint32_t c) {
    if (c <= KAI_CHAR_CACHE_HI) {
        if (!kai_char_cache_init) kai_char_cache_warm();
        return &kai_char_cache[c];
    }
    KaiValue *v = kai_alloc(KAI_CHAR);
    v->as.c = c;
    return v;
}

static KAI_RC_NOINLINE KaiValue *kai_str_from_bytes(const char *bytes, size_t len) {
    KaiValue *v = kai_alloc(KAI_STR);
    v->as.s.len = len;
    v->as.s.bytes = (char *) kai_heap_malloc(len + 1);
    if (len > 0) memcpy(v->as.s.bytes, bytes, len);
    v->as.s.bytes[len] = '\0';
    return v;
}

/* Lane FIX (top-3 leak sites): short-string interning.
 *
 * `core_table()` reallocates ~50 strings per call —
 * every call to `core_find` rebuilds the same `.rodata`-pointed
 * literals. The strings are content-deduped by the C compiler, so
 * repeat `kai_str("print")` calls receive the *same* `cstr` pointer.
 * Interning by pointer-then-content gives an immortal singleton per
 * literal, eliminating the per-call alloc/leak the same way
 * #300 / #304 did for nullary and immortal-payload variants.
 *
 * Two-stage lookup (open-addressed, 1024 buckets):
 *   1. Pointer match — hits 100% of compiler-emitted literal calls
 *      because identical literals share a single .rodata entry.
 *   2. Content match (≤ 64 bytes) — backstop for cstr's that arrive
 *      via stack buffers (`int_to_string`, `kai_cat2(...)`) and
 *      happen to repeat content.
 *
 * Misses (long strings, full table, transient content unique per
 * call) fall through to `kai_str_from_bytes` unchanged.
 *
 * Cached values carry `rc = INT32_MAX` so `kai_incref` / `kai_decref`
 * short-circuit; `kai_free_value` is never reached. */
#define KAI_STR_INTERN_BUCKETS 1024
#define KAI_STR_INTERN_MAXLEN  64
typedef struct {
    const char *cstr;       /* NULL ⇒ empty bucket. Owned via strdup. */
    size_t      len;
    KaiValue   *value;
} KaiStrInternBucket;
static KaiStrInternBucket kai_str_intern_table[KAI_STR_INTERN_BUCKETS];

static inline size_t kai_str_intern_hash(const char *cstr, size_t len) {
    /* FNV-1a, len-bounded. */
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < len; i++) {
        h ^= (uint64_t) (uint8_t) cstr[i];
        h *= 1099511628211ull;
    }
    return (size_t) (h & (KAI_STR_INTERN_BUCKETS - 1));
}

static KAI_RC_NOINLINE KaiValue *kai_str(const char *cstr) {
    size_t len = strlen(cstr);
    if (len > KAI_STR_INTERN_MAXLEN) return kai_str_from_bytes(cstr, len);
    size_t i = kai_str_intern_hash(cstr, len);
    for (size_t probe = 0; probe < KAI_STR_INTERN_BUCKETS; probe++) {
        KaiStrInternBucket *b = &kai_str_intern_table[i];
        if (b->cstr == NULL) {
            /* Insert. Allocate the immortal value + own a copy of cstr
             * (cstr arg may be a stack buffer that gets reused). */
            KaiValue *v = kai_str_from_bytes(cstr, len);
            v->rc = INT32_MAX;
            char *owned = (char *) malloc(len + 1);
            if (owned) {
                memcpy(owned, cstr, len);
                owned[len] = '\0';
                b->cstr = owned;
                b->len = len;
                b->value = v;
            }
            /* Even if strdup failed, the value is still valid (just
             * not cacheable). Subsequent calls re-alloc but stay
             * correct. */
            return v;
        }
        if (b->len == len && (b->cstr == cstr || memcmp(b->cstr, cstr, len) == 0)) {
            return b->value;
        }
        i = (i + 1) & (KAI_STR_INTERN_BUCKETS - 1);
    }
    /* Table full — fall back to non-cached. */
    return kai_str_from_bytes(cstr, len);
}

static KaiValue *kai_nil(void) { return &kai_singleton_nil; }

static KAI_RC_NOINLINE KaiValue *kai_cons(KaiValue *head, KaiValue *tail) {
    KaiValue *v = kai_alloc(KAI_CONS);
    v->as.cons.head = head;
    v->as.cons.tail = tail;
    return v;
}

static KAI_RC_NOINLINE KaiValue *kai_record(int n, KaiValue **fields, const char **names) {
    KaiValue *v = kai_alloc(KAI_RECORD);
    v->as.rec.n_fields = n;
    v->as.rec.fields = (KaiValue **) malloc(n * sizeof(KaiValue *));
    v->as.rec.names  = (const char **) malloc(n * sizeof(const char *));
    v->as.rec.head_type_tag = 0;  /* anonymous; kai_record_h sets it nominally */
    for (int i = 0; i < n; ++i) {
        v->as.rec.fields[i] = fields[i];
        v->as.rec.names[i]  = names[i];
    }
    return v;
}

/* nullary variant singletons.
 *
 * `None` alone accounts for 50.7M allocations / 50.0M leaked in
 * the kaic2 self-compile (63.8% of total live count). Every
 * `kai_variant_u(_, "None", 0, 0, NULL)` call freshly allocs a chunk
 * structurally identical to every other `None` chunk: same tag,
 * same name pointer (string literal in .rodata), no payload. They
 * differ only in identity, which kaikai source code never observes
 * (variants don't have referential equality).
 *
 * The fix is the same trick already used for unit/bool/nil/cached
 * ints/chars: keep one immortal chunk per `(tag, name_ptr)` pair,
 * mark it `rc = INT32_MAX`, and return that pointer on every call.
 * `kai_incref` / `kai_decref` already short-circuit on INT32_MAX
 * so the singleton survives every RC operation unchanged and
 * `kai_free_value` is never reached with a singleton.
 *
 * Storage — open-addressed table keyed on (tag, name_ptr). The
 * name pointer is the address of a string literal in the binary's
 * .rodata segment, so it's stable across calls and unique per
 * distinct constructor. Sized for the nullary constructors of a
 * compiler-sized program (stage 1 declares about 70); a constructor
 * past a full table is allocated afresh on each use.
 */
#define KAI_NULLARY_SINGLETON_BUCKETS 256
typedef struct {
    int32_t       tag;
    const char   *name;     /* NULL ⇒ empty bucket */
    KaiValue     *value;
} KaiNullarySingletonBucket;
static KaiNullarySingletonBucket
    kai_nullary_singletons[KAI_NULLARY_SINGLETON_BUCKETS];

static inline size_t kai_nullary_hash(int32_t tag, const char *name) {
    uintptr_t p = (uintptr_t) name;
    return (size_t) (((p >> 4) ^ (p >> 12) ^ (uintptr_t) tag)
                     & (KAI_NULLARY_SINGLETON_BUCKETS - 1));
}

static KaiValue *kai_nullary_lookup(int32_t tag, const char *name) {
    size_t i = kai_nullary_hash(tag, name);
    for (size_t probe = 0; probe < KAI_NULLARY_SINGLETON_BUCKETS; probe++) {
        KaiNullarySingletonBucket *b = &kai_nullary_singletons[i];
        if (b->name == NULL) return NULL;
        if (b->tag == tag && b->name == name) return b->value;
        i = (i + 1) & (KAI_NULLARY_SINGLETON_BUCKETS - 1);
    }
    return NULL;
}

/* Returns 0 when the table is full: the cell then stays uncached. */
static int kai_nullary_install(int32_t tag, const char *name, KaiValue *v) {
    size_t i = kai_nullary_hash(tag, name);
    for (size_t probe = 0; probe < KAI_NULLARY_SINGLETON_BUCKETS; probe++) {
        KaiNullarySingletonBucket *b = &kai_nullary_singletons[i];
        if (b->name == NULL) {
            b->tag = tag;
            b->name = name;
            b->value = v;
            return 1;
        }
        i = (i + 1) & (KAI_NULLARY_SINGLETON_BUCKETS - 1);
    }
    return 0;
}

/* next-tier — variants whose every arg is itself an
 * immortal singleton (rc==INT32_MAX) are themselves morally
 * immortal: they can never be mutated and have no observable
 * identity. Cache them just like nullary variants. The dominant
 * win is `Some(<immortal>)` and `Ok(<immortal>)`, which the
 * compiler builds by the millions when threading typer/parser
 * results that are themselves nullary variants or cached scalars.
 *
 * Storage — open-addressed table keyed on (tag, name, n, args[0..n]).
 * Capped at n <= 4 to bound the key size. Once the table fills,
 * subsequent lookups walk every bucket without finding the empty
 * sentinel, so installs silently fail and every later invocation
 * falls back to a fresh alloc. The 16384-bucket sizing originally
 * landed for #293 turned out to be ~16x too small for kaic2's
 * self-compile: the typer's `core_table` rebuilds 47 EP variants
 * per call × ~13K calls, and
 * Some/Ok/TyCon-shaped immortal-payload combinations push the
 * working set past 16K well before the core entries land. The
 * larger 262144-bucket sizing absorbs the EP table outright (642K
 * leaks → 45 cached chunks, 99.99% drop) and adds ~16 MB of static
 * .bss to the binary. Collisions still degrade to a fresh non-cached
 * alloc — same behaviour as a full nullary table.
 */
#define KAI_IMMORTAL_VAR_BUCKETS 262144
#define KAI_IMMORTAL_VAR_MAXN 4
typedef struct {
    int32_t       tag;
    int           n;
    const char   *name;     /* NULL ⇒ empty bucket */
    KaiValue     *args[KAI_IMMORTAL_VAR_MAXN];
    KaiValue     *value;
} KaiImmortalVarBucket;
static KaiImmortalVarBucket
    kai_immortal_vars[KAI_IMMORTAL_VAR_BUCKETS];

/* Reusable-tag registry — the immortal-args
 * cache above immortalises any variant whose slots are all immortal,
 * on the #293 premise that such a cell "can never be mutated and has
 * no observable identity". That premise is FALSE for any tag the
 * program rewrites in place via a Perceus reuse-arm: `mirror`/`rotate`
 * over a `Tree` whose leaves are immortal `TLeaf` + interned strings
 * would immortalise every node (rc=INT32_MAX), and `kai_check_unique`
 * then rejects them — reuse-in-place never fires and the structure
 * leaks wholesale.
 *
 * The compiler's Perceus recogniser already knows exactly which tags
 * are reuse targets (it emits `kai_reuse_or_alloc_variant` for them).
 * It stamps that set here at startup via `kai_register_reusable_tags`.
 * `kai_variant_u` consults the set and skips immortalisation for a
 * reusable tag, leaving its cells with a real refcount so reuse can
 * fire. Some/Ok/AST-`Expr` (no reuse-arm) keep the #293 win intact;
 * only the tags the program actually mutates leave the cache.
 *
 * Storage — a bitset indexed by tag. Tags are dense small ints
 * assigned by the emitter; 1<<16 covers every realistic program with
 * a single 8 KiB static array. Out-of-range tags (defensive) are
 * treated as non-reusable, i.e. cacheable as before. */
#define KAI_REUSABLE_TAG_MAX 65536
static unsigned char kai_reusable_tag_bits[KAI_REUSABLE_TAG_MAX / 8];

static inline int kai_tag_is_reusable(int32_t tag) {
    if (tag < 0 || tag >= KAI_REUSABLE_TAG_MAX) return 0;
    return (kai_reusable_tag_bits[tag >> 3] >> (tag & 7)) & 1;
}

/* single variant constructor.
 *
 * `kai_variant_u` is the only entry point for KAI_VARIANT construction.
 * Replaces the older `kai_variant` / `kai_variant_u` pair that diverged
 * during Phase 2 #440: the typed path took the slot-mask shape but
 * skipped the nullary / immortal caches, while the legacy boxed path
 * kept the caches but assumed mask==0. Now a single function carries
 * both: the cache fast paths fire when `mask == 0` (all slots are
 * boxed `.ptr` values), and the typed path falls through when any
 * primitive slot is present.
 *
 * Slot semantics: `slots[i].ptr` transfers ownership for pointer slots
 * exactly like the legacy `KaiValue **args` shape; `slots[i].i64` /
 * `slots[i].r` carry the raw unboxed payload for typed slots and have
 * no ref-count discipline. The mask bit `1 << i` selects pointer (bit
 * clear) vs primitive (bit set); convention matches stage 2's
 * `variant_slot_mask` emitter. */

static int kai_slots_all_immortal_ptr(int n, KaiVarSlot *slots) {
    if (n <= 0 || n > KAI_IMMORTAL_VAR_MAXN) return 0;
    for (int i = 0; i < n; i++) {
        if (slots[i].ptr == NULL || slots[i].ptr->rc != INT32_MAX) return 0;
    }
    return 1;
}

static inline size_t kai_immortal_slot_hash(int32_t tag, const char *name,
                                            int n, KaiVarSlot *slots) {
    uintptr_t h = (uintptr_t) name;
    h = (h * 1315423911u) ^ ((uintptr_t) tag);
    h = (h * 1315423911u) ^ (uintptr_t) n;
    for (int i = 0; i < n; i++) {
        h = (h * 1315423911u) ^ (uintptr_t) slots[i].ptr;
    }
    h ^= h >> 13;
    return (size_t) (h & (KAI_IMMORTAL_VAR_BUCKETS - 1));
}

static int kai_immortal_slot_match(KaiImmortalVarBucket *b, int32_t tag,
                                   const char *name, int n, KaiVarSlot *slots) {
    if (b->name != name || b->tag != tag || b->n != n) return 0;
    for (int i = 0; i < n; i++) {
        if (b->args[i] != slots[i].ptr) return 0;
    }
    return 1;
}

static KaiValue *kai_immortal_slot_lookup(int32_t tag, const char *name,
                                          int n, KaiVarSlot *slots) {
    size_t i = kai_immortal_slot_hash(tag, name, n, slots);
    for (size_t probe = 0; probe < KAI_IMMORTAL_VAR_BUCKETS; probe++) {
        KaiImmortalVarBucket *b = &kai_immortal_vars[i];
        if (b->name == NULL) return NULL;
        if (kai_immortal_slot_match(b, tag, name, n, slots)) return b->value;
        i = (i + 1) & (KAI_IMMORTAL_VAR_BUCKETS - 1);
    }
    return NULL;
}

static void kai_immortal_slot_install(int32_t tag, const char *name, int n,
                                      KaiVarSlot *slots, KaiValue *v) {
    size_t i = kai_immortal_slot_hash(tag, name, n, slots);
    for (size_t probe = 0; probe < KAI_IMMORTAL_VAR_BUCKETS; probe++) {
        KaiImmortalVarBucket *b = &kai_immortal_vars[i];
        if (b->name == NULL) {
            b->tag = tag;
            b->name = name;
            b->n = n;
            for (int j = 0; j < n; j++) b->args[j] = slots[j].ptr;
            b->value = v;
            return;
        }
        i = (i + 1) & (KAI_IMMORTAL_VAR_BUCKETS - 1);
    }
    /* Table full — fall back to non-cached behaviour. */
}

static KAI_RC_NOINLINE KaiValue *kai_variant_u(int32_t tag, const char *name,
                                               int n, uint32_t mask,
                                               KaiVarSlot *slots) {
    KAI_VAR_NAME_ALLOC(name);
    /* Register tag→name and tag→mask up front so ALL paths (nullary,
     * immortal, cold) populate the tables — stage0's match uses
     * strcmp(kai_variant_name_of(tag), ...) and a missing name makes
     * every arm miss → "non-exhaustive match". */
    kai_varname_register(tag, name);
    kai_slotmask_register(tag, mask);

    /* Nullary fast path — shares the singleton cache with all other
     * `Name`-tag nullaries. Mask is irrelevant when n == 0. */
    if (n == 0 && name != NULL) {
        KaiValue *cached = kai_nullary_lookup(tag, name);
        if (cached) return cached;
        KAI_VAR_NAME_REAL_ALLOC(name);
        KaiValue *v = kai_alloc(KAI_VARIANT);
        v->variant_tag = tag;
        v->var_n_args = 0;
        kai_slotmask_register(v->variant_tag, 0);
        if (kai_nullary_install(tag, name, v)) v->rc = INT32_MAX;
        return v;
    }

    /* Immortal-args fast path — only when every slot is a boxed pointer
     * (mask == 0) and every pointer is itself immortal. Cells with
     * primitive slots are not cached: their identity is the bit
     * pattern, which the existing cache shape does not key on.
     *
     * layer 3 — a tag the program rewrites in place (reuse
     * target) is excluded: immortalising it would saturate its rc and
     * permanently block `kai_check_unique`, killing reuse-in-place on
     * every cell of that type. The reusable-tag bitset is stamped at
     * startup by the compiler's Perceus recogniser. */
    if (mask == 0 && name != NULL && !kai_tag_is_reusable(tag) &&
        kai_slots_all_immortal_ptr(n, slots)) {
        KaiValue *cached = kai_immortal_slot_lookup(tag, name, n, slots);
        if (cached) return cached;
        KAI_VAR_NAME_REAL_ALLOC(name);
        KaiValue *v = kai_alloc_var(n);
        v->variant_tag = tag;
        v->var_n_args = n;
        kai_slotmask_register(v->variant_tag, 0);

        for (int i = 0; i < n; ++i) kai_var_slots(v)[i] = slots[i];
        v->rc = INT32_MAX;
        kai_immortal_slot_install(tag, name, n, slots, v);
        return v;
    }

    /* Cold path — fresh alloc, no caching. */
    KAI_VAR_NAME_REAL_ALLOC(name);
    KaiValue *v = kai_alloc_var(n);
    v->variant_tag = tag;
    v->var_n_args = n;
    kai_slotmask_register(v->variant_tag, mask);
    if (n > 0) {
        for (int i = 0; i < n; ++i) kai_var_slots(v)[i] = slots[i];
    } else {
    }
    return v;
}

/* borrow a slot as a boxed `KaiValue *`. Used by
 * match-arm extraction, by the generic walkers (eq, to_string) and by
 * any other code path that needs the boxed view. For pointer slots
 * this returns the boxed child directly (still owned by the cell).
 * For primitive slots this allocates a fresh boxed temporary that the
 * caller owns and must release. Hot path: pointer slots are the
 * majority by far in legacy code; the branch predictor sees one
 * direction. */
static inline KaiValue *kai_variant_slot_box(KaiValue *v, int i) {
    uint32_t k = kai_var_slot_kind(kai_slot_mask_of(v->variant_tag), i);
    if (k == KAI_VAR_SLOT_PTR)  return kai_var_slots(v)[i].ptr;
    if (k == KAI_VAR_SLOT_INT)  return kai_int(kai_var_slots(v)[i].i64);
    if (k == KAI_VAR_SLOT_REAL) return kai_real(kai_var_slots(v)[i].r);
    return kai_var_slots(v)[i].ptr;
}

/* ---------- reuse tokens ---------- */

/* Reuse token (Koka kk_datatype_ptr_reuse). The caller has already proven
 * `v` unique with kai_check_unique. This
 * does NOT decref the donor's children: the emitter MOVES them into
 * the new node (the unique branch) or dups+decrefs explicitly (the shared
 * branch), exactly as rbtree__koka.c:268-285. Returning the raw cell lets
 * kai_variant_at overwrite it in place. */
typedef KaiValue *KaiReuse;
#define kai_reuse_null NULL

/* Allocate an array of `len` slots, each initialised to `init`
   (incref'd once per slot). Caller owns the returned array. */
static KAI_RC_NOINLINE KaiValue *kai_array_make(int64_t len, KaiValue *init) {
    if (len < 0) { fprintf(stderr, "kai: array_make: negative length\n"); exit(1); }
    KaiValue *v = kai_alloc(KAI_ARRAY);
    v->as.arr.len = len;
    v->as.arr.cap = len > 0 ? len : 1;
    v->as.arr.items = (KaiValue **) kai_heap_malloc((size_t) v->as.arr.cap * sizeof(KaiValue *));
    for (int64_t i = 0; i < len; ++i) v->as.arr.items[i] = kai_incref(init);
    return v;
}

/* Grow `a` to length `new_len`, initialising new slots with `init`.
   Mutates in place, returns the same value (incref'd for the caller
   so the result can be bound just like kai_array_make). If new_len
   <= current len this is a no-op beyond the incref. */
static KaiValue *kai_array_grow_impl(KaiValue *a, int64_t new_len, KaiValue *init) {
    if (!a || a->tag != KAI_ARRAY) {
        fprintf(stderr, "kai: array_grow: not an array\n"); exit(1);
    }
    if (new_len > a->as.arr.cap) {
        int64_t nc = a->as.arr.cap * 2;
        if (nc < new_len) nc = new_len;
        a->as.arr.items = (KaiValue **) kai_heap_realloc(a->as.arr.items,
            (size_t) a->as.arr.cap * sizeof(KaiValue *), (size_t) nc * sizeof(KaiValue *));
        a->as.arr.cap = nc;
    }
    for (int64_t i = a->as.arr.len; i < new_len; ++i) a->as.arr.items[i] = kai_incref(init);
    if (new_len > a->as.arr.len) a->as.arr.len = new_len;
    return kai_incref(a);
}

/* O(1) read. Callers own the returned reference. */
static KaiValue *kai_array_get_impl(KaiValue *a, int64_t i) {
    if (!a || a->tag != KAI_ARRAY) {
        fprintf(stderr, "kai: array_get: not an array\n"); exit(1);
    }
    if (i < 0 || i >= a->as.arr.len) {
        static char buf[96];
        snprintf(buf, sizeof(buf), "index %lld out of range (len=%lld)",
                 (long long) i, (long long) a->as.arr.len);
        kai_trap_abort(buf);
    }
    return kai_incref(a->as.arr.items[i]);
}

/* O(1) write. Takes ownership of `v`, decref's the previous slot.
   Returns the same array (incref'd) so callers can thread it. */
static KaiValue *kai_array_set_impl(KaiValue *a, int64_t i, KaiValue *v) {
    if (!a || a->tag != KAI_ARRAY) {
        fprintf(stderr, "kai: array_set: not an array\n"); exit(1);
    }
    if (i < 0 || i >= a->as.arr.len) {
        static char buf[96];
        snprintf(buf, sizeof(buf), "index %lld out of range (len=%lld)",
                 (long long) i, (long long) a->as.arr.len);
        kai_trap_abort(buf);
    }
    kai_decref(a->as.arr.items[i]);
    a->as.arr.items[i] = v;
    return kai_incref(a);
}

/* ---------- Vec[T] — pure value vector (flat buffer, CoW) ----------
 *
 * One contiguous growable buffer with a single RC header (the KaiValue
 * node). The pure API never exposes mutation: writes go through the
 * same rc == 1 uniqueness check as Perceus reuse-in-place — a unique
 * buffer is rewritten in place (no witness can observe it), a shared
 * one is copied first. Element storage is unboxed whenever the element
 * shape allows: raw 8-byte scalars, or all-scalar records inlined at
 * n_fields * 8 bytes per element with no per-element header. */

/* ---------- Vec slices: O(1) views over the shared buffer ----------
 *
 * A slice never copies elements: a fresh KAI_VEC node whose `view_of`
 * holds one strong ref on the owner and whose `data` points at the
 * first sliced element inside the owner's block. Consuming a UNIQUE
 * view retargets it in place (no allocation); an empty slice releases
 * the source entirely. */

/* Structural equality — Vec is a value, unlike identity-compared
 * Array. Raw scalars compare by payload (Reals via `==`, preserving
 * NaN/-0.0 semantics); boxed elements recurse through kai_op_eq. */
static int kai_op_eq(KaiValue *a, KaiValue *b);
static int kai_vec_eq(KaiValue *a, KaiValue *b) {
    int64_t len = a->as.vec.len;
    if (len != b->as.vec.len) return 0;
    if (len == 0) return 1;
    KaiVecMeta *ma = kai_vec_meta(a);
    KaiVecMeta *mb = kai_vec_meta(b);
    if (ma->ekind != mb->ekind) return 0;   /* unreachable for one static type */
    const char *pa = kai_vec_elems(a);
    const char *pb = kai_vec_elems(b);
    if (ma->ekind == KAI_VEC_EK_BOXED) {
        for (int64_t i = 0; i < len; ++i) {
            KaiValue *xa, *xb;
            memcpy(&xa, pa + (size_t) i * sizeof(KaiValue *), sizeof(KaiValue *));
            memcpy(&xb, pb + (size_t) i * sizeof(KaiValue *), sizeof(KaiValue *));
            if (!kai_op_eq(xa, xb)) return 0;
        }
        return 1;
    }
    /* RAW / REC: word-compare, except Real columns via double ==. */
    int64_t words = (ma->stride / 8) * len;
    int has_real = (ma->ekind == KAI_VEC_EK_RAW && ma->elem_tag == KAI_REAL);
    if (ma->ekind == KAI_VEC_EK_REC) {
        for (int i = 0; i < ma->n_fields; ++i)
            if (ma->field_tags[i] == KAI_REAL) has_real = 1;
    }
    if (!has_real) return memcmp(pa, pb, (size_t) words * 8) == 0;
    for (int64_t w = 0; w < words; ++w) {
        int fld = (int) (w % (ma->stride / 8));
        uint8_t t = (ma->ekind == KAI_VEC_EK_RAW) ? (uint8_t) ma->elem_tag
                                                  : ma->field_tags[fld];
        if (t == KAI_REAL) {
            double ra, rb;
            memcpy(&ra, pa + (size_t) w * 8, 8);
            memcpy(&rb, pb + (size_t) w * 8, 8);
            if (!(ra == rb)) return 0;
        } else {
            if (memcmp(pa + (size_t) w * 8, pb + (size_t) w * 8, 8) != 0) return 0;
        }
    }
    return 1;
}

/* m5.x #2: incref each captured value so the closure owns its own
 * reference. Symmetric with `kai_free_value` (KAI_CLOSURE branch),
 * which decrefs every capture on chain-free. Without this incref the
 * closure stores raw aliases of caller-owned bindings; the alias goes
 * dangling as soon as the caller's scope decrefs them — latent under
 * the loose runtime, a use-after-free under linear consumption. */
static KAI_RC_NOINLINE KaiValue *kai_closure(KaiFn fn, int arity, int n_captures, KaiValue **captures) {
    KaiValue *v = kai_alloc(KAI_CLOSURE);
    v->as.clo.fn = fn;
    v->as.clo.arity = arity;
    v->as.clo.n_captures = n_captures;
    if (n_captures > 0) {
        v->as.clo.captures = (KaiValue **) malloc(n_captures * sizeof(KaiValue *));
        for (int i = 0; i < n_captures; ++i) v->as.clo.captures[i] = kai_incref(captures[i]);
    } else {
        v->as.clo.captures = NULL;
    }
    return v;
}

/* Invoke a closure dynamically.
 *
 * kai_apply consumes its closure argument. Pre-fix the
 * helper borrowed `clo`; emitters at every callsite (stage0 emit.c,
 * stage1/stage2 compiler.kai, LLVM kaix_apply) handed it the binding
 * raw and assumed the surrounding scope owned the ref. For let-bound
 * closures invoked exactly once (e.g. `let f = make_adder(n); f(10)`),
 * Perceus picked the `LUAt + count == 1 -> raw transfer` branch and
 * never inserted a drop — so the closure leaked one ref per call. The
 * 27.97% closure leak in kaic2 self-compile was driven by this shape.
 *
 * Post-fix the contract is symmetric with the rest of m5.x: every
 * KaiValue * passed to kai_apply is OWNED by the call. The dispatched
 * fn body cannot read `self` after its own return (it cannot — that
 * pointer is freed before the result hits the caller), and runtime
 * helpers (kai_core_map / _filter / _flat_map / _reduce / _each,
 * kai_fiber_trampoline) now incref the closure ahead of every loop
 * iteration so each kai_apply gets its own ref to consume; their
 * post-loop decref releases the original ref the helper was handed. */
static KaiValue *kai_apply(KaiValue *clo, int argc, KaiValue **argv) {
    if (!clo || clo->tag != KAI_CLOSURE) {
        fprintf(stderr, "kai: attempted to call a non-callable value\n");
        exit(1);
    }
    KaiValue *r = clo->as.clo.fn(clo, argv, argc);
    kai_decref(clo);
    return r;
}

/* ---------- field access helpers ---------- */

static KaiValue *kai_op_field(KaiValue *rec, const char *name) {
    if (!rec || rec->tag != KAI_RECORD) {
        fprintf(stderr, "kai: field access on non-record\n"); exit(1);
    }
    for (int i = 0; i < rec->as.rec.n_fields; ++i) {
        if (strcmp(rec->as.rec.names[i], name) == 0) {
            return kai_incref(rec->as.rec.fields[i]);
        }
    }
    fprintf(stderr, "kai: no such field `%s`\n", name); exit(1);
}

/* m5.x §4b sibling: borrow the field without incref. Used in pat_test
   paths where the caller only reads the field's tag / value to decide
   the arm match — no downstream consumer that would need an owned ref.
   Pre-fix every pat_test of a record-shaped pattern leaked one ref per
   field tested (kai_op_field always increfed; the test result was
   discarded). emit_pat_binds keeps using the incref-ing kai_op_field so
   bindings still own their own refs. */
static KaiValue *kai_op_field_borrow(KaiValue *rec, const char *name) {
    if (!rec || rec->tag != KAI_RECORD) {
        fprintf(stderr, "kai: field access on non-record\n"); exit(1);
    }
    for (int i = 0; i < rec->as.rec.n_fields; ++i) {
        if (strcmp(rec->as.rec.names[i], name) == 0) {
            return rec->as.rec.fields[i];
        }
    }
    fprintf(stderr, "kai: no such field `%s`\n", name); exit(1);
}

/* ---------- equality ---------- */

static int kai_op_eq(KaiValue *a, KaiValue *b) {
    if (a == b) return 1;
    if (!a || !b) return 0;
    if (a->tag != b->tag) return 0;
    switch ((KaiTag) a->tag) {
        case KAI_UNIT: return 1;
        case KAI_BOOL: return a->as.b == b->as.b;
        case KAI_INT:  return a->as.i == b->as.i;
        case KAI_REAL: return a->as.r == b->as.r;
        case KAI_CHAR: return a->as.c == b->as.c;
        case KAI_STR:  return a->as.s.len == b->as.s.len &&
                              memcmp(a->as.s.bytes, b->as.s.bytes, a->as.s.len) == 0;
        case KAI_NIL:  return 1;
        case KAI_CONS:
            return kai_op_eq(a->as.cons.head, b->as.cons.head) &&
                   kai_op_eq(a->as.cons.tail, b->as.cons.tail);
        case KAI_VARIANT: {
            /* Eq dispatch: if a's head type has a custom impl Eq, route to it
             * before structural fallback. Covers root AND nested cases (this
             * fires on every recursive descent into a field of this kind).
             * kai_op_eq is NON-consuming, so we incref a/b for the impl (which
             * consumes them) and do NOT decref here. */
            int32_t _eq_head = kai_head_tag(a);
            void *_eq_fn = kai_lookup_impl(KAI_PROTO_EQ, KAI_OP_EQ_EQ, _eq_head);
            if (_eq_fn) {
                kai_incref(a); kai_incref(b);
                KaiValue *_eq_r = ((KaiValue *(*)(KaiValue *, KaiValue *)) _eq_fn)(a, b);
                int _eq_res = kai_op_truthy(_eq_r);
                kai_decref(_eq_r);
                return _eq_res;
            }
            if (a->variant_tag != b->variant_tag) return 0;
            if (a->var_n_args != b->var_n_args) return 0;
            /* Phase 2: if either cell carries primitive slots, the
             * masks must agree slot-by-slot (a variant of the same
             * tag/name must have the same layout). Then compare each
             * slot by its kind: pointer slots recurse via kai_op_eq,
             * primitive slots compare raw scalars. The mask==0 hot
             * path stays on the original pointer-by-pointer walk. */
            if (kai_slot_mask_of(a->variant_tag) == 0 && kai_slot_mask_of(b->variant_tag) == 0) {
                for (int i = 0; i < a->var_n_args; ++i) {
                    if (!kai_op_eq(kai_var_slots(a)[i].ptr, kai_var_slots(b)[i].ptr)) return 0;
                }
            } else {
                if (kai_slot_mask_of(a->variant_tag) != kai_slot_mask_of(b->variant_tag)) return 0;
                for (int i = 0; i < a->var_n_args; ++i) {
                    uint32_t k = kai_var_slot_kind(kai_slot_mask_of(a->variant_tag), i);
                    if (k == KAI_VAR_SLOT_PTR) {
                        if (!kai_op_eq(kai_var_slots(a)[i].ptr, kai_var_slots(b)[i].ptr)) return 0;
                    } else if (k == KAI_VAR_SLOT_INT) {
                        if (kai_var_slots(a)[i].i64 != kai_var_slots(b)[i].i64) return 0;
                    } else if (k == KAI_VAR_SLOT_REAL) {
                        if (kai_var_slots(a)[i].r != kai_var_slots(b)[i].r) return 0;
                    }
                }
            }
            return 1;
        }
        case KAI_RECORD: {
            /* Eq dispatch for records carrying a custom impl Eq. Records only
             * get a dispatchable head_type_tag when stamped at construction
             * (see LIMITATION in the handoff: nested record fields do not get
             * a tag today). Root records reached via the resolver still work;
             * this hook fires only when as.rec.head_type_tag is a real impl. */
            int32_t _eq_head = kai_head_tag(a);
            void *_eq_fn = kai_lookup_impl(KAI_PROTO_EQ, KAI_OP_EQ_EQ, _eq_head);
            if (_eq_fn) {
                kai_incref(a); kai_incref(b);
                KaiValue *_eq_r = ((KaiValue *(*)(KaiValue *, KaiValue *)) _eq_fn)(a, b);
                int _eq_res = kai_op_truthy(_eq_r);
                kai_decref(_eq_r);
                return _eq_res;
            }
            if (a->as.rec.n_fields != b->as.rec.n_fields) return 0;
            for (int i = 0; i < a->as.rec.n_fields; ++i) {
                if (!kai_op_eq(a->as.rec.fields[i], b->as.rec.fields[i])) return 0;
            }
            return 1;
        }
        case KAI_CLOSURE: return 0;      /* closures are not equatable */
        case KAI_ARRAY:   return 0;      /* arrays are opaque, identity-compared */
        case KAI_VEC:     return kai_vec_eq(a, b);  /* value: structural */
        case KAI_REF:     return 0;      /* refs are identity-compared; a==b handled above */
        case KAI_FIBER:   return a->as.fib == b->as.fib;  /* identity */
        case KAI_PID:     return a->as.mb  == b->as.mb;   /* identity */
        case KAI_FOREIGN: return a->as.foreign_ptr == b->as.foreign_ptr; /* identity */
        case KAI_BYTE:      return a->as.byte_val == b->as.byte_val;    /* Lane 4 */
    }
    return 0;
}

/* ---------- to-string ---------- */

static KAI_RC_NOINLINE KaiValue *kai_string_concat(KaiValue *a, KaiValue *b);

static KaiValue *kai_to_string(KaiValue *v);

/* Encode scalar value `cp` into `out` (>= 4 bytes), the exact inverse of
 * the `string_cp_at` decode. Returns the byte width 1..4. A `Char` is
 * always a valid scalar value (enforced at `int_to_char`); the surrogate
 * / out-of-range clamp to U+FFFD only guards a raw uint32 reaching here. */
static int kai_utf8_encode(uint32_t cp, unsigned char *out) {
    if (cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) cp = 0xFFFD;
    if (cp < 0x80) {
        out[0] = (unsigned char) cp;
        return 1;
    }
    if (cp < 0x800) {
        out[0] = (unsigned char) (0xC0 | (cp >> 6));
        out[1] = (unsigned char) (0x80 | (cp & 0x3F));
        return 2;
    }
    if (cp < 0x10000) {
        out[0] = (unsigned char) (0xE0 | (cp >> 12));
        out[1] = (unsigned char) (0x80 | ((cp >> 6) & 0x3F));
        out[2] = (unsigned char) (0x80 | (cp & 0x3F));
        return 3;
    }
    out[0] = (unsigned char) (0xF0 | (cp >> 18));
    out[1] = (unsigned char) (0x80 | ((cp >> 12) & 0x3F));
    out[2] = (unsigned char) (0x80 | ((cp >> 6) & 0x3F));
    out[3] = (unsigned char) (0x80 | (cp & 0x3F));
    return 4;
}

static KaiValue *kai_list_to_string(KaiValue *v) {
    KaiValue *acc = kai_str("[");
    int first = 1;
    while (v && v->tag == KAI_CONS) {
        if (!first) {
            KaiValue *c = kai_string_concat(acc, kai_str(", "));
            kai_decref(acc); acc = c;
        }
        first = 0;
        KaiValue *s = kai_to_string(v->as.cons.head);
        KaiValue *c = kai_string_concat(acc, s);
        kai_decref(acc); kai_decref(s); acc = c;
        v = v->as.cons.tail;
    }
    KaiValue *c = kai_string_concat(acc, kai_str("]"));
    kai_decref(acc); return c;
}

static KaiValue *kai_to_string(KaiValue *v) {
    if (!v) return kai_str("<null>");
    char buf[64];
    switch ((KaiTag) v->tag) {
        case KAI_UNIT: return kai_str("()");
        case KAI_BOOL: return kai_str(v->as.b ? "true" : "false");
        case KAI_INT:
            snprintf(buf, sizeof(buf), "%lld", (long long) v->as.i);
            return kai_str(buf);
        case KAI_REAL:
            snprintf(buf, sizeof(buf), "%g", v->as.r);
            return kai_str(buf);
        case KAI_CHAR: {
            unsigned char enc[5];
            int w = kai_utf8_encode((uint32_t) v->as.c, enc);
            enc[w] = '\0';
            return kai_str((const char *) enc);
        }
        case KAI_STR:    return kai_incref(v);
        case KAI_NIL:    return kai_str("[]");
        case KAI_CONS:   return kai_list_to_string(v);
        case KAI_VARIANT: {
            KaiValue *acc = kai_str(kai_variant_name_of(v->variant_tag));
            if (v->var_n_args > 0) {
                KaiValue *lp = kai_string_concat(acc, kai_str("(")); kai_decref(acc); acc = lp;
                /* Phase 2: primitive slots are boxed on-the-fly via
                 * kai_variant_slot_box; for the mask==0 hot path it
                 * just returns the stored pointer. */
                for (int i = 0; i < v->var_n_args; ++i) {
                    if (i) { KaiValue *sep = kai_string_concat(acc, kai_str(", ")); kai_decref(acc); acc = sep; }
                    uint32_t k = kai_var_slot_kind(kai_slot_mask_of(v->variant_tag), i);
                    KaiValue *s;
                    if (k == KAI_VAR_SLOT_PTR) {
                        s = kai_to_string(kai_var_slots(v)[i].ptr);
                    } else {
                        KaiValue *tmp = kai_variant_slot_box(v, i);
                        s = kai_to_string(tmp);
                        kai_decref(tmp);
                    }
                    KaiValue *c = kai_string_concat(acc, s); kai_decref(acc); kai_decref(s); acc = c;
                }
                KaiValue *rp = kai_string_concat(acc, kai_str(")")); kai_decref(acc); acc = rp;
            }
            return acc;
        }
        case KAI_RECORD: {
            KaiValue *acc = kai_str("{");
            for (int i = 0; i < v->as.rec.n_fields; ++i) {
                if (i) { KaiValue *sep = kai_string_concat(acc, kai_str(", ")); kai_decref(acc); acc = sep; }
                KaiValue *nm = kai_str(v->as.rec.names[i]);
                KaiValue *a1 = kai_string_concat(acc, nm); kai_decref(acc); kai_decref(nm); acc = a1;
                KaiValue *a2 = kai_string_concat(acc, kai_str(": ")); kai_decref(acc); acc = a2;
                KaiValue *fs = kai_to_string(v->as.rec.fields[i]);
                KaiValue *a3 = kai_string_concat(acc, fs); kai_decref(acc); kai_decref(fs); acc = a3;
            }
            KaiValue *cl = kai_string_concat(acc, kai_str("}")); kai_decref(acc);
            return cl;
        }
        case KAI_CLOSURE: return kai_str("<closure>");
        case KAI_ARRAY:   return kai_str("<array>");
        case KAI_VEC:     return kai_str("<vec>");
        case KAI_REF: {
            /* Honest render `Ref(<inner>)` — closes the follow-up the
             * #257 retro left open (length-1 array printed as <array>). */
            KaiValue *inner = kai_to_string(v->as.ref.cell);
            KaiValue *open  = kai_string_concat(kai_str("Ref("), inner);
            KaiValue *full  = kai_string_concat(open, kai_str(")"));
            kai_decref(inner); kai_decref(open);
            return full;
        }
        case KAI_FIBER:   return kai_str("<fiber>");
        case KAI_PID:     return kai_str("<pid>");
        case KAI_FOREIGN: return kai_str("<foreign>");
        case KAI_BYTE:                                       /* Lane 4 */
            snprintf(buf, sizeof(buf), "%u", (unsigned) v->as.byte_val);
            return kai_str(buf);
    }
    return kai_str("?");
}

static KAI_RC_NOINLINE KaiValue *kai_string_concat(KaiValue *a, KaiValue *b) {
    size_t la = (a && a->tag == KAI_STR) ? a->as.s.len : 0;
    size_t lb = (b && b->tag == KAI_STR) ? b->as.s.len : 0;
    KaiValue *v = kai_alloc(KAI_STR);
    v->as.s.len = la + lb;
    v->as.s.bytes = (char *) kai_heap_malloc(la + lb + 1);
    if (la) memcpy(v->as.s.bytes, a->as.s.bytes, la);
    if (lb) memcpy(v->as.s.bytes + la, b->as.s.bytes, lb);
    v->as.s.bytes[la + lb] = '\0';
    return v;
}

/* Two-pass concat of every KAI_STR in the cons list: measure total
   length, allocate once, memcpy each piece in. Avoids the O(n²)
   accumulation that a naive fold of kai_string_concat produces, which
   dominates emit-heavy workloads like the self-hosting compiler. */
static KAI_RC_NOINLINE KaiValue *kai_string_concat_all_impl(KaiValue *xs) {
    size_t total = 0;
    for (KaiValue *p = xs; p && p->tag == KAI_CONS; p = p->as.cons.tail) {
        KaiValue *s = p->as.cons.head;
        if (s && s->tag == KAI_STR) total += s->as.s.len;
    }
    KaiValue *v = kai_alloc(KAI_STR);
    v->as.s.len = total;
    v->as.s.bytes = (char *) kai_heap_malloc(total + 1);
    size_t off = 0;
    for (KaiValue *p = xs; p && p->tag == KAI_CONS; p = p->as.cons.tail) {
        KaiValue *s = p->as.cons.head;
        if (s && s->tag == KAI_STR && s->as.s.len > 0) {
            memcpy(v->as.s.bytes + off, s->as.s.bytes, s->as.s.len);
            off += s->as.s.len;
        }
    }
    v->as.s.bytes[total] = '\0';
    return v;
}

/* Two-pass join: like concat_all but interleaves `sep` between pieces. */
static KAI_RC_NOINLINE KaiValue *kai_string_join_impl(KaiValue *xs, KaiValue *sep) {
    size_t slen = (sep && sep->tag == KAI_STR) ? sep->as.s.len : 0;
    size_t total = 0;
    int count = 0;
    for (KaiValue *p = xs; p && p->tag == KAI_CONS; p = p->as.cons.tail) {
        KaiValue *s = p->as.cons.head;
        if (s && s->tag == KAI_STR) total += s->as.s.len;
        count++;
    }
    if (count > 1) total += slen * (size_t)(count - 1);
    KaiValue *v = kai_alloc(KAI_STR);
    v->as.s.len = total;
    v->as.s.bytes = (char *) kai_heap_malloc(total + 1);
    size_t off = 0;
    int first = 1;
    for (KaiValue *p = xs; p && p->tag == KAI_CONS; p = p->as.cons.tail) {
        if (!first && slen > 0) {
            memcpy(v->as.s.bytes + off, sep->as.s.bytes, slen);
            off += slen;
        }
        first = 0;
        KaiValue *s = p->as.cons.head;
        if (s && s->tag == KAI_STR && s->as.s.len > 0) {
            memcpy(v->as.s.bytes + off, s->as.s.bytes, s->as.s.len);
            off += s->as.s.len;
        }
    }
    v->as.s.bytes[total] = '\0';
    return v;
}

/* ---------- core: IO ---------- */

/*
 * Calling convention for the core: borrow semantics. Arguments are
 * borrowed from the caller (no incref / no decref on them). Return
 * values are owned by the caller.
 */

static KaiValue *kai_core_print(KaiValue *arg) {
    if (!arg) { fputc('\n', stdout); return kai_unit(); }
    if (arg->tag == KAI_STR) {
        fwrite(arg->as.s.bytes, 1, arg->as.s.len, stdout);
    } else {
        KaiValue *s = kai_to_string(arg);
        fwrite(s->as.s.bytes, 1, s->as.s.len, stdout);
        kai_decref(s);
    }
    fputc('\n', stdout);
    kai_decref(arg);
    return kai_unit();
}

static KaiValue *kai_core_eprint(KaiValue *arg) {
    if (!arg) { fputc('\n', stderr); return kai_unit(); }
    if (arg->tag == KAI_STR) {
        fwrite(arg->as.s.bytes, 1, arg->as.s.len, stderr);
    } else {
        KaiValue *s = kai_to_string(arg);
        fwrite(s->as.s.bytes, 1, s->as.s.len, stderr);
        kai_decref(s);
    }
    fputc('\n', stderr);
    kai_decref(arg);
    return kai_unit();
}

/*
 * (LSP framing): write a String to stdout verbatim with
 * no trailing newline, then flush. LSP JSON-RPC framing requires the
 * body to be exactly `Content-Length` bytes; `print` would inject an
 * extra '\n' that breaks strict clients. Non-String args fall through
 * `kai_to_string` for safety.
 */
static KaiValue *kai_core_write_stdout(KaiValue *arg) {
    if (!arg) { fflush(stdout); return kai_unit(); }
    if (arg->tag == KAI_STR) {
        fwrite(arg->as.s.bytes, 1, arg->as.s.len, stdout);
    } else {
        KaiValue *s = kai_to_string(arg);
        fwrite(s->as.s.bytes, 1, s->as.s.len, stdout);
        kai_decref(s);
    }
    fflush(stdout);
    kai_decref(arg);
    return kai_unit();
}

static KaiValue *kai_core_panic(KaiValue *msg) {
    KaiFiber *f = kai_current_fiber();
    if (f && f->cancel_pad_set) {
        static char buf[256];
        int n = 0;
        if (msg && msg->tag == KAI_STR) {
            n = (int) msg->as.s.len;
            if (n > (int) sizeof(buf) - 1) n = (int) sizeof(buf) - 1;
            memcpy(buf, msg->as.s.bytes, (size_t) n);
        }
        buf[n] = '\0';
        kai_trap_abort(buf);
    }
    fprintf(stderr, "panic: ");
    if (msg && msg->tag == KAI_STR) {
        fwrite(msg->as.s.bytes, 1, msg->as.s.len, stderr);
    }
    fputc('\n', stderr);
    exit(1);
    return kai_unit();
}

static KaiValue *kai_core_exit(KaiValue *code) {
    int c = (code && code->tag == KAI_INT) ? (int) code->as.i : 0;
    exit(c);
    return kai_unit();
}

/* ---------- core: conversions ---------- */

static KaiValue *kai_core_int_to_string(KaiValue *v) {
    char buf[32];
    snprintf(buf, sizeof(buf), "%lld", (long long) v->as.i);
    KaiValue *r = kai_str(buf);
    kai_decref(v);
    return r;
}

static KaiValue *kai_core_real_to_string(KaiValue *v) {
    char buf[64];
    snprintf(buf, sizeof(buf), "%g", v->as.r);
    KaiValue *r = kai_str(buf);
    kai_decref(v);
    return r;
}

static KaiValue *kai_core_int_to_real(KaiValue *v) {
    int64_t n = (v && v->tag == KAI_INT) ? v->as.i : 0;
    KaiValue *r = kai_real((double) n);
    kai_decref(v);
    return r;
}

/* Truncating cast toward zero. Out-of-range, NaN and Inf collapse to
 * 0 — kaikai has no IEEE 754 surface for the user yet, so the safer
 * default beats a UB conversion. Revisit when the math/real lane
 * adds NaN-aware predicates. */
static KaiValue *kai_core_real_to_int(KaiValue *v) {
    if (!v || v->tag != KAI_REAL) { if (v) kai_decref(v); return kai_int(0); }
    double r = v->as.r;
    KaiValue *out;
    if (r != r) out = kai_int(0);                       /* NaN */
    else if (r >  9.2233720368547748e18) out = kai_int(0); /* > INT64_MAX */
    else if (r < -9.2233720368547758e18) out = kai_int(0); /* < INT64_MIN */
    else out = kai_int((int64_t) r);
    kai_decref(v);
    return out;
}

/* ---------- Lane 4: Byte nominal scalar conversions + ops ----- */

/* ---------- core: math/real libm bindings ----------
 * IEEE-754 pass-through: NaN / Inf propagate per C99 <math.h>.
 * Inspect with kai_core_real_is_nan / kai_core_real_is_inf. */

#define KAI_LIBM_REAL1(name, fn)                                         \
    static KaiValue *kai_core_real_##name(KaiValue *x) {              \
        double r = (x && x->tag == KAI_REAL) ? fn(x->as.r) : 0.0;        \
        KaiValue *out = kai_real(r);                                     \
        if (x) kai_decref(x);                                            \
        return out;                                                      \
    }

#define KAI_LIBM_REAL2(name, fn)                                         \
    static KaiValue *kai_core_real_##name(KaiValue *a, KaiValue *b) { \
        double av = (a && a->tag == KAI_REAL) ? a->as.r : 0.0;           \
        double bv = (b && b->tag == KAI_REAL) ? b->as.r : 0.0;           \
        KaiValue *out = kai_real(fn(av, bv));                            \
        if (a) kai_decref(a);                                            \
        if (b) kai_decref(b);                                            \
        return out;                                                      \
    }

KAI_LIBM_REAL1(sqrt,  sqrt)
KAI_LIBM_REAL1(cbrt,  cbrt)
KAI_LIBM_REAL1(exp,   exp)
KAI_LIBM_REAL1(log,   log)
KAI_LIBM_REAL1(log2,  log2)
KAI_LIBM_REAL1(log10, log10)
KAI_LIBM_REAL1(sin,   sin)
KAI_LIBM_REAL1(cos,   cos)
KAI_LIBM_REAL1(tan,   tan)
KAI_LIBM_REAL1(asin,  asin)
KAI_LIBM_REAL1(acos,  acos)
KAI_LIBM_REAL1(atan,  atan)
KAI_LIBM_REAL1(sinh,  sinh)
KAI_LIBM_REAL1(cosh,  cosh)
KAI_LIBM_REAL1(tanh,  tanh)

KAI_LIBM_REAL2(pow,   pow)
KAI_LIBM_REAL2(atan2, atan2)
KAI_LIBM_REAL2(rem,   fmod)

#undef KAI_LIBM_REAL1
#undef KAI_LIBM_REAL2

/* signum: -1.0 / 0.0 / +1.0; NaN passes through as NaN. */
static KaiValue *kai_core_real_signum(KaiValue *x) {
    double r = (x && x->tag == KAI_REAL) ? x->as.r : 0.0;
    double s;
    if (r != r)        s = r;          /* NaN */
    else if (r > 0.0)  s = 1.0;
    else if (r < 0.0)  s = -1.0;
    else               s = 0.0;
    KaiValue *out = kai_real(s);
    if (x) kai_decref(x);
    return out;
}

static KaiValue *kai_core_real_is_nan(KaiValue *x) {
    int yes = 0;
    if (x && x->tag == KAI_REAL) { double r = x->as.r; yes = (r != r); }
    KaiValue *out = kai_bool(yes);
    if (x) kai_decref(x);
    return out;
}

static KaiValue *kai_core_real_is_inf(KaiValue *x) {
    int yes = 0;
    if (x && x->tag == KAI_REAL) {
        double r = x->as.r;
        yes = (r > 1.7976931348623157e308) || (r < -1.7976931348623157e308);
    }
    KaiValue *out = kai_bool(yes);
    if (x) kai_decref(x);
    return out;
}

/* ---------- core: strings ---------- */

static KaiValue *kai_core_string_length(KaiValue *s) {
    int64_t n = (s && s->tag == KAI_STR) ? (int64_t) s->as.s.len : 0;
    KaiValue *r = kai_int(n);
    if (s) kai_decref(s);
    return r;
}

static KaiValue *kai_core_string_concat(KaiValue *a, KaiValue *b) {
    KaiValue *r = kai_string_concat(a, b);
    if (a) kai_decref(a);
    if (b) kai_decref(b);
    return r;
}

static KaiValue *kai_core_string_concat_all(KaiValue *xs) {
    KaiValue *r = kai_string_concat_all_impl(xs);
    if (xs) kai_decref(xs);
    return r;
}

static KaiValue *kai_core_string_join(KaiValue *xs, KaiValue *sep) {
    KaiValue *r = kai_string_join_impl(xs, sep);
    if (xs) kai_decref(xs);
    if (sep) kai_decref(sep);
    return r;
}

/* ---------- core: arrays ---------- */

static KaiValue *kai_core_array_make(KaiValue *n, KaiValue *init) {
    int64_t len = (n && n->tag == KAI_INT) ? n->as.i : 0;
    /* impl increfs `init` once per slot; consume our own input
     * refs (n and init) at the boundary. */
    KaiValue *r = kai_array_make(len, init);
    if (n) kai_decref(n);
    if (init) kai_decref(init);
    return r;
}

static KaiValue *kai_core_array_length(KaiValue *a) {
    int64_t len = (a && a->tag == KAI_ARRAY) ? a->as.arr.len : 0;
    KaiValue *r = kai_int(len);
    if (a) kai_decref(a);
    return r;
}

static KaiValue *kai_core_array_get(KaiValue *a, KaiValue *i) {
    int64_t idx = (i && i->tag == KAI_INT) ? i->as.i : 0;
    KaiValue *r = kai_array_get_impl(a, idx);
    if (a) kai_decref(a);
    if (i) kai_decref(i);
    return r;
}

static KaiValue *kai_core_array_set(KaiValue *a, KaiValue *i, KaiValue *v) {
    int64_t idx = (i && i->tag == KAI_INT) ? i->as.i : 0;
    /* impl returns kai_incref(a) — a fresh ref the caller owns.
     * Our input `a` ref is therefore redundant under the callee-
     * consumes convention; decref it so the array's refcount only
     * reflects (1) the slot self-ref + (2) the caller's returned
     * ref, never the borrowed entry. */
    KaiValue *r = kai_array_set_impl(a, idx, kai_incref(v));
    if (a) kai_decref(a);
    if (i) kai_decref(i);
    if (v) kai_decref(v);
    return r;
}

static KaiValue *kai_core_array_grow(KaiValue *a, KaiValue *n, KaiValue *init) {
    int64_t new_len = (n && n->tag == KAI_INT) ? n->as.i : 0;
    /* impl returns kai_incref(a) — caller owns the new ref. The
     * input `a` ref is consumed under the callee-consumes
     * convention. */
    KaiValue *r = kai_array_grow_impl(a, new_len, init);
    if (a) kai_decref(a);
    if (n) kai_decref(n);
    if (init) kai_decref(init);
    return r;
}

/* ---------- core: Vec (pure value vector) ----------
 *
 * Callee-consumes at the boundary, like every core fn. The impls
 * for set/push take the vec ref itself as the ownership transfer:
 * a last-use caller arrives with rc == 1 (in-place is unobservable),
 * a caller that kept the vec arrives with rc > 1 (copy-on-write). */

/* ---------- core: lists ---------- */

static KaiValue *kai_core_list_length(KaiValue *xs) {
    int64_t n = 0;
    KaiValue *p = xs;
    while (p && p->tag == KAI_CONS) { n++; p = p->as.cons.tail; }
    KaiValue *r = kai_int(n);
    if (xs) kai_decref(xs);
    return r;
}

/* Recursive helper: borrows `xs` (does NOT decref it), so the
 * recursion can walk the cons chain without consuming on the way
 * down. The public `kai_core_list_append` wraps this and
 * decrefs `xs`/`ys` after the chain is built. */
static KaiValue *kai_list_append_borrow(KaiValue *xs, KaiValue *ys) {
    if (!xs || xs->tag == KAI_NIL) return kai_incref(ys);
    KaiValue *rest = kai_list_append_borrow(xs->as.cons.tail, ys);
    return kai_cons(kai_incref(xs->as.cons.head), rest);
}

static KaiValue *kai_core_list_append(KaiValue *xs, KaiValue *ys) {
    KaiValue *r = kai_list_append_borrow(xs, ys);
    if (xs) kai_decref(xs);
    if (ys) kai_decref(ys);
    return r;
}

static KaiValue *kai_core_list_reverse(KaiValue *xs) {
    KaiValue *acc = kai_nil();
    KaiValue *p   = xs;
    while (p && p->tag == KAI_CONS) {
        acc = kai_cons(kai_incref(p->as.cons.head), acc);
        p   = p->as.cons.tail;
    }
    if (xs) kai_decref(xs);
    return acc;
}

/* ---------- core: higher order ---------- */
/*
 * Iterative refactor (Perceus Tier 2 part 3, 2026-04-29). Pre-flip
 * these were recursive over `xs->as.cons.tail`, which forced the
 * helpers to *borrow* `xs` (the recursion holds aliased pointers
 * to every cell while the closure runs). Now they walk iteratively
 * with `KaiValue *p = xs; p = p->as.cons.tail;` so the entire
 * cons-chain stays alive under `xs`'s single reference until the
 * helper exits, and we can decref `xs` once at the end.
 *
 * kai_apply contract under m5.x flip: every arg slot holds an OWNED
 * reference that the callee consumes (the closure body is perceus-
 * compiled and decrefs each arg through normal use). The helpers
 * `kai_incref(p->as.cons.head)` to give the closure its own
 * ownership of each element while the cons cell stays alive under
 * `xs`. `kai_apply` itself does NOT consume `f` — the helper does
 * that once, post-loop.
 *
 * `_map` / `_filter` build their result reversed (each iteration
 * cons-prepends) and call `kai_core_list_reverse` once to
 * restore order. `list_reverse` consumes its arg, so the
 * intermediate reversed list is freed in the same step that
 * produces the final list — no extra retention.
 */

static KaiValue *kai_core_map(KaiValue *xs, KaiValue *f) {
    KaiValue *acc = kai_nil();
    KaiValue *p = xs;
    while (p && p->tag == KAI_CONS) {
        KaiValue *arg0 = kai_incref(p->as.cons.head);
        /* kai_apply consumes: give it its own ref each iter. */
        KaiValue *head = kai_apply(kai_incref(f), 1, &arg0);
        acc = kai_cons(head, acc);
        p = p->as.cons.tail;
    }
    KaiValue *result = kai_core_list_reverse(acc);  /* consumes acc */
    if (xs) kai_decref(xs);
    if (f)  kai_decref(f);
    return result;
}

/* runtime backing for the flat-map-pipe operator (`||`).
 * Mirrors `kai_core_map` but each `f(elem)` produces a list that
 * gets cons-prepended onto the reversed accumulator; the per-element
 * piece is decref'd in the same step. The final reverse + decref loop
 * matches `_map`'s ownership story so RC stays balanced regardless of
 * the input shape. Empty pieces are a no-op for the inner loop.
 */
static KaiValue *kai_core_flat_map(KaiValue *xs, KaiValue *f) {
    KaiValue *acc = kai_nil();
    KaiValue *p = xs;
    while (p && p->tag == KAI_CONS) {
        KaiValue *arg0 = kai_incref(p->as.cons.head);
        /* kai_apply consumes: incref f for each iter. */
        KaiValue *piece = kai_apply(kai_incref(f), 1, &arg0);
        /* Each `piece` is owned; append it onto `acc` (which is in
         * reverse order). `kai_core_list_append` consumes both
         * arguments. We append `acc` onto the front of `piece`'s
         * reversed form by reversing piece into acc cons-by-cons.
         */
        KaiValue *q = piece;
        while (q && q->tag == KAI_CONS) {
            acc = kai_cons(kai_incref(q->as.cons.head), acc);
            q = q->as.cons.tail;
        }
        if (piece) kai_decref(piece);
        p = p->as.cons.tail;
    }
    KaiValue *result = kai_core_list_reverse(acc);  /* consumes acc */
    if (xs) kai_decref(xs);
    if (f)  kai_decref(f);
    return result;
}

static KaiValue *kai_core_filter(KaiValue *xs, KaiValue *pred) {
    KaiValue *acc = kai_nil();
    KaiValue *p = xs;
    while (p && p->tag == KAI_CONS) {
        KaiValue *arg0 = kai_incref(p->as.cons.head);
        /* kai_apply consumes: incref pred for each iter. */
        KaiValue *keep = kai_apply(kai_incref(pred), 1, &arg0);
        int yes = kai_op_truthy(keep);
        kai_decref(keep);
        if (yes) {
            acc = kai_cons(kai_incref(p->as.cons.head), acc);
        }
        p = p->as.cons.tail;
    }
    KaiValue *result = kai_core_list_reverse(acc);  /* consumes acc */
    if (xs)   kai_decref(xs);
    if (pred) kai_decref(pred);
    return result;
}

static KaiValue *kai_core_reduce(KaiValue *xs, KaiValue *init, KaiValue *f) {
    /* acc starts as the caller's `init` ref (transferred). Each
     * iteration hands acc to the closure (which consumes it) and
     * receives a freshly-owned `next` back. If `xs` is empty we
     * return init unchanged — its single ref flows out to the
     * caller. */
    KaiValue *acc = init;
    KaiValue *p = xs;
    while (p && p->tag == KAI_CONS) {
        KaiValue *args[2];
        args[0] = acc;                              /* transfer to closure */
        args[1] = kai_incref(p->as.cons.head);      /* closure consumes */
        /* kai_apply consumes: incref f for each iter. */
        acc = kai_apply(kai_incref(f), 2, args);    /* closure produces fresh acc */
        p = p->as.cons.tail;
    }
    if (xs) kai_decref(xs);
    if (f)  kai_decref(f);
    return acc;
}

static KaiValue *kai_core_each(KaiValue *xs, KaiValue *f) {
    KaiValue *p = xs;
    while (p && p->tag == KAI_CONS) {
        KaiValue *arg0 = kai_incref(p->as.cons.head);
        /* kai_apply consumes: incref f for each iter. */
        KaiValue *r = kai_apply(kai_incref(f), 1, &arg0);
        kai_decref(r);
        p = p->as.cons.tail;
    }
    if (xs) kai_decref(xs);
    if (f)  kai_decref(f);
    return kai_unit();
}

/* ---------- binary and unary operators ---------- */
/*
 * Linear-consumption primitives (m5.x-flip Phase 3, 2026-04-28):
 * each op reads ALL relevant fields of its arguments BEFORE decref'ing,
 * then returns a freshly-allocated result. Aliasing-safe: `kai_op_eq_v(x, x)`
 * decrefs `a` and `b` separately, but the read-then-decref ordering means
 * both reads complete on a still-alive value. This pairs with the dup
 * pass + exit drops + producer-side incref-on-extract (Steps A + B) so
 * every value is released exactly once. NOT flipped: `kai_op_field` (already
 * increfs its return; introspection rather than consumer), `kai_op_eq` (C-int
 * returning, used inside non-consuming match tests), `kai_apply` (closure
 * invocation; lifecycle managed at the call lowering).
 */

/* Int add, sub, and mul compute in uint64_t and cast back. kaikai's Int is a
 * wrapping two's-complement int64_t by design (CLAUDE.md Tier 1 + the
 * Int contract in docs); the polynomial/FNV hash mixing in
 * stdlib/protocols.kai relies on the wrap. Signed overflow is UB in
 * C99 (6.5) even when the hardware wraps, so doing the math directly
 * on int64_t trips `-fsanitize=undefined` (tier1-asan) the moment a
 * value overflows — which `impl Hash for Real` makes trivial (a
 * Real's bit-cast is a large Int, and `acc * 31` overflows). The
 * unsigned compute is well-defined modular arithmetic (6.3.1.3) and,
 * on every target kaikai supports (two's-complement clang/gcc),
 * produces the byte-identical result the signed form did — so this
 * silences the UB without changing any emitted output. Division and
 * comparison stay signed (their overflow is not part of the contract).
 */
static KaiValue *kai_op_add(KaiValue *a, KaiValue *b) {
    KaiValue *r;
    if (a->tag == KAI_INT  && b->tag == KAI_INT)       r = kai_int((int64_t)((uint64_t) a->as.i + (uint64_t) b->as.i));
    else if (a->tag == KAI_REAL && b->tag == KAI_REAL) r = kai_real(a->as.r + b->as.r);
    else { fprintf(stderr, "kai: type mismatch in +\n"); exit(1); }
    kai_decref(a); kai_decref(b);
    return r;
}

static KaiValue *kai_op_sub(KaiValue *a, KaiValue *b) {
    KaiValue *r;
    if (a->tag == KAI_INT  && b->tag == KAI_INT)       r = kai_int((int64_t)((uint64_t) a->as.i - (uint64_t) b->as.i));
    else if (a->tag == KAI_REAL && b->tag == KAI_REAL) r = kai_real(a->as.r - b->as.r);
    else { fprintf(stderr, "kai: type mismatch in -\n"); exit(1); }
    kai_decref(a); kai_decref(b);
    return r;
}

static KaiValue *kai_op_mul(KaiValue *a, KaiValue *b) {
    KaiValue *r;
    if (a->tag == KAI_INT  && b->tag == KAI_INT)       r = kai_int((int64_t)((uint64_t) a->as.i * (uint64_t) b->as.i));
    else if (a->tag == KAI_REAL && b->tag == KAI_REAL) r = kai_real(a->as.r * b->as.r);
    else { fprintf(stderr, "kai: type mismatch in *\n"); exit(1); }
    kai_decref(a); kai_decref(b);
    return r;
}

static KaiValue *kai_op_div(KaiValue *a, KaiValue *b) {
    KaiValue *r;
    if (a->tag == KAI_INT && b->tag == KAI_INT) {
        if (b->as.i == 0) { kai_trap_abort("divide by zero"); }
        r = kai_int(a->as.i / b->as.i);
    } else if (a->tag == KAI_REAL && b->tag == KAI_REAL) {
        r = kai_real(a->as.r / b->as.r);
    } else { fprintf(stderr, "kai: type mismatch in /\n"); exit(1); }
    kai_decref(a); kai_decref(b);
    return r;
}

static KaiValue *kai_op_idiv(KaiValue *a, KaiValue *b) {
    int64_t av = 0, bv = 0;
    if      (a->tag == KAI_INT)  av = a->as.i;
    else if (a->tag == KAI_REAL) av = (int64_t) a->as.r;
    else { fprintf(stderr, "kai: type mismatch in //\n"); exit(1); }
    if      (b->tag == KAI_INT)  bv = b->as.i;
    else if (b->tag == KAI_REAL) bv = (int64_t) b->as.r;
    else { fprintf(stderr, "kai: type mismatch in //\n"); exit(1); }
    if (bv == 0) { kai_trap_abort("divide by zero"); }
    KaiValue *r = kai_int(av / bv);
    kai_decref(a); kai_decref(b);
    return r;
}

static KaiValue *kai_op_mod(KaiValue *a, KaiValue *b) {
    KaiValue *r;
    if (a->tag == KAI_INT && b->tag == KAI_INT) {
        if (b->as.i == 0) { kai_trap_abort("mod by zero"); }
        r = kai_int(a->as.i % b->as.i);
    } else { fprintf(stderr, "kai: type mismatch in %%\n"); exit(1); }
    kai_decref(a); kai_decref(b);
    return r;
}

static KaiValue *kai_op_lt(KaiValue *a, KaiValue *b) {
    KaiValue *r;
    if (a->tag == KAI_INT  && b->tag == KAI_INT)       r = kai_bool(a->as.i < b->as.i);
    else if (a->tag == KAI_REAL && b->tag == KAI_REAL) r = kai_bool(a->as.r < b->as.r);
    else if (a->tag == KAI_CHAR && b->tag == KAI_CHAR) r = kai_bool(a->as.c < b->as.c);
    else if (a->tag == KAI_STR  && b->tag == KAI_STR) {
        size_t n = a->as.s.len < b->as.s.len ? a->as.s.len : b->as.s.len;
        int c = memcmp(a->as.s.bytes, b->as.s.bytes, n);
        if (c != 0) r = kai_bool(c < 0);
        else        r = kai_bool(a->as.s.len < b->as.s.len);
    } else {
        /* Ord dispatch: route to custom impl Ord.cmp when present (root and
         * nested). kai_op_lt CONSUMES a/b, so incref for the impl (which also
         * consumes) AND decref a/b at the end. cmp result < 0 means a < b. */
        int32_t _o_head = kai_head_tag(a);
        void *_o_fn = kai_lookup_impl(KAI_PROTO_ORD, KAI_OP_ORD_CMP, _o_head);
        if (_o_fn) {
            kai_incref(a); kai_incref(b);
            KaiValue *_o_c = ((KaiValue *(*)(KaiValue *, KaiValue *)) _o_fn)(a, b);
            int _o_r = _o_c->as.i < 0;
            kai_decref(_o_c);
            kai_decref(a); kai_decref(b);
            return kai_bool(_o_r);
        }
        fprintf(stderr, "kai: type mismatch in <\n"); exit(1);
    }
    kai_decref(a); kai_decref(b);
    return r;
}

static KaiValue *kai_op_gt(KaiValue *a, KaiValue *b) {
    KaiValue *r;
    if (a->tag == KAI_INT  && b->tag == KAI_INT)       r = kai_bool(a->as.i > b->as.i);
    else if (a->tag == KAI_REAL && b->tag == KAI_REAL) r = kai_bool(a->as.r > b->as.r);
    else if (a->tag == KAI_CHAR && b->tag == KAI_CHAR) r = kai_bool(a->as.c > b->as.c);
    else if (a->tag == KAI_STR  && b->tag == KAI_STR) {
        size_t n = a->as.s.len < b->as.s.len ? a->as.s.len : b->as.s.len;
        int c = memcmp(a->as.s.bytes, b->as.s.bytes, n);
        if (c != 0) r = kai_bool(c > 0);
        else        r = kai_bool(a->as.s.len > b->as.s.len);
    } else {
        /* Ord dispatch (mirror of kai_op_lt). cmp result > 0 means a > b. */
        int32_t _o_head = kai_head_tag(a);
        void *_o_fn = kai_lookup_impl(KAI_PROTO_ORD, KAI_OP_ORD_CMP, _o_head);
        if (_o_fn) {
            kai_incref(a); kai_incref(b);
            KaiValue *_o_c = ((KaiValue *(*)(KaiValue *, KaiValue *)) _o_fn)(a, b);
            int _o_r = _o_c->as.i > 0;
            kai_decref(_o_c);
            kai_decref(a); kai_decref(b);
            return kai_bool(_o_r);
        }
        fprintf(stderr, "kai: type mismatch in >\n"); exit(1);
    }
    kai_decref(a); kai_decref(b);
    return r;
}

/* `kai_op_le` and `kai_op_ge` are now layered over the consuming `kai_op_gt` /
 * `kai_op_lt`. The inner call consumes `a` and `b` already; we must not
 * decref them again here. The intermediate bool result is consumed
 * locally to read the inverted truth value. */
static KaiValue *kai_op_le(KaiValue *a, KaiValue *b) {
    KaiValue *g = kai_op_gt(a, b);
    KaiValue *r = kai_bool(!g->as.b);
    kai_decref(g);
    return r;
}

static KaiValue *kai_op_ge(KaiValue *a, KaiValue *b) {
    KaiValue *l = kai_op_lt(a, b);
    KaiValue *r = kai_bool(!l->as.b);
    kai_decref(l);
    return r;
}

/* `kai_op_eq` does NOT consume — it is the C-int returning equality used by
 * pattern tests and other non-consuming sites. `kai_op_eq_v` / `kai_op_ne_v`
 * are the value-level wrappers used for `==` / `!=` expressions; those
 * DO consume per the m5.x flip. Self-aliasing (`kai_op_eq_v(x, x)`) is safe
 * because `kai_op_eq` reads both pointers before either decref runs.  */
static KaiValue *kai_op_eq_v(KaiValue *a, KaiValue *b) {
    KaiValue *r = kai_bool(kai_op_eq(a, b));
    kai_decref(a); kai_decref(b);
    return r;
}

static KaiValue *kai_op_ne_v(KaiValue *a, KaiValue *b) {
    KaiValue *r = kai_bool(!kai_op_eq(a, b));
    kai_decref(a); kai_decref(b);
    return r;
}

static KaiValue *kai_op_neg(KaiValue *a) {
    KaiValue *r;
    if (a->tag == KAI_INT)       r = kai_int(-a->as.i);
    else if (a->tag == KAI_REAL) r = kai_real(-a->as.r);
    else { fprintf(stderr, "kai: type mismatch in unary -\n"); exit(1); }
    kai_decref(a);
    return r;
}

static KaiValue *kai_op_boolnot(KaiValue *a) {
    KaiValue *r;
    if (a->tag == KAI_BOOL) r = kai_bool(!a->as.b);
    else { fprintf(stderr, "kai: type mismatch in `not`\n"); exit(1); }
    kai_decref(a);
    return r;
}

/* `kai_op_truthy` is a non-consuming C-int predicate used inside
 * `if (kai_op_truthy(...))`, ternary lowerings of `if`/`and`/`or`, and
 * `kai_assert_check`. It is intentionally NOT flipped under the
 * m5.x runtime flip: the LLVM short-circuit lowering's phi node
 * returns `lhs` itself in the early-exit branch, so consuming `lhs`
 * inside the truthiness probe would alias-free a value still
 * referenced downstream. The emitted-C path leaks the temporary
 * argument; tracked as future cleanup (predicate
 * consumes + emit-side incref before short-circuit). */
static int kai_op_truthy(KaiValue *v) {
    return v && v->tag == KAI_BOOL && v->as.b;
}

/* ---------- range construction ---------- */

static KaiValue *kai_range(KaiValue *from, KaiValue *to) {
    int64_t f = from->as.i, t = to->as.i;
    KaiValue *acc = kai_nil();
    for (int64_t i = t; i >= f; --i) acc = kai_cons(kai_int(i), acc);
    return acc;
}

static KaiValue *kai_range_step(KaiValue *from, KaiValue *to, KaiValue *step) {
    int64_t f = from->as.i, t = to->as.i, s = step->as.i;
    if (s == 0) { fprintf(stderr, "kai: zero step in range\n"); exit(1); }
    int64_t *buf = NULL;
    size_t cap = 0, n = 0;
    if (s > 0) {
        for (int64_t i = f; i <= t; i += s) {
            if (n == cap) { cap = cap ? cap * 2 : 16; buf = (int64_t *) realloc(buf, cap * sizeof(int64_t)); }
            buf[n++] = i;
        }
    } else {
        for (int64_t i = f; i >= t; i += s) {
            if (n == cap) { cap = cap ? cap * 2 : 16; buf = (int64_t *) realloc(buf, cap * sizeof(int64_t)); }
            buf[n++] = i;
        }
    }
    KaiValue *acc = kai_nil();
    for (size_t i = n; i > 0;) { --i; acc = kai_cons(kai_int(buf[i]), acc); }
    free(buf);
    return acc;
}

/* ---------- core: args (set by generated `int main`) ---------- */

static int          kai_g_argc = 0;
static char       **kai_g_argv = NULL;

static void kai_set_args(int argc, char **argv) {
    kai_g_argc = argc;
    kai_g_argv = argv;
    /* libc defaults stdout to fully-buffered when the fd
     * is a pipe or regular file. Combined with the runtime's reliance
     * on atexit-driven flush (which signal-driven termination skips),
     * that loses every Stdout.print issued before the buffer fills or
     * before a clean exit. Match Go / Rust / Python -u semantics by
     * forcing line-buffering at process entry. One syscall at startup;
     * TTY stdout is already line-buffered so this is a no-op there.
     * stderr is unbuffered by default — no change needed. */
    setvbuf(stdout, NULL, _IOLBF, 0);
    /* Lazy registration: kai_set_args runs once at program start from
       the emitted main wrapper. atexit fires only when the env var
       gates a report, so the side effect is harmless when tracing is
       off. Keeps the emitter unchanged — no new emit site needed. */
    kai_rc_register_once();
#ifdef KAI_TRACE_RC
    kai_rc_strict_register_once();
#endif
}

/* `main`'s value as the process exit status. An Int return is the status
 * (POSIX keeps the low 8 bits); any other return type is 0. Returning the
 * code lets libc run the full exit path, so buffered stdio is still
 * flushed. Mirrors stage2's kai_main_exit_status. */
static int kai_main_exit_status(KaiValue *result) {
    return (result != NULL && result->tag == KAI_INT)
         ? (int) (result->as.i & 0xff) : 0;
}

static KaiValue *kai_core_args(void) {
    KaiValue *acc = kai_nil();
    for (int i = kai_g_argc - 1; i >= 1; --i) {
        acc = kai_cons(kai_str(kai_g_argv[i]), acc);
    }
    return acc;
}

/* Hanga Roa core loader: the path where `core/` lives on this
 * system, hard-coded at compile time via -DKAI_STDLIB_PATH=... in
 * stage1/stage2 Makefiles. Defaults to "stdlib" (relative to the
 * caller's cwd) when the macro is unset, which keeps in-tree
 * unit harnesses happy without the macro. Surface to kaikai code
 * via the `kai_stdlib_path` builtin. */
#ifndef KAI_STDLIB_PATH
#define KAI_STDLIB_PATH "stdlib"
#endif
/* The compile-time `KAI_STDLIB_PATH` macro is set by stage{1,2}/Makefile
 * to `$(abspath ../stdlib)` — an absolute path to the checkout's stdlib
 * directory. After install (brew, tarball, etc.) that path no longer
 * exists, so the env-var override `KAIKAI_STDLIB_PATH` takes precedence
 * when set. `bin/kai` exports this var pointing at the installed
 * `share/kaikai/stdlib` so users get a working compiler without
 * rebuilding from source. Direct `kaic2` invocations from a source
 * checkout leave the env unset and fall back to the macro.
 */
static KaiValue *kai_core_stdlib_path(void) {
    const char *env = getenv("KAIKAI_STDLIB_PATH");
    if (env && *env) {
        return kai_str(env);
    }
    return kai_str(KAI_STDLIB_PATH);
}

/* Canonicalise a filesystem path via realpath(3). Returns the input
 * unchanged when the path does not yet exist (caller's "first_try"
 * candidate path before stat), so the dedup logic at the load site
 * stays correct: only paths that resolve to real files get folded
 * to their canonical form. Backed by POSIX realpath; falls back to
 * the input string when realpath fails (errno != 0). */
static KaiValue *kai_core_abspath(KaiValue *path) {
    if (!path || path->tag != KAI_STR) {
        return path;
    }
    char pbuf[KAI_PATH_BUF];
    size_t plen = path->as.s.len < sizeof(pbuf) - 1 ? path->as.s.len : sizeof(pbuf) - 1;
    memcpy(pbuf, path->as.s.bytes, plen);
    pbuf[plen] = '\0';
    char resolved[KAI_PATH_BUF];
    if (realpath(pbuf, resolved) == NULL) {
        return path;
    }
    return kai_str(resolved);
}

/* ---------- core: mailbox runtime ---------- */

/* User code reaches the mailbox runtime through these core
 * functions. They are wrapped in stdlib/actor.kai's `with_mailbox`
 * helper, which also installs the user-facing Actor[Msg] handler.
 * The polymorphic surface uses Nothing → TyAny so a single set of
 * runtime entries serves every Msg type. */

/* ---------- core: file io ---------- */

static KAI_RC_NOINLINE KaiValue *kai_core_read_file(KaiValue *path) {
    KaiValue *r = NULL;
    if (!path || path->tag != KAI_STR) {
        KaiValue *msg = kai_str("read_file: argument is not a String");
        r = kai_variant_u(3, "Err", 1, 0, (KaiVarSlot[]){{.ptr = msg}});
    } else {
        char pbuf[KAI_PATH_BUF];
        size_t plen = path->as.s.len < sizeof(pbuf) - 1 ? path->as.s.len : sizeof(pbuf) - 1;
        memcpy(pbuf, path->as.s.bytes, plen);
        pbuf[plen] = '\0';
        FILE *fp = fopen(pbuf, "rb");
        struct stat st;
        if (!fp) {
            KaiValue *msg = kai_str("read_file: cannot open file");
            r = kai_variant_u(3, "Err", 1, 0, (KaiVarSlot[]){{.ptr = msg}});
        } else if (fstat(fileno(fp), &st) == 0 && S_ISDIR(st.st_mode)) {
            /* fopen accepts directories; on Linux ext4 ftell(SEEK_END) then
             * reports the htree EOF sentinel (~2^63), so reject before
             * sizing the buffer. */
            fclose(fp);
            KaiValue *msg = kai_str("read_file: is a directory");
            r = kai_variant_u(3, "Err", 1, 0, (KaiVarSlot[]){{.ptr = msg}});
        } else if (fseek(fp, 0, SEEK_END) != 0) {
            fclose(fp);
            KaiValue *msg = kai_str("read_file: seek failed");
            r = kai_variant_u(3, "Err", 1, 0, (KaiVarSlot[]){{.ptr = msg}});
        } else {
            long n = ftell(fp);
            if (n < 0) {
                fclose(fp);
                KaiValue *msg = kai_str("read_file: tell failed");
                r = kai_variant_u(3, "Err", 1, 0, (KaiVarSlot[]){{.ptr = msg}});
            } else if (fseek(fp, 0, SEEK_SET) != 0) {
                fclose(fp);
                KaiValue *msg = kai_str("read_file: rewind failed");
                r = kai_variant_u(3, "Err", 1, 0, (KaiVarSlot[]){{.ptr = msg}});
            } else {
                KaiValue *v = kai_alloc(KAI_STR);
                v->as.s.len = (size_t) n;
                kai_heap_charge((size_t) n + 1);
                v->as.s.bytes = (char *) malloc((size_t) n + 1);
                if (!v->as.s.bytes) { fclose(fp); fprintf(stderr, "kai: out of memory\n"); exit(1); }
                size_t got = fread(v->as.s.bytes, 1, (size_t) n, fp);
                fclose(fp);
                v->as.s.bytes[got] = '\0';
                v->as.s.len = got;
                r = kai_variant_u(2, "Ok", 1, 0, (KaiVarSlot[]){{.ptr = v}});
            }
        }
    }
    if (path) kai_decref(path);
    return r;
}

static KaiValue *kai_core_write_file(KaiValue *path, KaiValue *content) {
    KaiValue *r = NULL;
    if (!path || path->tag != KAI_STR) {
        KaiValue *msg = kai_str("write_file: path is not a String");
        r = kai_variant_u(3, "Err", 1, 0, (KaiVarSlot[]){{.ptr = msg}});
    } else if (!content || content->tag != KAI_STR) {
        KaiValue *msg = kai_str("write_file: content is not a String");
        r = kai_variant_u(3, "Err", 1, 0, (KaiVarSlot[]){{.ptr = msg}});
    } else {
        char pbuf[KAI_PATH_BUF];
        size_t plen = path->as.s.len < sizeof(pbuf) - 1 ? path->as.s.len : sizeof(pbuf) - 1;
        memcpy(pbuf, path->as.s.bytes, plen);
        pbuf[plen] = '\0';
        FILE *fp = fopen(pbuf, "wb");
        if (!fp) {
            KaiValue *msg = kai_str("write_file: cannot open file");
            r = kai_variant_u(3, "Err", 1, 0, (KaiVarSlot[]){{.ptr = msg}});
        } else {
            size_t wrote = fwrite(content->as.s.bytes, 1, content->as.s.len, fp);
            int closed = fclose(fp) == 0;
            if (wrote != content->as.s.len || !closed) {
                KaiValue *msg = kai_str("write_file: short write");
                r = kai_variant_u(3, "Err", 1, 0, (KaiVarSlot[]){{.ptr = msg}});
            } else {
                KaiValue *u = kai_unit();
                r = kai_variant_u(2, "Ok", 1, 0, (KaiVarSlot[]){{.ptr = u}});
            }
        }
    }
    if (path)    kai_decref(path);
    if (content) kai_decref(content);
    return r;
}

/* ---------- core: chunked / streaming file io ----------
 *
 * Five primitives behind the new `File` ops `open_read` / `read_chunk` /
 * `open_write` / `write_chunk` / `close_file`. Unlike the bulk
 * `read_file` / `write_file` pair these keep an OS file descriptor open
 * across calls, so the carrier can pull a large
 * file chunk-by-chunk without materialising it. The handle is an opaque
 * `FileHandle` record `{ fd: Int }` — same shape as the net `Conn`.
 *
 * Error register is `Result[_, String]` (Ok first), mirroring
 * `read_file`. `read_chunk` returns `Ok("")` at EOF (the spec'd
 * sentinel), never an error. Each primitive consumes its KaiValue *
 * args linearly, decref'ing before building the result. */

/* Build a FileHandle record `{ fd }`. Field-name string matches the
 * kaikai-side `type FileHandle = { fd: Int }` decl
 * (builtin_filehandle_decl) — kai_op_field reads by strcmp, so any
 * pointer to a matching cstring works. */
static KaiValue *_kai_file_make_handle(int fd) {
    KaiValue *fd_kv = kai_int((int64_t) fd);
    KaiValue *fields[1] = { fd_kv };
    static const char *names[1] = { "fd" };
    return kai_record(1, fields, names);
}

/* Pull the `fd` slot out of a FileHandle record. Returns -1 when the
 * value is the wrong shape (caller returns an Err); v1 trusts the typer
 * to keep this honest. */
static int _kai_file_handle_fd(KaiValue *v) {
    if (!v || v->tag != KAI_RECORD) return -1;
    for (int i = 0; i < v->as.rec.n_fields; ++i) {
        if (v->as.rec.names[i] && strcmp(v->as.rec.names[i], "fd") == 0) {
            KaiValue *f = v->as.rec.fields[i];
            if (!f || f->tag != KAI_INT) return -1;
            return (int) f->as.i;
        }
    }
    return -1;
}

static KaiValue *_kai_file_err(const char *msg) {
    KaiValue *m = kai_str(msg);
    return kai_variant_u(3, "Err", 1, 0, (KaiVarSlot[]){{.ptr = m}});
}

static KaiValue *_kai_file_ok(KaiValue *payload) {
    return kai_variant_u(2, "Ok", 1, 0, (KaiVarSlot[]){{.ptr = payload}});
}

/* open_read(path) -> Result[FileHandle, String]. Opens `path` read-only
 * and hands back an owning FileHandle. */
static KaiValue *kai_core_file_open_read(KaiValue *path) {
    KaiValue *r = NULL;
    if (!path || path->tag != KAI_STR) {
        r = _kai_file_err("open_read: argument is not a String");
    } else {
        char pbuf[KAI_PATH_BUF];
        size_t plen = path->as.s.len < sizeof(pbuf) - 1 ? path->as.s.len : sizeof(pbuf) - 1;
        memcpy(pbuf, path->as.s.bytes, plen);
        pbuf[plen] = '\0';
        int fd = open(pbuf, O_RDONLY);
        if (fd < 0) r = _kai_file_err("open_read: cannot open file");
        else        r = _kai_file_ok(_kai_file_make_handle(fd));
    }
    if (path) kai_decref(path);
    return r;
}

/* read_chunk(h, max) -> Result[String, String]. Reads up to `max` bytes
 * from the handle's fd into a fresh String. `Ok("")` signals EOF. A
 * short read (fewer than `max` bytes, but more than zero) is normal and
 * returned as-is; the caller loops until it sees the empty string. */
static KaiValue *kai_core_file_read_chunk(KaiValue *h, KaiValue *max) {
    KaiValue *r = NULL;
    int fd = _kai_file_handle_fd(h);
    int64_t cap = (max && max->tag == KAI_INT) ? max->as.i : -1;
    if (fd < 0) {
        r = _kai_file_err("read_chunk: bad handle");
    } else if (cap < 0) {
        r = _kai_file_err("read_chunk: max is not a non-negative Int");
    } else if (cap == 0) {
        r = _kai_file_ok(kai_str(""));
    } else {
        char *buf = (char *) malloc((size_t) cap);
        if (!buf) { fprintf(stderr, "kai: out of memory\n"); exit(1); }
        ssize_t got;
        do { got = read(fd, buf, (size_t) cap); } while (got < 0 && errno == EINTR);
        if (got < 0) {
            free(buf);
            r = _kai_file_err("read_chunk: read failed");
        } else {
            KaiValue *v = kai_alloc(KAI_STR);
            v->as.s.len = (size_t) got;
            kai_heap_charge((size_t) got + 1);
            v->as.s.bytes = (char *) malloc((size_t) got + 1);
            if (!v->as.s.bytes) { free(buf); fprintf(stderr, "kai: out of memory\n"); exit(1); }
            memcpy(v->as.s.bytes, buf, (size_t) got);
            v->as.s.bytes[got] = '\0';
            free(buf);
            r = _kai_file_ok(v);
        }
    }
    if (h)   kai_decref(h);
    if (max) kai_decref(max);
    return r;
}

/* open_write(path) -> Result[FileHandle, String]. Opens `path` for
 * writing, creating it (mode 0644) and truncating any existing
 * contents, then hands back an owning FileHandle. */
static KaiValue *kai_core_file_open_write(KaiValue *path) {
    KaiValue *r = NULL;
    if (!path || path->tag != KAI_STR) {
        r = _kai_file_err("open_write: argument is not a String");
    } else {
        char pbuf[KAI_PATH_BUF];
        size_t plen = path->as.s.len < sizeof(pbuf) - 1 ? path->as.s.len : sizeof(pbuf) - 1;
        memcpy(pbuf, path->as.s.bytes, plen);
        pbuf[plen] = '\0';
        int fd = open(pbuf, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd < 0) r = _kai_file_err("open_write: cannot open file");
        else        r = _kai_file_ok(_kai_file_make_handle(fd));
    }
    if (path) kai_decref(path);
    return r;
}

/* write_chunk(h, data) -> Result[Unit, String]. Writes every byte of
 * `data` to the handle's fd, looping over partial writes. */
static KaiValue *kai_core_file_write_chunk(KaiValue *h, KaiValue *data) {
    KaiValue *r = NULL;
    int fd = _kai_file_handle_fd(h);
    if (fd < 0) {
        r = _kai_file_err("write_chunk: bad handle");
    } else if (!data || data->tag != KAI_STR) {
        r = _kai_file_err("write_chunk: data is not a String");
    } else {
        size_t total = data->as.s.len;
        size_t off = 0;
        int failed = 0;
        while (off < total) {
            ssize_t w = write(fd, data->as.s.bytes + off, total - off);
            if (w < 0) {
                if (errno == EINTR) continue;
                failed = 1;
                break;
            }
            off += (size_t) w;
        }
        if (failed) r = _kai_file_err("write_chunk: write failed");
        else        r = _kai_file_ok(kai_unit());
    }
    if (h)    kai_decref(h);
    if (data) kai_decref(data);
    return r;
}

/* close_file(h) -> Unit. Closes the underlying fd; a bad handle or a
 * close error is swallowed (there is no Result register on close — the
 * fd is gone either way). */
static KaiValue *kai_core_file_close(KaiValue *h) {
    int fd = _kai_file_handle_fd(h);
    if (fd >= 0) close(fd);
    if (h) kai_decref(h);
    return kai_unit();
}

/* file_exists / file_delete / file_rename. Each consumes
 * its String args linearly (kai_decref before allocating the result),
 * matching the core convention used by read_file/write_file above. */

static KaiValue *kai_core_file_rename(KaiValue *from, KaiValue *to) {
    KaiValue *r = NULL;
    if (!from || from->tag != KAI_STR) {
        KaiValue *msg = kai_str("file_rename: from is not a String");
        r = kai_variant_u(3, "Err", 1, 0, (KaiVarSlot[]){{.ptr = msg}});
    } else if (!to || to->tag != KAI_STR) {
        KaiValue *msg = kai_str("file_rename: to is not a String");
        r = kai_variant_u(3, "Err", 1, 0, (KaiVarSlot[]){{.ptr = msg}});
    } else {
        char fbuf[KAI_PATH_BUF];
        char tbuf[KAI_PATH_BUF];
        size_t flen = from->as.s.len < sizeof(fbuf) - 1 ? from->as.s.len : sizeof(fbuf) - 1;
        size_t tlen = to->as.s.len   < sizeof(tbuf) - 1 ? to->as.s.len   : sizeof(tbuf) - 1;
        memcpy(fbuf, from->as.s.bytes, flen); fbuf[flen] = '\0';
        memcpy(tbuf, to->as.s.bytes,   tlen); tbuf[tlen] = '\0';
        if (rename(fbuf, tbuf) == 0) {
            KaiValue *u = kai_unit();
            r = kai_variant_u(2, "Ok", 1, 0, (KaiVarSlot[]){{.ptr = u}});
        } else {
            KaiValue *msg = kai_str("file_rename: rename failed");
            r = kai_variant_u(3, "Err", 1, 0, (KaiVarSlot[]){{.ptr = msg}});
        }
    }
    if (from) kai_decref(from);
    if (to)   kai_decref(to);
    return r;
}

/* + Array[Byte] refactor (prereq for
 * #452): binary file IO. Operates on `Array[Byte]` so the buffer
 * lines up with BinSerialize post-#488 (O(1) reads, contiguous
 * storage). Both primitives consume their args linearly (kai_decref
 * before allocating the result), matching the convention used by the
 * text variants. */

/* directory ops on top of the `File` effect. Each consumes
 * its String args linearly (kai_decref before allocating the result),
 * mirroring the file_exists/_delete/_rename convention. POSIX only
 * (macOS + Linux). Return shapes:
 *
 *   dir_list_dir(path)    : [String]              — entries (no . / ..)
 *   dir_create_dir(path)  : Result[Unit, String]  — Ok first
 *   dir_remove_dir(path)  : Result[Unit, String]
 *   dir_walk(path)        : [String]              — files (not dirs),
 *                                                   depth-first; symlinks
 *                                                   are NOT followed in v1
 *
 * dir_list_dir returns the empty list on read errors (matching how
 * args() can be empty); use dir_create_dir / dir_remove_dir when an
 * explicit Result is wanted. */

static KaiValue *kai_core_read_line(void) {
    size_t cap = KAI_READ_BUF_INIT, n = 0;
    char *buf = (char *) malloc(cap);
    if (!buf) { fprintf(stderr, "kai: out of memory\n"); exit(1); }
    int ch;
    while ((ch = fgetc(stdin)) != EOF && ch != '\n') {
        if (n + 1 >= cap) { cap *= 2; buf = (char *) realloc(buf, cap); }
        buf[n++] = (char) ch;
    }
    if (ch == EOF && n == 0) {
        free(buf);
        KaiValue *msg = kai_str("read_line: end of input");
        return kai_variant_u(3, "Err", 1, 0, (KaiVarSlot[]){{.ptr = msg}});
    }
    KaiValue *s = kai_str_from_bytes(buf, n);
    free(buf);
    return kai_variant_u(2, "Ok", 1, 0, (KaiVarSlot[]){{.ptr = s}});
}

/* + byte-oriented stdin read. Reads up to `n` raw
 * bytes from stdin (including '\n') and returns them as a String.
 * On EOF the returned String is shorter than `n` — possibly empty.
 * Used by LSP-style framed protocols where the body length is known
 * up front and may contain newlines.
 *
 * R3 unification: this core entry and the `Stdin.read_bytes`
 * default handler both go through `read(STDIN_FILENO, …)` so that a
 * program mixing the two forms (flat `read_bytes(n)` and qualified
 * `Stdin.read_bytes(n)`) consumes the input stream byte-for-byte
 * without libc's stdio buffer in the middle. The flat core path
 * stays blocking (it predates the reactor and is reachable from
 * stage 0 binaries that have no fibers); the qualified handler
 * parks the fiber on EAGAIN. */
static KaiValue *kai_core_read_bytes(KaiValue *n) {
    int64_t want = 0;
    if (n && n->tag == KAI_INT && n->as.i > 0) want = n->as.i;
    if (n) kai_decref(n);
    if (want <= 0) return kai_str_from_bytes("", 0);
    char *buf = (char *) malloc((size_t) want);
    if (!buf) { fprintf(stderr, "kai: out of memory\n"); exit(1); }
    size_t got = 0;
    while (got < (size_t) want) {
        ssize_t r = read(STDIN_FILENO, buf + got, (size_t) want - got);
        if (r > 0) {
            got += (size_t) r;
        } else if (r == 0) {
            break;  /* EOF */
        } else if (errno == EINTR) {
            continue;
        } else if (errno == EAGAIN || errno == EWOULDBLOCK) {
            /* fd 0 is O_NONBLOCK because the R3 reactor handler
             * flipped it earlier in this process. The flat core
             * has no fiber to park; emulate blocking semantics by
             * polling until the fd is readable, then retry. */
            struct pollfd p = { STDIN_FILENO, POLLIN, 0 };
            int prc = poll(&p, 1, -1);
            if (prc < 0 && errno != EINTR) break;
            continue;
        } else {
            break;  /* I/O error — surface as short read */
        }
    }
    KaiValue *s = kai_str_from_bytes(buf, got);
    free(buf);
    return s;
}

/* ---------- core: parsing and string helpers ---------- */

/* m5.x flip Phase 3 closeout (Perceus Tier 2 audit, 2026-04-29):
 * the next 8 helpers consume their args linearly. Result computed
 * first, args decref'd before the constructor allocates. */
static KaiValue *kai_core_string_to_int(KaiValue *s) {
    int ok = 0;
    int64_t value = 0;
    if (s && s->tag == KAI_STR && s->as.s.len > 0 && s->as.s.len < 64) {
        char buf[64];
        memcpy(buf, s->as.s.bytes, s->as.s.len);
        buf[s->as.s.len] = '\0';
        char *end = NULL;
        errno = 0;
        long long v = strtoll(buf, &end, 10);
        if (end && *end == '\0' && end != buf && errno != ERANGE) {
            value = (int64_t) v;
            ok = 1;
        }
    }
    if (s) kai_decref(s);
    if (ok) {
        KaiValue *iv = kai_int(value);
        return kai_variant_u(0, "Some", 1, 0, (KaiVarSlot[]){{.ptr = iv}});
    }
    return kai_variant_u(1, "None", 0, 0, NULL);
}

static KaiValue *kai_core_string_to_real(KaiValue *s) {
    int ok = 0;
    double value = 0.0;
    if (s && s->tag == KAI_STR && s->as.s.len > 0 && s->as.s.len < 64) {
        char buf[64];
        memcpy(buf, s->as.s.bytes, s->as.s.len);
        buf[s->as.s.len] = '\0';
        char *end = NULL;
        double v = strtod(buf, &end);
        if (end && *end == '\0' && end != buf) {
            value = v;
            ok = 1;
        }
    }
    if (s) kai_decref(s);
    if (ok) {
        KaiValue *rv = kai_real(value);
        return kai_variant_u(0, "Some", 1, 0, (KaiVarSlot[]){{.ptr = rv}});
    }
    return kai_variant_u(1, "None", 0, 0, NULL);
}

static KaiValue *kai_core_char_at(KaiValue *s, KaiValue *i) {
    int ok = 0;
    uint32_t value = 0;
    if (s && s->tag == KAI_STR && i && i->tag == KAI_INT) {
        int64_t idx = i->as.i;
        if (idx >= 0 && (size_t) idx < s->as.s.len) {
            /* Byte-at semantics for now; multi-byte UTF-8 can return
             * surrogate-like codepoints once we need them. Stage 0
             * keeps it simple. */
            value = (uint32_t)(unsigned char) s->as.s.bytes[idx];
            ok = 1;
        }
    }
    if (s) kai_decref(s);
    if (i) kai_decref(i);
    if (ok) {
        KaiValue *cv = kai_char(value);
        return kai_variant_u(0, "Some", 1, 0, (KaiVarSlot[]){{.ptr = cv}});
    }
    return kai_variant_u(1, "None", 0, 0, NULL);
}

/* UTF-8 codepoint decode primitives. `string.chars()`,
 * `char_count`, `char_indices` are written in kaikai over these two:
 * walk the byte buffer advancing `off += string_cp_len(s, off)` and
 * read the codepoint with `string_cp_at(s, off)`. Keeping the decode
 * in C (one lead-byte classification per call) avoids a kaikai byte
 * loop that would box an Int per byte. Mirrors the lexer's
 * `decode_utf8_char` (stage0/parser.c) but lenient at the value level:
 * a malformed lead byte decodes to its raw byte value so a corrupt
 * buffer never traps here (the scalar-value invariant is enforced at
 * `int_to_char` / char-literal lexing, not on every decode). */
static int kai_utf8_seq_len(unsigned char b0) {
    if (b0 < 0x80)            return 1;
    if ((b0 & 0xE0) == 0xC0)  return 2;
    if ((b0 & 0xF0) == 0xE0)  return 3;
    if ((b0 & 0xF8) == 0xF0)  return 4;
    return 1;  /* malformed lead byte: consume one byte */
}

/* Byte-width (1..4) of the UTF-8 sequence starting at byte index `off`.
 * Returns 0 on out-of-range / wrong type so a kaikai walk terminates. */
static KaiValue *kai_core_string_cp_len(KaiValue *s, KaiValue *off) {
    int64_t w = 0;
    if (s && s->tag == KAI_STR && off && off->tag == KAI_INT) {
        int64_t i = off->as.i;
        if (i >= 0 && (size_t) i < s->as.s.len) {
            int seq = kai_utf8_seq_len((unsigned char) s->as.s.bytes[i]);
            /* Clamp to what is actually present so a truncated trailing
             * sequence still advances and the walk terminates. */
            size_t avail = s->as.s.len - (size_t) i;
            w = ((size_t) seq > avail) ? (int64_t) avail : (int64_t) seq;
        }
    }
    if (s)   kai_decref(s);
    if (off) kai_decref(off);
    return kai_int(w);
}

/* Decode the codepoint of the UTF-8 sequence starting at byte index
 * `off`. Returns -1 on out-of-range / wrong type. Continuation bytes
 * beyond the buffer are skipped (lenient, matches `string_cp_len`'s
 * clamp). */
static KaiValue *kai_core_string_cp_at(KaiValue *s, KaiValue *off) {
    int64_t cp = -1;
    if (s && s->tag == KAI_STR && off && off->tag == KAI_INT) {
        int64_t i = off->as.i;
        if (i >= 0 && (size_t) i < s->as.s.len) {
            const unsigned char *b = (const unsigned char *) s->as.s.bytes;
            size_t len = s->as.s.len;
            unsigned char b0 = b[i];
            if (b0 < 0x80) {
                cp = b0;
            } else {
                uint32_t v;
                int extra;
                if      ((b0 & 0xE0) == 0xC0) { v = b0 & 0x1F; extra = 1; }
                else if ((b0 & 0xF0) == 0xE0) { v = b0 & 0x0F; extra = 2; }
                else if ((b0 & 0xF8) == 0xF0) { v = b0 & 0x07; extra = 3; }
                else                          { v = b0; extra = 0; }
                size_t j = (size_t) i + 1;
                while (extra-- > 0 && j < len) {
                    v = (v << 6) | (b[j] & 0x3F);
                    j++;
                }
                /* Map non-scalar values (> U+10FFFF or surrogates) from
                 * malformed input to U+FFFD so a `chars()` walk never
                 * feeds a non-codepoint to `int_to_char`. */
                if (v > 0x10FFFF || (v >= 0xD800 && v <= 0xDFFF)) v = 0xFFFD;
                cp = (int64_t) v;
            }
        }
    }
    if (s)   kai_decref(s);
    if (off) kai_decref(off);
    return kai_int(cp);
}

static KaiValue *kai_core_string_split(KaiValue *s, KaiValue *sep) {
    KaiValue *acc;
    if (!s || s->tag != KAI_STR) {
        acc = kai_nil();
    } else if (!sep || sep->tag != KAI_STR || sep->as.s.len == 0) {
        /* No separator → singleton list with own copy of `s`. */
        acc = kai_cons(kai_str_from_bytes(s->as.s.bytes, s->as.s.len), kai_nil());
    } else {
        const char *p = s->as.s.bytes;
        size_t slen = s->as.s.len;
        const char *sp = sep->as.s.bytes;
        size_t seplen = sep->as.s.len;
        /* Collect pieces into a temp array then fold right into a cons list. */
        size_t cap = 8, n = 0;
        struct { const char *b; size_t l; } *pieces = malloc(cap * sizeof(*pieces));
        size_t i = 0;
        size_t last = 0;
        while (i + seplen <= slen) {
            if (memcmp(p + i, sp, seplen) == 0) {
                if (n == cap) { cap *= 2; pieces = realloc(pieces, cap * sizeof(*pieces)); }
                pieces[n].b = p + last;
                pieces[n].l = i - last;
                n++;
                i += seplen;
                last = i;
            } else {
                i++;
            }
        }
        if (n == cap) { cap *= 2; pieces = realloc(pieces, cap * sizeof(*pieces)); }
        pieces[n].b = p + last;
        pieces[n].l = slen - last;
        n++;
        acc = kai_nil();
        for (size_t k = n; k > 0;) {
            --k;
            acc = kai_cons(kai_str_from_bytes(pieces[k].b, pieces[k].l), acc);
        }
        free(pieces);
    }
    if (s) kai_decref(s);
    if (sep) kai_decref(sep);
    return acc;
}

static KaiValue *kai_core_string_slice(KaiValue *s, KaiValue *from, KaiValue *len) {
    KaiValue *r;
    if (!s || s->tag != KAI_STR) {
        r = kai_str("");
    } else {
        int64_t f = (from && from->tag == KAI_INT) ? from->as.i : 0;
        int64_t l = (len  && len->tag  == KAI_INT) ? len->as.i  : 0;
        if (f < 0) f = 0;
        if (l < 0) l = 0;
        if ((size_t) f > s->as.s.len) f = (int64_t) s->as.s.len;
        size_t avail = s->as.s.len - (size_t) f;
        size_t take  = ((size_t) l > avail) ? avail : (size_t) l;
        r = kai_str_from_bytes(s->as.s.bytes + f, take);
    }
    if (s)    kai_decref(s);
    if (from) kai_decref(from);
    if (len)  kai_decref(len);
    return r;
}

static KaiValue *kai_core_char_to_int(KaiValue *c) {
    int64_t value = (c && c->tag == KAI_CHAR) ? (int64_t) c->as.c : 0;
    if (c) kai_decref(c);
    return kai_int(value);
}

/* `int_to_char` carries the `Char` scalar-value invariant.
 * An argument outside 0..0x10FFFF, or in the surrogate range
 * U+D800..U+DFFF, is not a codepoint — panic (audited escape, Tier 1
 * #1) rather than build a garbage Char. Byte values 0..255 are all
 * valid scalar values and pass unchanged. */
static KaiValue *kai_core_int_to_char(KaiValue *n) {
    int64_t cp = (n && n->tag == KAI_INT) ? n->as.i : 0;
    if (n) kai_decref(n);
    if (cp < 0 || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) {
        char msg[96];
        snprintf(msg, sizeof msg,
                 "int_to_char: %lld is not a Unicode scalar value "
                 "(0..0x10FFFF excluding surrogates)", (long long) cp);
        kai_core_panic(kai_str(msg));
    }
    return kai_char((uint32_t) cp);
}

/* Build a 1-byte String holding the low 8 bits of `n`. Unlike
 * `"#{int_to_char(n)}"` interpolation, which routes through
 * `kai_to_string(KAI_CHAR)` + `Show for Char` and escape-renders any
 * byte outside ASCII [32,126] (and truncates NUL via `strlen`), this
 * builtin constructs the string via `kai_str_from_bytes` so every
 * value 0..255 round-trips byte-exact. Cache layer uses
 * it for the KAB2 binary on-disk format. Documented limitation
 * sidebar in `stdlib/protocols.kai` (BinSerialize String/Real ASCII-
 * only) closes once Phase A/B serdes routes through this. */
static KaiValue *kai_core_int_to_byte_string(KaiValue *n) {
    int64_t v = (n && n->tag == KAI_INT) ? n->as.i : 0;
    if (n) kai_decref(n);
    unsigned char b = (unsigned char) (v & 0xff);
    return kai_str_from_bytes((const char *) &b, 1);
}

/* Read one byte at index `i` of String `s`, returning it as an Int
 * 0..255. Returns -1 on out-of-bounds or wrong type. Faster than
 * `match char_at(s, i) { Some(c) -> char_to_int(c); None -> -1 }`
 * because it avoids the Option allocation + Char alloc + decref
 * chain (KAI_CHAR is cached for value < 128 but still hits a load
 * + tag check). The KAB2 cache decoder calls this ~1M times
 * per warm load; replacing Option-wrapped char_at cuts decoder wall
 * from ~0.26s to under 0.04s. */
static KaiValue *kai_core_string_byte_at_int(KaiValue *s, KaiValue *i) {
    int64_t v = -1;
    if (s && s->tag == KAI_STR && i && i->tag == KAI_INT) {
        int64_t idx = i->as.i;
        if (idx >= 0 && (size_t) idx < s->as.s.len) {
            v = (int64_t)(unsigned char) s->as.s.bytes[idx];
        }
    }
    if (s) kai_decref(s);
    if (i) kai_decref(i);
    return kai_int(v);
}

/* `string_hash(s)` — full-width 64-bit FNV-1a over the raw bytes, the
 * Hash protocol's String backend. Distinct from the
 * interning hash `kai_str_intern_hash` above, which bucket-truncates
 * with `& (BUCKETS-1)`; here we return the *whole* 64-bit digest cast
 * to int64_t. That cast can wrap negative — that is correct and
 * intended. The future HashMap normalises to a bucket via
 * `((h % n) + n) % n` (or `h & (n-1)` for power-of-two n); negativity
 * is HashMap's contract to absorb, not Hash's to mask. Done in C, not
 * a kaikai byte loop, because the kaikai loop would box an Int per
 * byte (one alloc + decref per character) — catastrophic for the hot
 * path a HashMap exercises. */
static KaiValue *kai_core_string_hash(KaiValue *s) {
    uint64_t h = 1469598103934665603ull;
    if (s && s->tag == KAI_STR) {
        const char *bytes = s->as.s.bytes;
        size_t len = s->as.s.len;
        for (size_t i = 0; i < len; i++) {
            h ^= (uint64_t) (uint8_t) bytes[i];
            h *= 1099511628211ull;
        }
    }
    if (s) kai_decref(s);
    return kai_int((int64_t) h);
}

/* `real_bits(r)` — reinterpret a double's IEEE-754 bit pattern as an
 * Int, the Hash protocol's Real backend. A bit-cast
 * rather than `int_of_real` truncation because truncation collapses
 * the fraction (1.5 and 1.9 would hash identically); the bit pattern
 * separates every distinct double. Note +0.0 and -0.0 have different
 * bit patterns (and NaN payloads vary) — acceptable for a hash, since
 * Hash↔Eq consistency on Real is the caller's concern, not ours. */
static KaiValue *kai_core_real_bits(KaiValue *v) {
    uint64_t bits = 0;
    if (v && v->tag == KAI_REAL) {
        double r = v->as.r;
        memcpy(&bits, &r, sizeof(bits));
    }
    if (v) kai_decref(v);
    return kai_int((int64_t) bits);
}

static KaiValue *kai_core_string_contains(KaiValue *s, KaiValue *sub) {
    int yes = 0;
    if (s && s->tag == KAI_STR && sub && sub->tag == KAI_STR) {
        if (sub->as.s.len == 0) {
            yes = 1;
        } else if (sub->as.s.len <= s->as.s.len) {
            for (size_t i = 0; i + sub->as.s.len <= s->as.s.len; ++i) {
                if (memcmp(s->as.s.bytes + i, sub->as.s.bytes, sub->as.s.len) == 0) {
                    yes = 1;
                    break;
                }
            }
        }
    }
    if (s)   kai_decref(s);
    if (sub) kai_decref(sub);
    return kai_bool(yes);
}

/* ---------- core thunks for first-class function refs ---------- */

static KaiValue *_kai_core_print_thunk(KaiValue *s, KaiValue **a, int n)          { (void) s; (void) n; return kai_core_print(a[0]); }
static KaiValue *_kai_core_eprint_thunk(KaiValue *s, KaiValue **a, int n)         { (void) s; (void) n; return kai_core_eprint(a[0]); }
static KaiValue *_kai_core_write_stdout_thunk(KaiValue *s, KaiValue **a, int n)   { (void) s; (void) n; return kai_core_write_stdout(a[0]); }
static KaiValue *_kai_core_panic_thunk(KaiValue *s, KaiValue **a, int n)          { (void) s; (void) n; return kai_core_panic(a[0]); }
static KaiValue *_kai_core_exit_thunk(KaiValue *s, KaiValue **a, int n)           { (void) s; (void) n; return kai_core_exit(a[0]); }
static KaiValue *_kai_core_int_to_string_thunk(KaiValue *s, KaiValue **a, int n)  { (void) s; (void) n; return kai_core_int_to_string(a[0]); }
static KaiValue *_kai_core_real_to_string_thunk(KaiValue *s, KaiValue **a, int n) { (void) s; (void) n; return kai_core_real_to_string(a[0]); }
static KaiValue *_kai_core_int_to_real_thunk(KaiValue *s, KaiValue **a, int n)    { (void) s; (void) n; return kai_core_int_to_real(a[0]); }
static KaiValue *_kai_core_real_to_int_thunk(KaiValue *s, KaiValue **a, int n)    { (void) s; (void) n; return kai_core_real_to_int(a[0]); }
static KaiValue *_kai_core_real_sqrt_thunk(KaiValue *s, KaiValue **a, int n)      { (void) s; (void) n; return kai_core_real_sqrt(a[0]); }
static KaiValue *_kai_core_real_cbrt_thunk(KaiValue *s, KaiValue **a, int n)      { (void) s; (void) n; return kai_core_real_cbrt(a[0]); }
static KaiValue *_kai_core_real_exp_thunk(KaiValue *s, KaiValue **a, int n)       { (void) s; (void) n; return kai_core_real_exp(a[0]); }
static KaiValue *_kai_core_real_log_thunk(KaiValue *s, KaiValue **a, int n)       { (void) s; (void) n; return kai_core_real_log(a[0]); }
static KaiValue *_kai_core_real_log2_thunk(KaiValue *s, KaiValue **a, int n)      { (void) s; (void) n; return kai_core_real_log2(a[0]); }
static KaiValue *_kai_core_real_log10_thunk(KaiValue *s, KaiValue **a, int n)     { (void) s; (void) n; return kai_core_real_log10(a[0]); }
static KaiValue *_kai_core_real_sin_thunk(KaiValue *s, KaiValue **a, int n)       { (void) s; (void) n; return kai_core_real_sin(a[0]); }
static KaiValue *_kai_core_real_cos_thunk(KaiValue *s, KaiValue **a, int n)       { (void) s; (void) n; return kai_core_real_cos(a[0]); }
static KaiValue *_kai_core_real_tan_thunk(KaiValue *s, KaiValue **a, int n)       { (void) s; (void) n; return kai_core_real_tan(a[0]); }
static KaiValue *_kai_core_real_asin_thunk(KaiValue *s, KaiValue **a, int n)      { (void) s; (void) n; return kai_core_real_asin(a[0]); }
static KaiValue *_kai_core_real_acos_thunk(KaiValue *s, KaiValue **a, int n)      { (void) s; (void) n; return kai_core_real_acos(a[0]); }
static KaiValue *_kai_core_real_atan_thunk(KaiValue *s, KaiValue **a, int n)      { (void) s; (void) n; return kai_core_real_atan(a[0]); }
static KaiValue *_kai_core_real_sinh_thunk(KaiValue *s, KaiValue **a, int n)      { (void) s; (void) n; return kai_core_real_sinh(a[0]); }
static KaiValue *_kai_core_real_cosh_thunk(KaiValue *s, KaiValue **a, int n)      { (void) s; (void) n; return kai_core_real_cosh(a[0]); }
static KaiValue *_kai_core_real_tanh_thunk(KaiValue *s, KaiValue **a, int n)      { (void) s; (void) n; return kai_core_real_tanh(a[0]); }
static KaiValue *_kai_core_real_signum_thunk(KaiValue *s, KaiValue **a, int n)    { (void) s; (void) n; return kai_core_real_signum(a[0]); }
static KaiValue *_kai_core_real_is_nan_thunk(KaiValue *s, KaiValue **a, int n)    { (void) s; (void) n; return kai_core_real_is_nan(a[0]); }
static KaiValue *_kai_core_real_is_inf_thunk(KaiValue *s, KaiValue **a, int n)    { (void) s; (void) n; return kai_core_real_is_inf(a[0]); }
static KaiValue *_kai_core_real_pow_thunk(KaiValue *s, KaiValue **a, int n)       { (void) s; (void) n; return kai_core_real_pow(a[0], a[1]); }
static KaiValue *_kai_core_real_atan2_thunk(KaiValue *s, KaiValue **a, int n)     { (void) s; (void) n; return kai_core_real_atan2(a[0], a[1]); }
static KaiValue *_kai_core_real_rem_thunk(KaiValue *s, KaiValue **a, int n)       { (void) s; (void) n; return kai_core_real_rem(a[0], a[1]); }
static KaiValue *_kai_core_string_length_thunk(KaiValue *s, KaiValue **a, int n)  { (void) s; (void) n; return kai_core_string_length(a[0]); }
static KaiValue *_kai_core_string_concat_thunk(KaiValue *s, KaiValue **a, int n)  { (void) s; (void) n; return kai_core_string_concat(a[0], a[1]); }
static KaiValue *_kai_core_string_concat_all_thunk(KaiValue *s, KaiValue **a, int n) { (void) s; (void) n; return kai_core_string_concat_all(a[0]); }
static KaiValue *_kai_core_string_join_thunk(KaiValue *s, KaiValue **a, int n)   { (void) s; (void) n; return kai_core_string_join(a[0], a[1]); }
static KaiValue *_kai_core_array_make_thunk(KaiValue *s, KaiValue **a, int n)    { (void) s; (void) n; return kai_core_array_make(a[0], a[1]); }
static KaiValue *_kai_core_array_length_thunk(KaiValue *s, KaiValue **a, int n)  { (void) s; (void) n; return kai_core_array_length(a[0]); }
static KaiValue *_kai_core_array_get_thunk(KaiValue *s, KaiValue **a, int n)     { (void) s; (void) n; return kai_core_array_get(a[0], a[1]); }
static KaiValue *_kai_core_array_set_thunk(KaiValue *s, KaiValue **a, int n)     { (void) s; (void) n; return kai_core_array_set(a[0], a[1], a[2]); }
static KaiValue *_kai_core_array_grow_thunk(KaiValue *s, KaiValue **a, int n)    { (void) s; (void) n; return kai_core_array_grow(a[0], a[1], a[2]); }
static KaiValue *_kai_core_list_length_thunk(KaiValue *s, KaiValue **a, int n)    { (void) s; (void) n; return kai_core_list_length(a[0]); }
static KaiValue *_kai_core_list_append_thunk(KaiValue *s, KaiValue **a, int n)    { (void) s; (void) n; return kai_core_list_append(a[0], a[1]); }
static KaiValue *_kai_core_list_reverse_thunk(KaiValue *s, KaiValue **a, int n)   { (void) s; (void) n; return kai_core_list_reverse(a[0]); }
static KaiValue *_kai_core_map_thunk(KaiValue *s, KaiValue **a, int n)            { (void) s; (void) n; return kai_core_map(a[0], a[1]); }
static KaiValue *_kai_core_flat_map_thunk(KaiValue *s, KaiValue **a, int n)       { (void) s; (void) n; return kai_core_flat_map(a[0], a[1]); }
static KaiValue *_kai_core_filter_thunk(KaiValue *s, KaiValue **a, int n)         { (void) s; (void) n; return kai_core_filter(a[0], a[1]); }
static KaiValue *_kai_core_reduce_thunk(KaiValue *s, KaiValue **a, int n)         { (void) s; (void) n; return kai_core_reduce(a[0], a[1], a[2]); }
static KaiValue *_kai_core_each_thunk(KaiValue *s, KaiValue **a, int n)           { (void) s; (void) n; return kai_core_each(a[0], a[1]); }
static KaiValue *_kai_core_args_thunk(KaiValue *s, KaiValue **a, int n)           { (void) s; (void) a; (void) n; return kai_core_args(); }
static KaiValue *_kai_core_stdlib_path_thunk(KaiValue *s, KaiValue **a, int n)    { (void) s; (void) a; (void) n; return kai_core_stdlib_path(); }
static KaiValue *_kai_core_abspath_thunk(KaiValue *s, KaiValue **a, int n)        { (void) s; (void) n; return kai_core_abspath(a[0]); }
static KaiValue *_kai_core_read_file_thunk(KaiValue *s, KaiValue **a, int n)      { (void) s; (void) n; return kai_core_read_file(a[0]); }
static KaiValue *_kai_core_write_file_thunk(KaiValue *s, KaiValue **a, int n)     { (void) s; (void) n; return kai_core_write_file(a[0], a[1]); }
static KaiValue *_kai_core_file_rename_thunk(KaiValue *s, KaiValue **a, int n)    { (void) s; (void) n; return kai_core_file_rename(a[0], a[1]); }
static KaiValue *_kai_core_read_line_thunk(KaiValue *s, KaiValue **a, int n)      { (void) s; (void) a; (void) n; return kai_core_read_line(); }
static KaiValue *_kai_core_read_bytes_thunk(KaiValue *s, KaiValue **a, int n)     { (void) s; (void) n; return kai_core_read_bytes(a[0]); }
static KaiValue *_kai_core_string_to_int_thunk(KaiValue *s, KaiValue **a, int n)  { (void) s; (void) n; return kai_core_string_to_int(a[0]); }
static KaiValue *_kai_core_string_to_real_thunk(KaiValue *s, KaiValue **a, int n) { (void) s; (void) n; return kai_core_string_to_real(a[0]); }
static KaiValue *_kai_core_char_at_thunk(KaiValue *s, KaiValue **a, int n)        { (void) s; (void) n; return kai_core_char_at(a[0], a[1]); }
static KaiValue *_kai_core_string_split_thunk(KaiValue *s, KaiValue **a, int n)   { (void) s; (void) n; return kai_core_string_split(a[0], a[1]); }
static KaiValue *_kai_core_string_contains_thunk(KaiValue *s, KaiValue **a, int n){ (void) s; (void) n; return kai_core_string_contains(a[0], a[1]); }
static KaiValue *_kai_core_string_slice_thunk(KaiValue *s, KaiValue **a, int n)   { (void) s; (void) n; return kai_core_string_slice(a[0], a[1], a[2]); }
static KaiValue *_kai_core_char_to_int_thunk(KaiValue *s, KaiValue **a, int n)    { (void) s; (void) n; return kai_core_char_to_int(a[0]); }
static KaiValue *_kai_core_int_to_char_thunk(KaiValue *s, KaiValue **a, int n)    { (void) s; (void) n; return kai_core_int_to_char(a[0]); }
static KaiValue *_kai_core_int_to_byte_string_thunk(KaiValue *s, KaiValue **a, int n) { (void) s; (void) n; return kai_core_int_to_byte_string(a[0]); }
static KaiValue *_kai_core_string_byte_at_int_thunk(KaiValue *s, KaiValue **a, int n) { (void) s; (void) n; return kai_core_string_byte_at_int(a[0], a[1]); }
static KaiValue *_kai_core_string_cp_at_thunk(KaiValue *s, KaiValue **a, int n)  { (void) s; (void) n; return kai_core_string_cp_at(a[0], a[1]); }
static KaiValue *_kai_core_string_cp_len_thunk(KaiValue *s, KaiValue **a, int n) { (void) s; (void) n; return kai_core_string_cp_len(a[0], a[1]); }
static KaiValue *_kai_core_string_hash_thunk(KaiValue *s, KaiValue **a, int n) { (void) s; (void) n; return kai_core_string_hash(a[0]); }
static KaiValue *_kai_core_real_bits_thunk(KaiValue *s, KaiValue **a, int n) { (void) s; (void) n; return kai_core_real_bits(a[0]); }

/* ---------- test harness hooks (used by --test runs) ---------- */

static int         kai_test_count_total  = 0;
static int         kai_test_count_passed = 0;
static const char *kai_test_current      = NULL;
static jmp_buf     kai_test_jmp;
static int         kai_test_in_progress  = 0;

static void kai_test_begin(const char *desc) {
    kai_test_count_total++;
    kai_test_current = desc;
}

static void kai_test_pass(void) {
    kai_test_count_passed++;
    fprintf(stderr, "  ok   %s\n", kai_test_current ? kai_test_current : "");
}

static void kai_test_fail(const char *desc, const char *msg) {
    fprintf(stderr, "  FAIL %s : %s\n",
            desc ? desc : "",
            msg  ? msg  : "assertion failed");
}

static int kai_test_summary(void) {
    fprintf(stderr, "\n%d/%d tests passed\n",
            kai_test_count_passed, kai_test_count_total);
    return (kai_test_count_passed == kai_test_count_total) ? 0 : 1;
}

/* ---------- bench harness hooks (used by --bench runs) ----------
 * bench v1.x: per-iteration timings collected into a
 * sample buffer; on finalize we sort and report median + MAD + mean
 * + range. The emitted bench wrapper runs KAI_BENCH_WARMUP untimed
 * iterations first to take JIT/cache effects out of the timed
 * window, then KAI_BENCH_ITERS timed iterations. Both knobs read
 * from getenv() at startup so the user can override without
 * recompiling. KAI_BENCH_ITERS_DEFAULT is the compile-time fallback.
 *
 * Selfhost-bench (the compiler measuring itself) deferred to v1.y;
 * see for the split plan.
 */

#define KAI_BENCH_ITERS_DEFAULT  1000
#define KAI_BENCH_WARMUP_DEFAULT 50

static int kai_bench_count_total = 0;

static int kai_bench_iters_cached = -1;
static int kai_bench_warmup_cached = -1;

/* Per-bench sample buffer. One bench at a time runs to completion
   before the next one starts (the emitted main calls them in
   sequence), so a single shared buffer is enough — we just realloc
   it lazily to the high-water mark. */
static long long *kai_bench_samples = NULL;
static int kai_bench_samples_cap = 0;

/* ---------- check harness hooks (used by --check runs) ----------
 * check v1: property-based testing. Each `check "..."
 * [with p: T, ...] { body }` block is executed KAI_CHECK_ITERS
 * times. Each iteration generates random values for the with-clause
 * params via kai_arbitrary_<T>() and runs the body. The body must
 * produce a Bool — true means the property held for that input,
 * false records a counterexample and exits early.
 *
 * v1 reports the FIRST counterexample only (no shrinking). Shrinking
 * + median-based outlier-counterexample selection deferred to v1.x;
 * protocol-based generators (impl Arbitrary for T) deferred to v2
 * post-protocols maturity.
 */

#define KAI_CHECK_ITERS 100

static int kai_check_count_total = 0;
static int kai_check_count_passed = 0;
static const char *kai_check_current_desc = NULL;

#define KAI_CHECK_CX_BUF 1024
static char kai_check_cx_buf[KAI_CHECK_CX_BUF];
static size_t kai_check_cx_len = 0;

/* xorshift64* PRNG. Seeded once per process with a constant so
   counterexample reports are reproducible run-to-run; reseed via
   KAI_CHECK_SEED env var lands in v1.x. */
static uint64_t kai_check_seed = 0xC0DECAFE12345678ULL;

static uint64_t kai_check_rand_u64(void) {
    kai_check_seed ^= kai_check_seed >> 12;
    kai_check_seed ^= kai_check_seed << 25;
    kai_check_seed ^= kai_check_seed >> 27;
    return kai_check_seed * 0x2545F4914F6CDD1DULL;
}

/* Intrinsic generators. Each returns a fresh
   KaiValue * with rc=1 ready for the body to consume or drop. The
   ranges are kept small so counterexamples are human-readable
   (Int in [-50, 50], String len in [0, 10], list len in [0, 7]). */

static KaiValue *kai_arbitrary_int(void) {
    int64_t r = (int64_t)(kai_check_rand_u64() % 101) - 50;
    return kai_int(r);
}

static KaiValue *kai_arbitrary_bool(void) {
    return kai_bool((int)(kai_check_rand_u64() & 1));
}

static KaiValue *kai_arbitrary_char(void) {
    /* printable ASCII ('!' .. '~') */
    uint32_t c = (uint32_t)(0x21 + (kai_check_rand_u64() % 0x5E));
    return kai_char(c);
}

static KaiValue *kai_arbitrary_string(void) {
    int len = (int)(kai_check_rand_u64() % 11);
    char buf[16];
    for (int i = 0; i < len; i++) {
        buf[i] = (char)(0x21 + (kai_check_rand_u64() % 0x5E));
    }
    return kai_str_from_bytes(buf, (size_t) len);
}

/* List generators by element kind. v1 supports primitive elements
   only. Structural sum/record/list-of-non-primitive lands in v1.x
   together with the typer-side derivation. */
#define KAI_DEFINE_ARBITRARY_LIST(NAME, ELEM)                          \
    static KaiValue *NAME(void) {                                      \
        int len = (int)(kai_check_rand_u64() % 8);                     \
        KaiValue *acc = kai_nil();                                     \
        for (int i = 0; i < len; i++) acc = kai_cons(ELEM(), acc);     \
        return acc;                                                    \
    }
KAI_DEFINE_ARBITRARY_LIST(kai_arbitrary_list_int,    kai_arbitrary_int)
KAI_DEFINE_ARBITRARY_LIST(kai_arbitrary_list_bool,   kai_arbitrary_bool)
KAI_DEFINE_ARBITRARY_LIST(kai_arbitrary_list_char,   kai_arbitrary_char)
KAI_DEFINE_ARBITRARY_LIST(kai_arbitrary_list_string, kai_arbitrary_string)
#undef KAI_DEFINE_ARBITRARY_LIST

/* ---------- shrinkers ---------------------------------
 * Each kai_shrink_<T>(v) returns a NEW KaiValue* (rc=1) that is one
 * greedy step closer to the canonical minimum, or NULL when no smaller
 * candidate exists. Callers own both the input (untouched, still must
 * be decref'd by the caller as before) and the returned value.
 *
 * Strategy is greedy and per-type:
 *   Int    : halve toward 0 (sign-preserving).
 *   Bool   : true → false; false → NULL.
 *   Char   : bisect toward 'a'; if c == 'a' then NULL.
 *   String : delete first byte; else if non-empty, shrink first non-'a'
 *            byte toward 'a'; else NULL.
 *   List   : delete head element; else shrink first element via the
 *            per-T element shrinker; else NULL.
 *
 * Greedy means each step produces ONE candidate; the runner accepts it
 * only if the predicate still fails. If accepted the runner shrinks
 * again from the new candidate; if rejected the runner asks for the
 * NEXT alternative — encoded by re-calling the shrinker on the same
 * input, which is fine because each shrinker is deterministic and the
 * runner falls through to a different param after one rejection (the
 * only branch we care about for v1.x; integrated multi-strategy
 * backtracking is post-1.0 per #438 out-of-scope). */

/* List shrinker factory. Two strategies:
   A) drop head — biggest single reduction, collapses toward nil.
   B) elem shrink — walks the spine looking for the FIRST element
      that still has a smaller form via ELEM_SHRINK and rebuilds the
      list with that one element replaced. Returns NULL if every
      element is at its own minimum.
   The walk-and-replace pattern gives strategy B a deterministic
   linear sweep across the full list, not just the head, so e.g.
   [0, -30] still has a productive shrink (rebuild to [0, -15]). */
#define KAI_DEFINE_SHRINK_LIST(NAME, ELEM_SHRINK)                          \
    static KaiValue *NAME(KaiValue *v) {                                   \
        if (!v) return NULL;                                               \
        if (v->tag == KAI_NIL) return NULL;                                \
        if (v->tag != KAI_CONS) return NULL;                               \
        KaiValue *tail = v->as.cons.tail;                                  \
        kai_incref(tail);                                                  \
        return tail;                                                       \
    }                                                                      \
    /* Rebuild prefix (in reverse) onto a new tail. Helper for strategy B. \
       Each element in `rev_prefix` is a borrowed pointer and is incref'd  \
       as it lands in the new spine; the new spine takes ownership of the  \
       passed-in `tail` (no extra incref). */                              \
    static KaiValue *NAME##_rebuild(KaiValue **rev_prefix, int n,          \
                                    KaiValue *tail) {                      \
        KaiValue *acc = tail;                                              \
        for (int i = 0; i < n; i++) {                                      \
            KaiValue *h = rev_prefix[i];                                   \
            kai_incref(h);                                                 \
            acc = kai_cons(h, acc);                                        \
        }                                                                  \
        return acc;                                                        \
    }                                                                      \
    static KaiValue *NAME##_head(KaiValue *v) {                            \
        if (!v || v->tag != KAI_CONS) return NULL;                         \
        /* First pass: walk to find the first shrinkable element. */       \
        KaiValue *prefix[64];                                              \
        int prefix_n = 0;                                                  \
        KaiValue *cur = v;                                                 \
        while (cur != NULL && cur->tag == KAI_CONS) {                      \
            KaiValue *h = cur->as.cons.head;                               \
            KaiValue *h2 = ELEM_SHRINK(h);                                 \
            if (h2 != NULL) {                                              \
                /* Build new list: h2 :: cur->tail (incref'd) prepended    \
                   by the walked prefix in reverse. */                     \
                KaiValue *new_tail = cur->as.cons.tail;                    \
                kai_incref(new_tail);                                      \
                KaiValue *acc = kai_cons(h2, new_tail);                    \
                acc = NAME##_rebuild(prefix, prefix_n, acc);               \
                return acc;                                                \
            }                                                              \
            if (prefix_n >= 64) return NULL; /* bound spine walk */         \
            prefix[prefix_n++] = h;                                        \
            cur = cur->as.cons.tail;                                       \
        }                                                                  \
        return NULL;                                                       \
    }
#undef KAI_DEFINE_SHRINK_LIST

/* Per-process shrink-iteration cap. KAI_CHECK_SHRINK_ITERS in the env
   overrides; default 200 per #438. Read once and memoised so we don't
   pay getenv cost per shrink step. */
#define KAI_CHECK_SHRINK_ITERS_DEFAULT 200
static int kai_check_shrink_iters_cached = -1;

/* Counterexample-buffer side channel for shrinking. When a failure
   triggers shrinking, the runner first snapshots the original cx
   buffer here so the final report can show "<orig> shrunk to <min>".
   Bounded by the same KAI_CHECK_CX_BUF cap as the live buffer. */
static char kai_check_orig_cx_buf[KAI_CHECK_CX_BUF];
static int  kai_check_has_orig_cx = 0;

/* Runtime-aware assert: called from every emitted `assert`. Inside an
   active test (kai_test_in_progress) it prints a failure and longjmps
   back to the test harness so the next test can run. Otherwise it
   aborts the process via kai_core_panic, matching stage 0's
   non-test-mode behaviour. */
static void kai_assert_check(KaiValue *cond, const char *msg) {
    int ok = kai_op_truthy(cond);
    kai_decref(cond);
    if (ok) return;
    if (kai_test_in_progress) {
        kai_test_fail(kai_test_current, msg ? msg : "assertion failed");
        longjmp(kai_test_jmp, 1);
    } else {
        kai_core_panic(kai_str(msg ? msg : "assertion failed"));
    }
}

/* =================================================================
 * Effects: handler-stack runtime
 * =================================================================
 *
 * Per docs/effects-impl.md §*Handler-stack runtime*. Each fiber
 * owns a stack of Evidence nodes; m7a operates with a single
 * implicit fiber (kai_main_fiber), but the layout is per-fiber so
 * m8's real scheduler can introduce fibers without refactoring
 * this part of the runtime.
 *
 * The Evidence node itself is intentionally untyped on the
 * `handler` slot: each effect's compiled `Ev<Eff>` struct lives
 * elsewhere; the call site casts back to *Ev<Eff> at the point
 * where the effect name is statically known.
 *
 * m7a #6 will wire `handle { ... } with Eff { ... }` lowering to
 * call kai_evidence_push / kai_evidence_pop, and `Eff.op(args)` to
 * call kai_evidence_lookup.
 */

/* m7a #6a: handler-id stamped onto each EvE struct at handle entry,
 * and copied into the continuation closure for one-shot diagnostics
 * (Doc C §*resume representation*). The id is cosmetic — the
 * status byte in the continuation is the real one-shot check.
 * Monotonic + unique-per-process is enough for v1; m8 may revisit
 * if cross-fiber id collisions become a debugging concern. */
typedef unsigned long long KaiHandlerId;

static KaiHandlerId kai_next_handler_id = 1;

/* m7a #6d: continuation closure, stack-allocated at every op call
 * site (Doc C §*resume representation* one-shot path). `status` is
 * the one-shot check: the first call to `resume` flips it from
 * UNRESUMED to RESUMED, the second call aborts with a runtime
 * diagnostic. `fn` + `env` together name the rest of the
 * computation; m7a #6d ships only the identity continuation
 * (kai_cont_identity), so resume is effectively a tail return of
 * its argument. The full CPS reification (the rest of the caller's
 * body as a separately emitted function) is a later milestone. */
typedef enum {
    KAI_CONT_UNRESUMED = 0,
    KAI_CONT_RESUMED   = 1
} KaiContStatus;

typedef struct KaiCont KaiCont;
struct KaiCont {
    KaiContStatus  status;
    void          *env;
    KaiValue     *(*fn)(void *env, KaiValue *v);
    KaiHandlerId   handler_id;
};

/* Identity continuation: returns its argument unchanged. Until the
 * CPS transform reifies the rest of the caller's body, every op
 * call site uses this as the resume target — so the one-shot check
 * is observable but the continuation is functionally a no-op. */
static KaiValue *kai_cont_identity(void *env, KaiValue *v) {
    (void) env;
    return v;
}

static void kai_cont_init_identity(KaiCont *k, KaiHandlerId hid) {
    k->status     = KAI_CONT_UNRESUMED;
    k->env        = NULL;
    k->fn         = &kai_cont_identity;
    k->handler_id = hid;
}

/* Surface `resume(v)` lowers to this. The check + flip + tail call
 * all happen here; the clause body sees a single function call. */
static KaiValue *kai_cont_resume(KaiCont *k, KaiValue *v) {
    if (k->status != KAI_CONT_UNRESUMED) {
        fprintf(stderr,
            "kai: continuation resumed twice (handler #%llu)\n",
            (unsigned long long) k->handler_id);
        exit(1);
    }
    k->status = KAI_CONT_RESUMED;
    return k->fn(k->env, v);
}

/* Env write side + full block enumeration. POSIX
 * `setenv(name, value, 1)` copies its arguments into libc-owned
 * storage on both glibc and Apple libc, so the local stack buffers
 * here are safe to release on return — no buffer-ownership leak
 * across the FFI boundary. Errors lift `strerror(errno)` into a
 * fresh `Err(String)`. `vars()` walks the POSIX `environ` array,
 * splitting each `KEY=VALUE` entry into a `Pair { fst, snd }` so
 * the surface type lines up with `[(String, String)]`. */
extern char **environ;

/* m7a #7: default File handlers. Each reuses the core helper —
 * which already produces `Result[T, String]` shapes per Doc B
 * §`File` error model — but routes the call through the Phase R1
 * reactor's file-pool worker so the blocking `fopen`
 * / `fread` / `fwrite` syscall runs off the scheduler thread.
 * Other fibers therefore make forward progress while one is mid
 * file op.
 *
 * Each `_arg` struct lives on the calling fiber's stack for the
 * lifetime of the work; the `_thunk` runs on a pool worker thread
 * and returns the KaiValue * the core produced. */
typedef struct {
    KaiValue *path;
} KaiFileReadFileArg;
static KaiValue *_kai_file_read_file_thunk(void *arg) {
    KaiFileReadFileArg *a = (KaiFileReadFileArg *) arg;
    return kai_core_read_file(a->path);
}

typedef struct {
    KaiValue *path;
    KaiValue *contents;
} KaiFileWriteFileArg;
static KaiValue *_kai_file_write_file_thunk(void *arg) {
    KaiFileWriteFileArg *a = (KaiFileWriteFileArg *) arg;
    return kai_core_write_file(a->path, a->contents);
}

/* Phase 1: default handlers for the five chunked `File`
 * ops. Each offloads its blocking syscall to the R1 pool worker and
 * parks the fiber, identical to read_file/write_file above — regular
 * files are not epoll-pollable, so the pool is the readiness path. The
 * `_arg` struct lives on the fiber stack for the duration of the work;
 * the `_thunk` runs on a pool thread and returns the core's value. */
typedef struct { KaiValue *path; } KaiFileOpenArg;
static KaiValue *_kai_file_open_read_thunk(void *arg) {
    return kai_core_file_open_read(((KaiFileOpenArg *) arg)->path);
}

typedef struct { KaiValue *h; KaiValue *max; } KaiFileReadChunkArg;
static KaiValue *_kai_file_read_chunk_thunk(void *arg) {
    KaiFileReadChunkArg *a = (KaiFileReadChunkArg *) arg;
    return kai_core_file_read_chunk(a->h, a->max);
}

static KaiValue *_kai_file_open_write_thunk(void *arg) {
    return kai_core_file_open_write(((KaiFileOpenArg *) arg)->path);
}

typedef struct { KaiValue *h; KaiValue *data; } KaiFileWriteChunkArg;
static KaiValue *_kai_file_write_chunk_thunk(void *arg) {
    KaiFileWriteChunkArg *a = (KaiFileWriteChunkArg *) arg;
    return kai_core_file_write_chunk(a->h, a->data);
}

typedef struct { KaiValue *h; } KaiFileCloseArg;
static KaiValue *_kai_file_close_thunk(void *arg) {
    return kai_core_file_close(((KaiFileCloseArg *) arg)->h);
}

/* Default Random handler — PCG32 (M.E.O'Neill 2014). Per-process
 * shared state, seeded once on first use from time(NULL). Doc B
 * §`Random` specifies seeding from SecureRandom; that is deferred
 * until SecureRandom lands. Non-cryptographic by design — for
 * games, simulations, sampling, fixtures. */
static uint64_t _kai_pcg_state  = 0x853c49e6748fea9bULL;
static uint64_t _kai_pcg_inc    = 0xda3e39cb94b95bdbULL;
static int      _kai_pcg_seeded = 0;

/* =================================================================
 * NetTcp default handler (net-tcp-v1)
 * =================================================================
 *
 * Spec: docs/effects-stdlib.md §`NetTcp`. Six ops, all blocking in
 * v1. Maps directly to POSIX sockets via libc — same FFI-to-libc
 * pattern as the File / Random defaults above. Errors return
 * `Err(strerror(errno))`; success wraps the handle in a record
 * matching the surface types declared by the compiler:
 *
 *   Conn      = { fd: Int }
 *   Listener  = { fd: Int, port: Int }
 *
 * The `port` slot on Listener carries the kernel-assigned port back
 * to the caller (the `bind(port=0)` use case). It is populated by
 * the listen op via getsockname; ordinary `bind(port=N)` callers
 * see the same N echoed back.
 *
 * v1 keeps to AF_INET (IPv4). AF_INET6 fallback waits on a separate
 * calling out IPv4-only as a v1 limitation in the spec note.
 */

static KaiValue *_kai_net_err(KaiCont *k, int saved_errno) {
    const char *msg = strerror(saved_errno);
    if (!msg) msg = "unknown error";
    KaiValue *m = kai_str(msg);
    KaiValue *err = kai_variant_u(3, "Err", 1, 0, (KaiVarSlot[]){{.ptr = m}});
    return kai_cont_resume(k, err);
}

static KaiValue *_kai_net_err_msg(KaiCont *k, const char *msg) {
    KaiValue *m = kai_str(msg);
    KaiValue *err = kai_variant_u(3, "Err", 1, 0, (KaiVarSlot[]){{.ptr = m}});
    return kai_cont_resume(k, err);
}

/* Pull the `fd` slot out of a Conn / Listener record. Returns -1 if
 * the value is the wrong shape (caller falls through to an error
 * return); v1 trusts the typer to keep this honest. */
static int _kai_net_record_fd(KaiValue *v) {
    if (!v || v->tag != KAI_RECORD) return -1;
    for (int i = 0; i < v->as.rec.n_fields; ++i) {
        if (v->as.rec.names[i] && strcmp(v->as.rec.names[i], "fd") == 0) {
            KaiValue *f = v->as.rec.fields[i];
            if (!f || f->tag != KAI_INT) return -1;
            return (int) f->as.i;
        }
    }
    return -1;
}

/* send(c, data) -> Result[Int, String]. data is a [Byte] = [Int]
 * cons list; each element is taken mod 256. v1 walks the list once
 * to assemble a contiguous buffer, then writes it.
 *
 * Phase R2: non-blocking send with a partial-writes
 * loop. The conn fd is already O_NONBLOCK (set by accept or
 * connect). send() may return fewer bytes than requested when the
 * kernel buffer is partially full, or -1 with EAGAIN when it is
 * completely full. The loop parks on write-readiness on EAGAIN and
 * advances on partial writes. The returned count is the total
 * bytes written — equal to the input length on success. The
 * pre-R2 contract that "callers may have to loop" is honoured
 * internally so user code never sees a short write. */
static KaiValue *kai_default_nettcp_send(void *self, KaiValue *c, KaiValue *data, KaiCont *k) {
    (void) self;
    int fd = _kai_net_record_fd(c);
    if (fd < 0) return _kai_net_err_msg(k, "send: invalid conn");
    if (!data) return _kai_net_err_msg(k, "send: null data");

    /* Count the cons cells; a [Byte] of millions of bytes is out of
     * scope for v1 — chunked send via streaming is a follow-up. */
    size_t n = 0;
    for (KaiValue *p = data; p && p->tag == KAI_CONS; p = p->as.cons.tail) ++n;
    unsigned char *buf = NULL;
    if (n > 0) {
        buf = (unsigned char *) malloc(n);
        if (!buf) return _kai_net_err_msg(k, "send: out of memory");
        size_t i = 0;
        for (KaiValue *p = data; p && p->tag == KAI_CONS; p = p->as.cons.tail) {
            KaiValue *h = p->as.cons.head;
            int64_t b = (h && h->tag == KAI_INT) ? h->as.i : 0;
            buf[i++] = (unsigned char) (b & 0xff);
        }
    }

    kai_reactor_init();
    /* Defensive: send may be called on a Conn that was never funnelled
     * through the local accept/connect path (e.g. constructed via FFI
     * in a future user lane). Idempotent on already-nonblock fds. */
    kai_socket_set_nonblock(fd);

    size_t total = 0;
    int saved_errno = 0;
    while (total < n) {
        /* MSG_NOSIGNAL stops a SIGPIPE from killing the process when
         * the peer has closed its read side; we surface EPIPE through
         * the Result-shaped return instead. macOS does not have
         * MSG_NOSIGNAL but exposes SO_NOSIGPIPE on the socket; we
         * conservatively pass the flag where it exists and rely on
         * the default SIGPIPE handler being SIG_IGN-equivalent on
         * the install side for v1. */
#ifdef MSG_NOSIGNAL
        ssize_t w = send(fd, buf + total, n - total, MSG_NOSIGNAL);
#else
        ssize_t w = send(fd, buf + total, n - total, 0);
#endif
        if (w > 0) {
            total += (size_t) w;
            continue;
        }
        if (w < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
            kai_reactor_park_socket_write(kai_current_fiber(), fd);
            continue;  /* Resume → retry send() */
        }
        if (w < 0 && errno == EINTR) continue;
        saved_errno = errno;
        break;
    }
    free(buf);
    if (saved_errno != 0 && total == 0) {
        return _kai_net_err(k, saved_errno);
    }

    KaiValue *cnt = kai_int((int64_t) total);
    KaiValue *ok  = kai_variant_u(2, "Ok", 1, 0, (KaiVarSlot[]){{.ptr = cnt}});
    return kai_cont_resume(k, ok);
}

/* =================================================================
 * NetDns effect — issue #352. getaddrinfo(3) exposed as a standalone
 * capability so a component can resolve names without earning the
 * right to open sockets (NetTcp). The syscall shape is identical to
 * the one embedded in `kai_default_nettcp_connect`; the duplication
 * is small and intentional (sharing a helper is the out-of-scope
 * follow-up the issue names). AF_INET / SOCK_STREAM hints match the
 * TCP path so the address set resolve returns is the same set connect
 * would have walked — IPv4-only in v1, same limitation as NetTcp.
 * ================================================================= */

/* =================================================================
 * NetUdp default handler
 * =================================================================
 *
 * Spec: docs/effects-stdlib.md §`NetUdp`. Four ops, all blocking in
 * v1 — datagram sockets do not park the fiber the way the NetTcp R2
 * reactor does; the readiness reactor lifts both at
 * once in a follow-up (m8.x). Maps directly to POSIX `SOCK_DGRAM`
 * sockets via libc, the same FFI-to-libc pattern as NetTcp above.
 * Errors return `Err(strerror(errno))`; success wraps the handle /
 * payload in records matching the surface types the compiler
 * declares (stage2/compiler/driver.kai):
 *
 *   UdpSocket  = { fd: Int, port: Int }
 *   SocketAddr = { host: String, port: Int }
 *
 * The `port` slot on UdpSocket carries the kernel-assigned port back
 * to the caller (the `bind(port=0)` use case) via getsockname, the
 * same trick `kai_default_nettcp_listen` uses for Listener.
 *
 * v1 keeps to AF_INET (IPv4). `[Byte]` lands as `[Int]` (no
 * first-class Byte), each element truncated to a byte before
 * sendto. recv reformats the source address back into a SocketAddr
 * record via inet_ntop / ntohs. SocketAddr.host is a textual IPv4
 * dotted-quad — same v1 simplification documented for the TLS lane.
 */

/* Pull the textual `host` slot out of a SocketAddr record into
 * `out` (NUL-terminated, truncated to `cap-1`). Returns 0 on
 * success, -1 if the value is the wrong shape. */
static int _kai_net_sockaddr_host(KaiValue *v, char *out, size_t cap) {
    if (!v || v->tag != KAI_RECORD || cap == 0) return -1;
    for (int i = 0; i < v->as.rec.n_fields; ++i) {
        if (v->as.rec.names[i] && strcmp(v->as.rec.names[i], "host") == 0) {
            KaiValue *f = v->as.rec.fields[i];
            if (!f || f->tag != KAI_STR) return -1;
            size_t n = f->as.s.len < cap - 1 ? f->as.s.len : cap - 1;
            memcpy(out, f->as.s.bytes, n);
            out[n] = '\0';
            return 0;
        }
    }
    return -1;
}

/* Pull the `port` slot out of a SocketAddr / UdpSocket record.
 * Returns -1 if the value is the wrong shape. */
static int _kai_net_record_port(KaiValue *v) {
    if (!v || v->tag != KAI_RECORD) return -1;
    for (int i = 0; i < v->as.rec.n_fields; ++i) {
        if (v->as.rec.names[i] && strcmp(v->as.rec.names[i], "port") == 0) {
            KaiValue *f = v->as.rec.fields[i];
            if (!f || f->tag != KAI_INT) return -1;
            return (int) f->as.i;
        }
    }
    return -1;
}

/* send(s, dst, data) -> Result[Int, String]. data is a [Int] each
 * element truncated to a byte. dst is a SocketAddr `{ host, port }`;
 * host is parsed as an IPv4 dotted-quad via inet_pton. Returns the
 * byte count sent. A single sendto either delivers the whole
 * datagram or fails — no partial-write loop (unlike the TCP stream
 * send). */
static KaiValue *kai_default_netudp_send(void *self, KaiValue *sock, KaiValue *dst, KaiValue *data, KaiCont *k) {
    (void) self;
    int fd = _kai_net_record_fd(sock);
    if (fd < 0) return _kai_net_err_msg(k, "send: invalid socket");
    if (!data) return _kai_net_err_msg(k, "send: null data");

    char dst_host[KAI_NET_HOST_BUF];
    if (_kai_net_sockaddr_host(dst, dst_host, sizeof(dst_host)) != 0) {
        return _kai_net_err_msg(k, "send: invalid destination address");
    }
    int dst_port = _kai_net_record_port(dst);
    if (dst_port < 0) return _kai_net_err_msg(k, "send: invalid destination port");

    struct sockaddr_in dst_addr;
    memset(&dst_addr, 0, sizeof(dst_addr));
    dst_addr.sin_family = AF_INET;
    dst_addr.sin_port   = htons((uint16_t) dst_port);
    if (inet_pton(AF_INET, dst_host, &dst_addr.sin_addr) != 1) {
        return _kai_net_err_msg(k, "send: destination host is not an IPv4 address");
    }

    /* Materialise the [Int] payload into a byte buffer. A datagram
     * over the 64 KiB IPv4 ceiling is out of scope for v1; sendto
     * will reject it with EMSGSIZE and we surface that. */
    size_t n = 0;
    for (KaiValue *p = data; p && p->tag == KAI_CONS; p = p->as.cons.tail) ++n;
    unsigned char *buf = NULL;
    if (n > 0) {
        buf = (unsigned char *) malloc(n);
        if (!buf) return _kai_net_err_msg(k, "send: out of memory");
        size_t i = 0;
        for (KaiValue *p = data; p && p->tag == KAI_CONS; p = p->as.cons.tail) {
            KaiValue *h = p->as.cons.head;
            int64_t b = (h && h->tag == KAI_INT) ? h->as.i : 0;
            buf[i++] = (unsigned char) (b & 0xff);
        }
    }

    ssize_t w;
    for (;;) {
#ifdef MSG_NOSIGNAL
        w = sendto(fd, buf, n, MSG_NOSIGNAL, (struct sockaddr *) &dst_addr, sizeof(dst_addr));
#else
        w = sendto(fd, buf, n, 0, (struct sockaddr *) &dst_addr, sizeof(dst_addr));
#endif
        if (w < 0 && errno == EINTR) continue;
        break;
    }
    int saved_errno = (w < 0) ? errno : 0;
    free(buf);
    if (w < 0) return _kai_net_err(k, saved_errno);

    KaiValue *cnt = kai_int((int64_t) w);
    KaiValue *ok  = kai_variant_u(2, "Ok", 1, 0, (KaiVarSlot[]){{.ptr = cnt}});
    return kai_cont_resume(k, ok);
}

/* =================================================================
 * Signal effect — issue #107. POSIX SIGINT/SIGTERM/SIGHUP/SIGUSR1/
 * SIGUSR2 trap for graceful shutdown.
 *
 * Shape (v1, on/off/await):
 *   on(sig)  : Unit  -- block sig at the process level, mark subscribed
 *   off(sig) : Unit  -- unblock sig, drop from subscribed set
 *   await()  : Sig   -- sigwait on the subscribed set, return arrived
 *
 * Why sigwait and not an async sa_handler:
 *   The async path is restricted to async-signal-safe calls; building a
 *   KaiValue variant inside the handler is not. The handler would have
 *   to set a pending bit and let the next yield-point drain it — that
 *   matches the BEAM-faithful `on_cancel(sig)` shape sketched in the
 *   issue, which v1 cannot honour cleanly: `kai_default_cancel_raise`
 *   exits the program when main_fiber has no cancel_pad, so a runtime-
 *   triggered Cancel never runs the user's `with Cancel { raise(_) ->
 *   cleanup }`. The on/off/await shape sidesteps the async problem
 *   entirely: signals are blocked via sigprocmask, queued by the
 *   kernel, and synchronously dequeued by sigwait inside `await()`
 *   where the full runtime is available.
 *
 * v1 limitations (mirrored in docs/effects-stdlib.md §Signal):
 *   - Posix only. Windows / WASM are out of scope.
 *   - `await()` blocks the OS thread. Other fibers cannot run while
 *     it is parked. Acceptable for the v1 use case (main parks on
 *     Signal after spawning workers).
 *   - SIGCHLD intentionally absent — Process.wait reaps children.
 *   - Real-time signals (SIGRTMIN+n) and siginfo_t are out of scope.
 */

typedef struct {
    int         signo;
    const char *name;
    int32_t     tag;       /* atom-style variant tag, docs/variant-tags.md */
} KaiSignalEntry;

static const KaiSignalEntry kai_signal_entries[] = {
    { SIGINT,  "SigInt",  4 },
    { SIGTERM, "SigTerm", 5 },
    { SIGHUP,  "SigHup",  6 },
    { SIGUSR1, "SigUsr1", 7 },
    { SIGUSR2, "SigUsr2", 8 },
    { 0,       NULL,      0 }
};

static sigset_t kai_signal_subscribed;
static int      kai_signal_subscribed_init = 0;

/* =================================================================
 * Process effect — issue #126. POSIX subprocess primitives.
 *
 * Shape (v1):
 *   start(cmd, args)  : Child                       -- fork + execvp
 *   wait(c)           : Result[Exit, String]        -- waitpid blocking
 *   kill(c, sig: Int) : Result[Unit, String]        -- kill(2)
 *   exit(code)        : Nothing                     -- _exit(2)
 *
 * `Child = { pid: Int }` and `Exit = Exited(Int) | Signaled(Int)`
 * are declared by the compiler's `builtin_child_decl` /
 * `builtin_exit_decl` (stage2/compiler.kai) and minted here by
 * name, same convention as Conn / Listener for NetTcp.
 *
 * Divergences from docs/effects-stdlib.md §Process pinned in the
 * compiler's `builtin_process_decl` comment:
 *   1. start returns Child, not Result[Child, String]. fork/exec
 *      failure surfaces through `kai_panic`, matching the
 *      "primitive failure" convention used elsewhere in the runtime.
 *   2. kill takes a raw signo Int rather than the Sig
 *      sum type — kill needs the full POSIX signal set including
 *      SIGKILL, which Sig deliberately excludes.
 *
 * v1 limitations (mirrored in docs/effects-stdlib.md §Process
 * *What's not in v1*):
 *   - POSIX only. Windows / WASM out of scope.
 *   - All ops are blocking: `Process.wait` parks the OS thread
 *     inside `waitpid` rather than the calling fiber. The m8.x
 *     cooperative scheduler (landed v0.4.0) provides the suspend /
 *     resume primitives, but reactor-driven cancellation-aware
 *     waiting (`wait_or_kill`) still needs a SIGCHLD-aware reactor
 *     plug that registers the pid and wakes the fiber when the
 *     child terminates. Tier 2 follow-up tracked in
 *     docs/fibers-honesty-targets.md §Reactor.
 *   - No stdio pipe plumbing. `pipe_stdout` / `pipe_stdin` and the
 *     surface helpers (wait_or_kill, signal) live in the follow-up
 *     `stdlib/os/process.kai` lane on top of these four ops.
 *   - SIGCHLD handling is implicit through blocking waitpid; the
 *     Signal effect intentionally omits SIGCHLD per its catalog
 *     comment so the two effects don't fight over the disposition.
 */

/* =================================================================
 * Log effect — issue #141. Tier S2 #7 of `docs/stdlib-roadmap.md`.
 *
 * Four leveled ops (debug / info / warn / error) routed through the
 * Log effect. The default handler installed by `kai_main_install_
 * defaults` writes to stderr in
 *
 *     [YYYY-MM-DDTHH:MM:SSZ] LEVEL message\n
 *
 * form. The level field is left-padded to 5 chars so the column
 * after it is aligned across all four ops:
 *     "DEBUG", "INFO ", "WARN ", "ERROR".
 *
 * Timestamp source: `clock_gettime(CLOCK_REALTIME)` + `gmtime_r`
 * + `strftime`. Calling `clock_gettime` directly here (rather than
 * routing through the kaikai-side `Clock` effect) keeps the `Log`
 * row free of `Clock` — a program can declare `: Unit / Log` and
 * have its main install the Log default without also pulling
 * `Clock`'s default handler into the row.
 *
 * The runtime flushes stderr after each write so test harnesses
 * see the output deterministically (no buffer hold-back if a
 * later abort kills the process before exit-time flushing fires).
 *
 * v1 limitations (mirrored in stdlib/log.kai):
 *   - No level filtering. All four levels write unconditionally.
 *   - No structured fields, redaction, rotation, color, async
 *     batching, or trace-context propagation. All of those are
 *     ahu.log territory (a higher layer that wraps Log). */

/* =================================================================
 * SecureRandom effect — issue #140. Cryptographically-secure RNG
 * deliberately separated from Random so test handlers stubbing the
 * latter cannot weaken security-sensitive paths.
 *
 * Default handler uses the platform CSPRNG, never a userspace PRNG:
 *   - Linux: getrandom(2) syscall (works pre-prng-init; we loop on
 *     EINTR but otherwise treat any failure as fatal — the kernel
 *     pool being unavailable is catastrophic and there is no
 *     meaningful Result for callers who already opted into crypto-
 *     grade randomness).
 *   - macOS / *BSD: arc4random_buf(3) — returns void; the libc
 *     implementation reseeds itself from /dev/urandom and panics
 *     internally on failure, matching the same "infallible from
 *     callers' perspective" contract.
 *
 * v1 limitations (mirrored in docs/effects-stdlib.md §SecureRandom):
 *   - POSIX only. Windows BCryptGenRandom is post-MVP.
 *   - No /dev/urandom fallback. getrandom is the entire Linux story.
 *   - No userspace ChaCha20 CSPRNG layer. Each draw hits the kernel.
 *   - Uniform `int(min, max)` uses `% delta` reduction. The modulo
 *     bias is acceptable for v1 (security-grade rejection sampling
 *     is a follow-up); cryptographic-protocol callers that need a
 *     strictly-uniform integer should draw `bytes` and reduce
 *     themselves.
 */

#if defined(__linux__)
#  include <sys/random.h>
#elif defined(__APPLE__) || defined(__MACH__) || defined(__FreeBSD__) || defined(__OpenBSD__) || defined(__NetBSD__)
   /* arc4random_buf is in <stdlib.h> on macOS/BSD, already included
    * above. No extra header needed. */
#else
#  error "kai SecureRandom: platform unsupported (POSIX getrandom / arc4random_buf required)"
#endif

static void _kai_securerandom_fill(unsigned char *buf, size_t n) {
#if defined(__linux__)
    size_t off = 0;
    while (off < n) {
        ssize_t got = getrandom(buf + off, n - off, 0);
        if (got < 0) {
            if (errno == EINTR) continue;
            fprintf(stderr, "kai: SecureRandom: getrandom failed: %s\n", strerror(errno));
            exit(1);
        }
        off += (size_t) got;
    }
#else
    arc4random_buf(buf, n);
#endif
}

/* =================================================================
 * m8.x cooperative scheduler primitives
 * =================================================================
 *
 * Spec: docs/fibers-impl.md §*Scheduler* and §*Yield primitives*.
 *
 * Single-threaded cooperative scheduler. The OS thread starts in
 * kai_main_fiber (state=RUNNING); spawned fibers each get a private
 * heap-allocated stack and a ucontext_t. Yield/park use swapcontext
 * to hand control between fibers. The dispatcher is implicit — there
 * is no separate scheduler context, just whoever was running before
 * the current fiber gets resumed when the queue empties.
 *
 * v1 ships Phase 2 (scheduler core); Phase 3 adds Cancel delivery at
 * yield points; Phase 4 adds blocking primitives (BlockSender mailbox
 * + Actor.receive parking); Phase 5 adds Link/Monitor runtime.
 */

/* Page size, queried once via sysconf and cached. macOS arm64 pages
 * are 16 KiB, x86_64 / Linux are 4 KiB; the guard arithmetic must use
 * the runtime value or mprotect rejects the call. */
static size_t kai_page_size(void) {
    static size_t cached = 0;
    if (cached == 0) {
        long ps = sysconf(_SC_PAGESIZE);
        cached = (ps > 0) ? (size_t) ps : 4096;
    }
    return cached;
}

/* SIGSEGV / SIGBUS handler for fiber stack overflow. The fault lands
 * on the active fiber's guard page (PROT_NONE); we print a diagnostic
 * and re-raise with the default disposition. Faults outside any guard
 * (e.g. NULL deref in user code) fall through to default — we only
 * decorate the stack-overflow case. The handler runs on a sigaltstack
 * so the overflowed stack is never used to format the message. Spec:
 * `docs/fibers-honesty-targets.md` Tier 1. */
static void *kai_sigalt_stack = NULL;
static int   kai_sigsegv_installed = 0;

/* =================================================================
 * Phase reactor — issue #611
 * =================================================================
 *
 * Single-threaded readiness reactor wired into the cooperative
 * scheduler. Three surfaces park the calling fiber instead of the
 * OS thread:
 *   - Spawn.sleep(ns)        — timer wheel keyed on CLOCK_MONOTONIC.
 *   - File defaults          — thread-pool offload (4 workers).
 *   - Process.wait(child)    — SIGCHLD self-pipe + pid waiter map.
 *
 * Wait primitive is `poll()` on two self-pipes (one for SIGCHLD,
 * one for file-pool completions) plus a deadline-derived timeout.
 * The kqueue/epoll path the parent issue sketched is queued
 * for R2 when TCP sockets need readiness notifications; R1's three
 * surfaces never wait directly on regular FDs, so the simpler
 * `poll()` shape covers them portably without per-platform
 * branching.
 *
 * Sockets (`NetTcp`) intentionally stay on the blocking syscall
 * path until R2 ships in Orongo together with the Cancel redesign.
 * The `NetTcp` runtime note in this file is left untouched and the
 * `docs/effects-stdlib.md` sidebar for the surface continues to
 * advertise the blocking shape.
 */

/* `kai_sched_unpark` is forward-declared earlier (right after the
 * KaiFiber typedef) so the reactor drain helpers below can wake
 * promoted fibers without needing a second prototype. */

/* Self-pipe halves. The SIGCHLD handler writes one byte to
 * kai_reactor_sigchld_pipe[1] from signal context (write(2) is
 * async-signal-safe per POSIX). The reactor poll watches the read
 * half. The file-pool worker threads write one byte to
 * kai_reactor_filepool_pipe[1] on completion to wake the main
 * thread from poll(). Both pipes are O_NONBLOCK so neither writer
 * ever blocks; the reactor drains them with read() in a loop. */
static int kai_reactor_sigchld_pipe[2]  = { -1, -1 };
static int kai_reactor_filepool_pipe[2] = { -1, -1 };

/* Phase reactor: Signal effect self-pipe. The
 * sa_handler installed by `signal_on` writes the signo to
 * kai_reactor_signal_pipe[1] from signal context (one byte per
 * delivery; write(2) is async-signal-safe per POSIX). The reactor
 * poll watches the read half and drains it on wake, mapping signo
 * → variant and waking the parked waiter. Replaces the v1
 * sigwait body of `kai_default_signal_await` which blocked the
 * entire OS thread. */
static int kai_reactor_signal_pipe[2]   = { -1, -1 };

/* Sorted timer-wheel head (intrusive list of parked fibers chained
 * through f->reactor_next, ordered by ascending deadline). Insertion
 * is O(n); for v1 with handfuls of concurrent sleepers this stays
 * well under the noise floor of poll() itself. A heap is queued for
 * Orongo if the wheel ever shows up on a profile. */
static KaiFiber *kai_reactor_timer_head = NULL;

/* Process-wait map and file-pool waiter list. Both are intrusive
 * single-linked through f->reactor_next, so a fiber can sit on at
 * most one reactor structure at a time (asserted by the parking
 * call sites — a fiber awaiting a pid cannot simultaneously sleep
 * or sit on a file-pool completion). */
static KaiFiber *kai_reactor_pid_waiters     = NULL;
static KaiFiber *kai_reactor_filepool_waiters = NULL;

/* Phase reactor: stdin slot. Singleton because
 * STDIN_FILENO is process-shared; multiple fibers reading the same
 * pipe concurrently is a logic bug (the bytes would shred). The
 * parking op rejects with a clear panic if a second fiber tries.
 * Wake source is POLLIN on fd 0, drained alongside the SIGCHLD /
 * file-pool self-pipes by `kai_reactor_wait`. */
static KaiFiber *kai_reactor_stdin_waiter = NULL;
static int       kai_reactor_stdin_orig_flags = -1;

/* Phase reactor: per-direction socket waiter lists.
 * One fiber-per-(fd, direction); the same fd may simultaneously have
 * a reader and a writer parked (rare in v1 — typical HTTP server
 * fibers serialise send/recv on a Conn — but it is the correct
 * semantics for full-duplex sockets and costs nothing to support).
 * Each list is intrusive through `f->reactor_next`; the fd lives in
 * `f->reactor_wait_pid` (the slot doubles as "what are we waiting
 * for"; pid waiters and socket waiters are mutually exclusive). */
static KaiFiber *kai_reactor_socket_read_waiters  = NULL;
static KaiFiber *kai_reactor_socket_write_waiters = NULL;

/* Phase reactor: Signal waiter slot. Singleton
 * because only one fiber can sit on `Signal.await()` at a time —
 * the signo arrives in the self-pipe regardless of which fiber
 * is waiting, so multiple waiters would race over the byte. A
 * second concurrent `signal_await` panics with a clear message
 * (mirrors the stdin-multiplex panic from R3). Wake source is
 * POLLIN on `kai_reactor_signal_pipe[0]`, drained alongside the
 * SIGCHLD / file-pool / stdin pipes by `kai_reactor_wait`. The
 * delivered signo is parked in `f->reactor_data` (a void * slot)
 * so the await handler can rebuild the variant on resume. */
static KaiFiber *kai_reactor_signal_waiter = NULL;

/* Aggregate count of fibers parked on any reactor structure.
 * kai_sched_park reads this to decide between "no one can wake us
 * up — deadlock" (count == 0) and "block on the reactor until a
 * timer/SIGCHLD/file-pool event arrives" (count > 0). */
static int kai_reactor_parked_count = 0;

/* File-pool work item. Each fiber-side park allocates one of these
 * on the calling fiber's stack (lifetime = until wake) and pushes
 * onto kai_filepool_queue. A worker thread pops, invokes `work` on
 * `arg`, stores the return value in `result`, and writes one byte
 * to the completion pipe so the scheduler can pick the waiter up.
 *
 * `arg` is owned by the calling fiber for the duration of the work
 * (the worker only reads it); `result` is published by the worker
 * for the calling fiber to consume on resume. The typedef alias
 * sits up next to the reactor forward decls; only the struct
 * definition lives here. */
struct KaiFilepoolItem {
    KaiValue *(*work)(void *arg);
    void            *arg;
    KaiValue        *result;
    KaiFiber        *waiter;
    KaiFilepoolItem *queue_next;
};

static pthread_mutex_t  kai_filepool_mu    = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t   kai_filepool_cv    = PTHREAD_COND_INITIALIZER;
static KaiFilepoolItem *kai_filepool_q_head = NULL;
static KaiFilepoolItem *kai_filepool_q_tail = NULL;
static int              kai_filepool_started = 0;
#define KAI_FILEPOOL_WORKERS 4
static pthread_t        kai_filepool_threads[KAI_FILEPOOL_WORKERS];

/* SIGCHLD delivery slot. The handler does the minimum allowed
 * inside signal context: write a single byte to the pipe. The
 * scheduler's reactor drain reaps every child that has terminated
 * via waitpid(-1, ..., WNOHANG) and wakes the matching fiber from
 * kai_reactor_pid_waiters. */
static void kai_reactor_sigchld_handler(int sig) {
    (void) sig;
    /* write(2) is the only stdio call the SIGCHLD handler issues —
     * it is on POSIX's async-signal-safe list and the destination
     * pipe is O_NONBLOCK, so EAGAIN simply means "byte already
     * pending, the reactor will drain on next wake". */
    unsigned char b = 1;
    int saved = errno;
    if (kai_reactor_sigchld_pipe[1] >= 0) {
        ssize_t w = write(kai_reactor_sigchld_pipe[1], &b, 1);
        (void) w;
    }
    errno = saved;
}

/* Phase R4: Signal-effect handler. Writes the signo
 * to the signal self-pipe so the reactor can promote the parked
 * `Signal.await()` fiber on the next poll wake. The signo fits in
 * the bottom byte (kai_signal_entries only ever contains values
 * ≤ SIGUSR2 == 31 on every POSIX system we target). write(2) and
 * the cast to unsigned char are async-signal-safe. */
static void kai_reactor_signal_handler(int sig) {
    int saved = errno;
    if (kai_reactor_signal_pipe[1] >= 0 && sig > 0 && sig <= 255) {
        unsigned char b = (unsigned char) sig;
        ssize_t w = write(kai_reactor_signal_pipe[1], &b, 1);
        (void) w;
    }
    errno = saved;
}

/* Monotonic clock helper. Used by the timer wheel for sleep
 * deadlines so wall-clock skew (NTP step, RTC adjust) does not
 * leak into Spawn.sleep semantics. */
static uint64_t kai_reactor_now_ns(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        /* clock_gettime on CLOCK_MONOTONIC is guaranteed by POSIX;
         * any failure is a kernel bug. Fall back to zero so a sleep
         * still terminates rather than spinning. */
        return 0;
    }
    return (uint64_t) ts.tv_sec * 1000000000ULL + (uint64_t) ts.tv_nsec;
}

/* Sorted-insert into the timer wheel. O(n) over concurrent
 * sleepers; expected n is small in v1. */
static void kai_reactor_timer_insert(KaiFiber *f) {
    f->reactor_next = NULL;
    if (!kai_reactor_timer_head ||
        f->reactor_deadline_ns < kai_reactor_timer_head->reactor_deadline_ns) {
        f->reactor_next = kai_reactor_timer_head;
        kai_reactor_timer_head = f;
        return;
    }
    KaiFiber *c = kai_reactor_timer_head;
    while (c->reactor_next &&
           c->reactor_next->reactor_deadline_ns <= f->reactor_deadline_ns) {
        c = c->reactor_next;
    }
    f->reactor_next = c->reactor_next;
    c->reactor_next = f;
}

/* Pop every fiber whose deadline is <= `now` from the head and
 * promote it to READY. Returns the number woken. */
static int kai_reactor_timer_drain(uint64_t now) {
    int woken = 0;
    while (kai_reactor_timer_head &&
           kai_reactor_timer_head->reactor_deadline_ns <= now) {
        KaiFiber *f = kai_reactor_timer_head;
        kai_reactor_timer_head = f->reactor_next;
        f->reactor_next = NULL;
        f->reactor_deadline_ns = 0;
        kai_reactor_parked_count--;
        kai_sched_unpark(f);
        woken++;
    }
    return woken;
}

/* Splice `f` out of the timer wheel if present. Returns 1 if it was
 * found (and unparks accounting reconciled), 0 if absent. The dual-park
 * receive uses this to disarm its deadline timer once a message wins. */
static int kai_reactor_timer_remove(KaiFiber *f) {
    KaiFiber **link = &kai_reactor_timer_head;
    while (*link) {
        if (*link == f) {
            *link = f->reactor_next;
            f->reactor_next = NULL;
            f->reactor_deadline_ns = 0;
            kai_reactor_parked_count--;
            return 1;
        }
        link = &(*link)->reactor_next;
    }
    return 0;
}

/* Drain SIGCHLD self-pipe and waitpid(-1, ..., WNOHANG) until no
 * more children have terminated, waking the fiber parked on each
 * pid. Idempotent — safe to call when no children are pending. */
static int kai_reactor_sigchld_drain(void) {
    if (kai_reactor_sigchld_pipe[0] < 0) return 0;
    /* Drain the pipe (its content is just a wake notification —
     * the real state is in the kernel's child table). */
    for (;;) {
        unsigned char buf[64];
        ssize_t n = read(kai_reactor_sigchld_pipe[0], buf, sizeof(buf));
        if (n <= 0) break;
    }
    int woken = 0;
    for (;;) {
        int status = 0;
        pid_t pid = waitpid(-1, &status, WNOHANG);
        if (pid <= 0) break;  /* 0 = none ready, -1 = ECHILD/EINTR */
        KaiFiber **link = &kai_reactor_pid_waiters;
        while (*link) {
            if ((*link)->reactor_wait_pid == (int) pid) {
                KaiFiber *f = *link;
                *link = f->reactor_next;
                f->reactor_next = NULL;
                f->reactor_wait_status = status;
                /* Leave reactor_wait_pid intact so the wait op
                 * can confirm it matches on resume; clear elsewhere. */
                kai_reactor_parked_count--;
                kai_sched_unpark(f);
                woken++;
                break;
            }
            link = &(*link)->reactor_next;
        }
        /* If no fiber was parked on this pid the exit status is
         * lost. v1 contract: callers always spawn-then-wait. A
         * future "wait_any" or detached spawn would need a small
         * pending-exits buffer here; not on the R1 critical path. */
    }
    return woken;
}

/* Drain the file-pool completion pipe and promote every fiber whose
 * work item just completed. */
static int kai_reactor_filepool_drain(void) {
    if (kai_reactor_filepool_pipe[0] < 0) return 0;
    /* Empty the pipe; the real signal is in each item's `result`
     * slot being non-NULL (workers store the result before writing
     * the byte). Items waiting for promotion are still in
     * kai_reactor_filepool_waiters. */
    for (;;) {
        unsigned char buf[64];
        ssize_t n = read(kai_reactor_filepool_pipe[0], buf, sizeof(buf));
        if (n <= 0) break;
    }
    int woken = 0;
    KaiFiber **link = &kai_reactor_filepool_waiters;
    while (*link) {
        KaiFiber *f = *link;
        KaiFilepoolItem *item = (KaiFilepoolItem *) f->reactor_data;
        if (item && item->result != (KaiValue *) NULL) {
            *link = f->reactor_next;
            f->reactor_next = NULL;
            kai_reactor_parked_count--;
            kai_sched_unpark(f);
            woken++;
        } else {
            link = &(*link)->reactor_next;
        }
    }
    return woken;
}

/* Phase R4: drain the Signal self-pipe and promote
 * the parked `Signal.await()` waiter (if any). The first byte
 * pulled is the delivered signo; subsequent bytes mean another
 * signal arrived while the first one was still queued — those
 * are discarded under v1's "single waiter, single fire" contract.
 * If no fiber is parked at drain time the signo is also discarded;
 * `signal_await` documents the race (a signal that arrived before
 * the first await call is lost). The matching `kai_reactor_signal_*`
 * design comment in stage0/runtime.h covers the trade-off. */
static int kai_reactor_signal_drain(void) {
    if (kai_reactor_signal_pipe[0] < 0) return 0;
    int signo = 0;
    unsigned char buf[64];
    for (;;) {
        ssize_t n = read(kai_reactor_signal_pipe[0], buf, sizeof(buf));
        if (n <= 0) break;
        /* Keep the most recent signo from this batch; v1 collapses
         * concurrent deliveries to one wake. */
        if (n > 0) signo = (int) buf[n - 1];
    }
    if (signo == 0)                 return 0;
    if (!kai_reactor_signal_waiter) return 0;
    KaiFiber *f = kai_reactor_signal_waiter;
    kai_reactor_signal_waiter = NULL;
    /* Stash the signo in reactor_wait_status so the await handler
     * can recover it on resume. Re-use of the slot is safe: the
     * fiber is parked on a singleton waiter, never simultaneously
     * on a pid / socket waiter. */
    f->reactor_wait_status = signo;
    kai_reactor_parked_count--;
    kai_sched_unpark(f);
    return 1;
}

/* File-pool worker loop. Pops items off the FIFO queue, runs the
 * work function on the worker thread (so the blocking syscall stays
 * off the scheduler thread), publishes the result, and writes one
 * byte to the completion pipe to wake the scheduler. */
static void *kai_filepool_worker(void *arg) {
    (void) arg;
    for (;;) {
        pthread_mutex_lock(&kai_filepool_mu);
        while (!kai_filepool_q_head) {
            pthread_cond_wait(&kai_filepool_cv, &kai_filepool_mu);
        }
        KaiFilepoolItem *item = kai_filepool_q_head;
        kai_filepool_q_head = item->queue_next;
        if (!kai_filepool_q_head) kai_filepool_q_tail = NULL;
        pthread_mutex_unlock(&kai_filepool_mu);

        /* Sentinel item with NULL `work` signals shutdown — not
         * exercised in v1 (the runtime never tears down) but kept
         * symmetric with the queue protocol. */
        if (!item->work) return NULL;

        KaiValue *r = item->work(item->arg);

        /* Publish the result, then notify. The order matters: the
         * scheduler reads `result` after the byte arrives, so the
         * store must be visible first. v1 single-CPU x86/arm64
         * provides release ordering on aligned word stores, but a
         * pthread_mutex round-trip gives us the same guarantee
         * portably. */
        pthread_mutex_lock(&kai_filepool_mu);
        item->result = r ? r : kai_unit();
        pthread_mutex_unlock(&kai_filepool_mu);

        unsigned char b = 1;
        if (kai_reactor_filepool_pipe[1] >= 0) {
            ssize_t w = write(kai_reactor_filepool_pipe[1], &b, 1);
            (void) w;
        }
    }
}

/* restore stdin's original flags on process exit. The
 * runtime flips fd 0 to O_NONBLOCK once the first stdin op runs;
 * leaving the shell's stdin in non-blocking mode after exit is a
 * subtle, hard-to-diagnose footgun (tools downstream of the kaikai
 * program would see EAGAIN on every read). atexit guarantees this
 * runs on normal termination and on `exit()` calls. */
static void kai_reactor_stdin_restore(void) {
    if (kai_reactor_stdin_orig_flags >= 0) {
        fcntl(STDIN_FILENO, F_SETFL, kai_reactor_stdin_orig_flags);
        kai_reactor_stdin_orig_flags = -1;
    }
}

/* set fd 0 to O_NONBLOCK once per process. Saves the
 * original flags into kai_reactor_stdin_orig_flags so atexit can
 * restore them. No-op on subsequent calls. If F_GETFL fails (eg. fd
 * 0 closed by the parent program), the function is a no-op and the
 * stdin parking path will surface the failure as a Fail/error. */
static void kai_reactor_stdin_set_nonblocking(void) {
    if (kai_reactor_stdin_orig_flags >= 0) return;
    int fl = fcntl(STDIN_FILENO, F_GETFL, 0);
    if (fl < 0) return;
    kai_reactor_stdin_orig_flags = fl;
    fcntl(STDIN_FILENO, F_SETFL, fl | O_NONBLOCK);
    atexit(kai_reactor_stdin_restore);
}

/* Lazy initialisation of the reactor on first use. Idempotent;
 * safe to call from every parking site. Installs SIGCHLD additively
 * (only if no existing handler is registered) so the stack-guard
 * SIGSEGV path and any future signal users continue to operate.
 *
 * The file-pool workers (4 OS threads) are deferred to the first
 * actual file op via kai_reactor_init_filepool — sleep-only and
 * process-only workloads should not pay the pthread_create cost. */
static void kai_reactor_init_filepool(void);
static void kai_reactor_init(void) {
    static int initialized = 0;
    if (initialized) return;
    initialized = 1;

    /* Self-pipes for the three wake sources (SIGCHLD, file-pool,
     * Signal R4). O_NONBLOCK so handlers and worker threads never
     * block; O_CLOEXEC so a forked child does not inherit them. */
    if (pipe(kai_reactor_sigchld_pipe)  != 0 ||
        pipe(kai_reactor_filepool_pipe) != 0 ||
        pipe(kai_reactor_signal_pipe)   != 0) {
        fprintf(stderr, "kai: reactor pipe() failed: %s\n", strerror(errno));
        exit(1);
    }
    for (int i = 0; i < 3; i++) {
        int fds[3][2] = {
            { kai_reactor_sigchld_pipe[0],  kai_reactor_sigchld_pipe[1]  },
            { kai_reactor_filepool_pipe[0], kai_reactor_filepool_pipe[1] },
            { kai_reactor_signal_pipe[0],   kai_reactor_signal_pipe[1]   },
        };
        for (int p = 0; p < 2; p++) {
            int fd = fds[i][p];
            int fl = fcntl(fd, F_GETFL, 0);
            if (fl != -1) fcntl(fd, F_SETFL, fl | O_NONBLOCK);
            int cl = fcntl(fd, F_GETFD, 0);
            if (cl != -1) fcntl(fd, F_SETFD, cl | FD_CLOEXEC);
        }
    }

    /* Install SIGCHLD additively. The stack-guard handler grabs
     * SIGSEGV/SIGBUS; we are explicit about touching only SIGCHLD
     * to avoid stomping on it. Refuse to install if SIGCHLD is
     * already taken by user code; the runtime exits with a clear
     * diagnostic rather than silently overriding. */
    struct sigaction old;
    if (sigaction(SIGCHLD, NULL, &old) == 0) {
        if (old.sa_handler != SIG_DFL && old.sa_handler != SIG_IGN) {
            fprintf(stderr,
                "kai: reactor cannot install SIGCHLD — slot already taken\n");
            exit(1);
        }
    }
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = kai_reactor_sigchld_handler;
    sigemptyset(&sa.sa_mask);
    /* SA_NOCLDSTOP so we are not woken for stop/continue traffic —
     * only terminal child exits matter. SA_RESTART is intentionally
     * NOT set: the scheduler's poll() must return early on EINTR so
     * the wake path is observed even when the self-pipe write loses
     * the race with the kernel's signal delivery. The worker
     * threads block SIGCHLD via their thread mask (see below), so
     * the absence of SA_RESTART does not affect their blocking
     * reads/writes. */
    sa.sa_flags = SA_NOCLDSTOP;
    sigaction(SIGCHLD, &sa, NULL);
}

/* Spin up the 4-worker file pool on the first file op. SIGCHLD is
 * blocked in every worker thread's mask so the signal always lands
 * on the scheduler (main) thread, which is the one draining the
 * self-pipe in kai_reactor_wait. The pool runs detached for the
 * lifetime of the process; the OS reclaims the threads on exit. */
static void kai_reactor_init_filepool(void) {
    if (kai_filepool_started) return;
    kai_filepool_started = 1;
    sigset_t block_set, prev_set;
    sigemptyset(&block_set);
    sigaddset(&block_set, SIGCHLD);
    pthread_sigmask(SIG_BLOCK, &block_set, &prev_set);
    for (int i = 0; i < KAI_FILEPOOL_WORKERS; i++) {
        if (pthread_create(&kai_filepool_threads[i], NULL,
                           kai_filepool_worker, NULL) != 0) {
            fprintf(stderr, "kai: reactor pthread_create failed: %s\n",
                    strerror(errno));
            exit(1);
        }
        pthread_detach(kai_filepool_threads[i]);
    }
    pthread_sigmask(SIG_SETMASK, &prev_set, NULL);
}

/* Submit a unit of work to the file-pool. The caller (a parking
 * file op handler) supplies `work` + `arg`, then parks itself on
 * kai_reactor_filepool_waiters and yields. The worker invokes
 * `work(arg)`, stores the KaiValue * result in `item->result`,
 * and wakes the scheduler. The item itself lives on the caller's
 * fiber stack — no heap allocation. */
static void kai_filepool_submit(KaiFilepoolItem *item) {
    pthread_mutex_lock(&kai_filepool_mu);
    item->queue_next = NULL;
    if (kai_filepool_q_tail) {
        kai_filepool_q_tail->queue_next = item;
    } else {
        kai_filepool_q_head = item;
    }
    kai_filepool_q_tail = item;
    pthread_cond_signal(&kai_filepool_cv);
    pthread_mutex_unlock(&kai_filepool_mu);
}

/* Public entry points used by the Clock / Process / File default
 * handlers. Each is a thin wrapper that links the calling fiber
 * into the appropriate reactor structure, bumps the parked-count,
 * and yields via kai_sched_park (which falls into kai_reactor_wait
 * once the run queue empties). On resume the reactor drain has
 * already cleared the fiber's reactor_* slots and unparked it. */
static void kai_reactor_park_timer(KaiFiber *f, uint64_t deadline_ns) {
    f->reactor_deadline_ns = deadline_ns;
    kai_reactor_timer_insert(f);
    kai_reactor_parked_count++;
    kai_sched_park();
}

static void kai_reactor_park_pid(KaiFiber *f, int pid) {
    f->reactor_wait_pid    = pid;
    f->reactor_wait_status = 0;
    /* Push onto the head; pid lookup walks the list so order is
     * irrelevant. The drain helper splices the matching node out. */
    f->reactor_next = kai_reactor_pid_waiters;
    kai_reactor_pid_waiters = f;
    kai_reactor_parked_count++;
    kai_sched_park();
}

/* Phase R3: park `f` on the singleton stdin slot.
 * Returns 0 on success and -1 if another fiber already holds the
 * slot (the caller should treat that as "concurrent stdin readers
 * — undefined" and panic). The slot is cleared by `kai_reactor_wait`
 * when POLLIN / POLLHUP / POLLERR fires on STDIN_FILENO; on resume
 * the parking site simply retries its read(). */
static int kai_reactor_park_stdin(KaiFiber *f) {
    if (kai_reactor_stdin_waiter != NULL) return -1;
    kai_reactor_stdin_waiter = f;
    kai_reactor_parked_count++;
    kai_sched_park();
    return 0;
}

/* Phase R4: park `f` on the singleton Signal waiter
 * slot. Returns 0 on success, -1 if another fiber is already
 * parked (the caller panics with a clear diagnostic, same shape
 * as the R3 stdin contract). On resume the delivered signo lives
 * in `f->reactor_wait_status`; the await handler maps it back to
 * the matching variant. */
static int kai_reactor_park_signal(KaiFiber *f) {
    if (kai_reactor_signal_waiter != NULL) return -1;
    f->reactor_wait_status = 0;
    kai_reactor_signal_waiter = f;
    kai_reactor_parked_count++;
    kai_sched_park();
    return 0;
}

/* Phase R2: set O_NONBLOCK on a socket fd. Idempotent;
 * safe to call once per fd creation site. We do NOT save/restore the
 * original flags (unlike stdin) because the fd was just opened by us
 * — no caller cares about its pre-flag state. */
static void kai_socket_set_nonblock(int fd) {
    if (fd < 0) return;
    int fl = fcntl(fd, F_GETFL, 0);
    if (fl < 0) return;
    if (!(fl & O_NONBLOCK)) {
        fcntl(fd, F_SETFL, fl | O_NONBLOCK);
    }
}

/* Phase R2: park `f` waiting for read-readiness on
 * `fd` (accept on a listener, recv on a connection). Pushes the
 * fiber onto the socket_read_waiters list, stashes the fd in
 * reactor_wait_pid (slot is repurposed; pid waiters and socket
 * waiters are mutually exclusive), bumps the parked-count, and
 * yields. On resume the drain helper has spliced the fiber out;
 * the caller retries its non-blocking read(). */
static void kai_reactor_park_socket_read(KaiFiber *f, int fd) {
    f->reactor_wait_pid    = fd;
    f->reactor_wait_status = 0;
    f->reactor_next = kai_reactor_socket_read_waiters;
    kai_reactor_socket_read_waiters = f;
    kai_reactor_parked_count++;
    kai_sched_park();
}

/* Phase R2: park `f` waiting for write-readiness on
 * `fd` (connect handshake completion, send when the kernel buffer is
 * full). Symmetric with kai_reactor_park_socket_read on the
 * socket_write_waiters list. */
static void kai_reactor_park_socket_write(KaiFiber *f, int fd) {
    f->reactor_wait_pid    = fd;
    f->reactor_wait_status = 0;
    f->reactor_next = kai_reactor_socket_write_waiters;
    kai_reactor_socket_write_waiters = f;
    kai_reactor_parked_count++;
    kai_sched_park();
}

/* Dual-park read-readiness + deadline on a single intrusive slot. The
 * fiber lives only on the read-waiter list; its `reactor_deadline_ns`
 * arms the poll timeout and the deadline-drain pass in kai_reactor_wait.
 * Whichever wins, the drain that unparks us has already spliced us out
 * of the one list — no second structure to disarm, so no UAF window.
 * The deadline-drain stamps `reactor_wait_status = 1` before waking;
 * readiness leaves it 0. Returns 1 (readiness) or 0 (deadline). */
static int kai_reactor_park_socket_read_timeout(KaiFiber *f, int fd, uint64_t deadline_ns) {
    f->reactor_wait_pid    = fd;
    f->reactor_wait_status = 0;
    f->reactor_deadline_ns = deadline_ns;
    f->reactor_next = kai_reactor_socket_read_waiters;
    kai_reactor_socket_read_waiters = f;
    kai_reactor_parked_count++;
    kai_sched_park();
    int timed_out = (f->reactor_wait_status == 1);
    f->reactor_wait_status = 0;
    f->reactor_deadline_ns = 0;
    return timed_out ? 0 : 1;
}

/* Submit `work(arg)` to the file-pool worker queue and park the
 * caller until completion. Returns the worker's KaiValue *result.
 * The KaiFilepoolItem lives on the caller's fiber stack — safe
 * because the parked fiber's stack is preserved until resume. */
static KaiValue *kai_reactor_run_in_pool(KaiValue *(*work)(void *), void *arg) {
    kai_reactor_init_filepool();
    KaiFilepoolItem item;
    item.work       = work;
    item.arg        = arg;
    item.result     = NULL;
    item.waiter     = kai_current_fiber();
    item.queue_next = NULL;

    KaiFiber *me = kai_current_fiber();
    me->reactor_data = &item;
    /* Queue order is irrelevant for the waiter list; insert at head. */
    me->reactor_next = kai_reactor_filepool_waiters;
    kai_reactor_filepool_waiters = me;
    kai_reactor_parked_count++;

    kai_filepool_submit(&item);
    kai_sched_park();

    /* On resume the drain helper has spliced us out of
     * kai_reactor_filepool_waiters. The result slot is set by the
     * worker prior to the pipe write. */
    KaiValue *r = item.result;
    me->reactor_data = NULL;
    return r ? r : kai_unit();
}

/* Phase R2: count the live socket-waiter fds in each
 * direction. Two fibers parked on the same fd in the same direction
 * is impossible in v1 (every Conn / Listener belongs to a single
 * fiber under the per-fiber-arena model). Counting unique fds is
 * therefore equivalent to counting waiters. */
static int kai_reactor_count_socket_waiters(KaiFiber *head) {
    int n = 0;
    for (KaiFiber *f = head; f; f = f->reactor_next) n++;
    return n;
}

/* Phase R2: drain one socket-direction waiter list.
 * For every fiber whose fd shows up in `pfds[i].revents` with
 * POLLIN/POLLOUT/POLLHUP/POLLERR set, splice it out and unpark.
 * The handler at the park site will retry its non-blocking syscall
 * and either succeed, EOF, or re-park if the kernel buffer drained
 * between wake and retry (spurious wake — POSIX permits it). */
static int kai_reactor_socket_drain(KaiFiber **head_ptr, struct pollfd *pfds,
                                    int nfds, short ready_mask) {
    int woken = 0;
    KaiFiber **link = head_ptr;
    while (*link) {
        int fd = (*link)->reactor_wait_pid;
        /* OR every pfds entry's revents for this fd. The same fd can
         * appear in the poll set multiple times (full-duplex sockets
         * with both read and write waiters, or two readers on a
         * shared listener — accept() distributes connections across
         * them). Aggregating revents avoids missing a wake when the
         * ready entry is not the first match. */
        short revents = 0;
        for (int i = 0; i < nfds; i++) {
            if (pfds[i].fd == fd) revents |= pfds[i].revents;
        }
        if (revents & (ready_mask | POLLHUP | POLLERR | POLLNVAL)) {
            KaiFiber *f = *link;
            *link = f->reactor_next;
            f->reactor_next = NULL;
            f->reactor_wait_pid = 0;
            kai_reactor_parked_count--;
            kai_sched_unpark(f);
            woken++;
        } else {
            link = &(*link)->reactor_next;
        }
    }
    return woken;
}

/* Wake every deadline-armed socket-read waiter whose deadline has
 * passed, stamping reactor_wait_status = 1 so the park site returns
 * timeout. Runs AFTER the readiness drain: a socket that turned ready
 * in the same poll is already off the list, so data-just-in-time wins
 * over a coincident deadline. */
static int kai_reactor_socket_read_deadline_drain(uint64_t now) {
    int woken = 0;
    KaiFiber **link = &kai_reactor_socket_read_waiters;
    while (*link) {
        KaiFiber *f = *link;
        if (f->reactor_deadline_ns && f->reactor_deadline_ns <= now) {
            *link = f->reactor_next;
            f->reactor_next = NULL;
            f->reactor_wait_pid = 0;
            f->reactor_wait_status = 1;
            kai_reactor_parked_count--;
            kai_sched_unpark(f);
            woken++;
        } else {
            link = &(*link)->reactor_next;
        }
    }
    return woken;
}

/* Block in poll() until either the SIGCHLD pipe or the file-pool
 * completion pipe fires, a socket fd becomes ready, or the next
 * timer deadline arrives. Promotes every newly-ready fiber to the
 * run queue. Called by kai_sched_park when the ready queue is empty
 * but reactor waiters exist — the dispatch loop's substitute for a
 * dedicated event loop thread. */
static void kai_reactor_wait(void) {
    /* Compute the timeout in ms (poll's resolution). A negative
     * timeout is "wait forever"; a zero timeout polls. The wake
     * deadline is the earliest of the timer wheel head and any
     * deadline-armed socket-read waiter (recv_timeout), so a socket
     * deadline that precedes every timer still bounds the sleep. */
    uint64_t wake_dl = 0;
    if (kai_reactor_timer_head) {
        wake_dl = kai_reactor_timer_head->reactor_deadline_ns;
    }
    for (KaiFiber *f = kai_reactor_socket_read_waiters; f; f = f->reactor_next) {
        if (f->reactor_deadline_ns &&
            (wake_dl == 0 || f->reactor_deadline_ns < wake_dl)) {
            wake_dl = f->reactor_deadline_ns;
        }
    }
    int timeout_ms = -1;
    if (wake_dl) {
        uint64_t now = kai_reactor_now_ns();
        if (wake_dl <= now) {
            timeout_ms = 0;
        } else {
            uint64_t diff_ns = wake_dl - now;
            uint64_t ms = (diff_ns + 999999ULL) / 1000000ULL;  /* ceil */
            if (ms > (uint64_t) INT_MAX) ms = (uint64_t) INT_MAX;
            timeout_ms = (int) ms;
        }
    }

    /* Size the pfds array: 2 self-pipes + optional stdin + N
     * socket-read + M socket-write. Use a small stack buffer for the
     * common case (no sockets) and fall back to a heap alloc when
     * more than ~16 fds are live. */
    int nread  = kai_reactor_count_socket_waiters(kai_reactor_socket_read_waiters);
    int nwrite = kai_reactor_count_socket_waiters(kai_reactor_socket_write_waiters);
    /* 3 self-pipes (sigchld + filepool + signal) + optional stdin
     * (R3) + optional signal-waiter pipe (R4 — same fd as the
     * self-pipe, but kept in the count for clarity). socket waiters
     * grow the set per (fd, direction). */
    int max_fds = 3 + 1 + nread + nwrite;
    struct pollfd  stack_pfds[16];
    struct pollfd *pfds = stack_pfds;
    int heap_alloced = 0;
    if (max_fds > (int) (sizeof(stack_pfds) / sizeof(stack_pfds[0]))) {
        pfds = (struct pollfd *) malloc((size_t) max_fds * sizeof(*pfds));
        if (!pfds) {
            fprintf(stderr, "kai: reactor pfds malloc failed\n");
            exit(1);
        }
        heap_alloced = 1;
    }

    int nfds = 0;
    if (kai_reactor_sigchld_pipe[0] >= 0) {
        pfds[nfds].fd = kai_reactor_sigchld_pipe[0];
        pfds[nfds].events = POLLIN;
        pfds[nfds].revents = 0;
        nfds++;
    }
    if (kai_reactor_filepool_pipe[0] >= 0) {
        pfds[nfds].fd = kai_reactor_filepool_pipe[0];
        pfds[nfds].events = POLLIN;
        pfds[nfds].revents = 0;
        nfds++;
    }
    /* Phase R4: signal self-pipe stays in the poll
     * set for the lifetime of the process. A signal that arrives
     * with no parked waiter is dropped by the drain — that races
     * the v1 sigwait body exactly the same way (an unblocked signal
     * arriving before sigwait() was lost too); the new path adds
     * no new strand-against-handler hazard. */
    if (kai_reactor_signal_pipe[0] >= 0) {
        pfds[nfds].fd = kai_reactor_signal_pipe[0];
        pfds[nfds].events = POLLIN;
        pfds[nfds].revents = 0;
        nfds++;
    }
    /* Phase R3: only register stdin in the poll set
     * while a fiber is parked on it. Otherwise we would wake on
     * every keystroke even when no one is reading, burn CPU, and
     * have no waiter to promote. */
    if (kai_reactor_stdin_waiter != NULL) {
        pfds[nfds].fd = STDIN_FILENO;
        pfds[nfds].events = POLLIN;
        pfds[nfds].revents = 0;
        nfds++;
    }
    /* Phase R2: register every socket waiter's fd. If
     * the same fd shows up in both directions (a fiber reading on a
     * fd while another writes to it — rare in v1 but legal), the fd
     * appears twice in the poll set with disjoint event masks; POSIX
     * permits this and reports revents per-entry. */
    for (KaiFiber *f = kai_reactor_socket_read_waiters; f; f = f->reactor_next) {
        pfds[nfds].fd = f->reactor_wait_pid;
        pfds[nfds].events = POLLIN;
        pfds[nfds].revents = 0;
        nfds++;
    }
    for (KaiFiber *f = kai_reactor_socket_write_waiters; f; f = f->reactor_next) {
        pfds[nfds].fd = f->reactor_wait_pid;
        pfds[nfds].events = POLLOUT;
        pfds[nfds].revents = 0;
        nfds++;
    }
    int rc = poll(pfds, (nfds_t) nfds, timeout_ms);
    if (rc < 0 && errno != EINTR) {
        fprintf(stderr, "kai: reactor poll() failed: %s\n", strerror(errno));
        exit(1);
    }

    /* Drain in a fixed order. Even on EINTR (rc < 0) the timer
     * wheel must be drained because a stray signal could have
     * coincided with a deadline expiry. */
    uint64_t now = kai_reactor_now_ns();
    kai_reactor_timer_drain(now);
    if (rc > 0) {
        /* Self-pipe and stdin paths first (these compare against the
         * fixed fds we know up front). */
        for (int i = 0; i < nfds; i++) {
            if (!(pfds[i].revents & (POLLIN | POLLHUP | POLLERR))) continue;
            if (pfds[i].fd == kai_reactor_sigchld_pipe[0]) {
                kai_reactor_sigchld_drain();
            } else if (pfds[i].fd == kai_reactor_filepool_pipe[0]) {
                kai_reactor_filepool_drain();
            } else if (pfds[i].fd == kai_reactor_signal_pipe[0]) {
                kai_reactor_signal_drain();
            } else if (pfds[i].fd == STDIN_FILENO &&
                       kai_reactor_stdin_waiter != NULL) {
                /* readiness event on stdin: promote
                 * the parked fiber. POLLHUP / POLLERR also count
                 * as wakeups so a closed pipe (EOF) does not
                 * strand the waiter forever. */
                KaiFiber *f = kai_reactor_stdin_waiter;
                kai_reactor_stdin_waiter = NULL;
                kai_reactor_parked_count--;
                kai_sched_unpark(f);
            }
        }
        /* Socket waiters: separate drain pass because the same fd
         * may appear in both directions (and the read/write masks
         * are disjoint). Each drain handles only the matching list. */
        kai_reactor_socket_drain(&kai_reactor_socket_read_waiters,  pfds, nfds, POLLIN);
        kai_reactor_socket_drain(&kai_reactor_socket_write_waiters, pfds, nfds, POLLOUT);
    }
    /* Timeout-armed recv waiters whose deadline elapsed. Unconditional
     * (like the timer drain): a bare poll timeout with no revents still
     * has to expire them. Runs after the readiness drain above. */
    kai_reactor_socket_read_deadline_drain(now);
    /* A SIGCHLD delivered before we entered poll() may not appear
     * in revents (the signal handler ran but the byte arrived
     * after the kernel snapshot). Always attempt a non-blocking
     * waitpid drain too so children that exited during the
     * micro-window before poll() do not strand their fibers. */
    if (kai_reactor_pid_waiters) {
        kai_reactor_sigchld_drain();
    }

    if (heap_alloced) free(pfds);
}

static void kai_sched_enqueue(KaiFiber *f) {
    f->sched_next = NULL;
    if (kai_ready_tail) {
        kai_ready_tail->sched_next = f;
    } else {
        kai_ready_head = f;
    }
    kai_ready_tail = f;
}

static KaiFiber *kai_sched_dequeue(void) {
    KaiFiber *f = kai_ready_head;
    if (!f) return NULL;
    kai_ready_head = f->sched_next;
    if (!kai_ready_head) kai_ready_tail = NULL;
    f->sched_next = NULL;
    return f;
}

/* Forward decl: the trampoline drives a fiber's body and walks its
 * awaiter chain on completion. Defined below so it can call the
 * scheduler primitives + kai_apply. */
static void kai_fiber_trampoline(void);

/* Phase 5 forward decl: link propagation runs in the trampoline's
 * termination tail; the helper itself is defined alongside the
 * Link default handler further down. The reason argument distinguishes
 * Normal (DONE) from Crashed (CANCELLED) and Trapped (a runtime trap)
 * for trap-exit delivery. */
typedef enum {
    KAI_EXIT_NORMAL  = 0,
    KAI_EXIT_CRASHED = 1,
    KAI_EXIT_TRAPPED = 2
} KaiExitReason;

static void kai_link_propagate_terminate(KaiFiber *self, KaiExitReason reason);
/* Tier 2 Monitor — observers learn about target's termination via a
 * single push of `target_pid` into observer->mailbox. Defined
 * alongside the Monitor default handler further down. */
static void kai_monitor_propagate_terminate(KaiFiber *self);

/* Initialise a freshly-allocated KaiFiber's ucontext + private stack.
 * Sets f->ctx so it can be a swapcontext target; fills uc_link as a
 * fallback (the trampoline always exits via setcontext, so uc_link
 * is reachable only on a runtime bug). The thunk slot must already
 * be filled by the caller before the fiber runs. */
#if defined(__APPLE__) || defined(__clang__)
#  pragma clang diagnostic push
#  pragma clang diagnostic ignored "-Wdeprecated-declarations"
#endif

/* Park: caller goes PARKED, control swaps to the head of the run
 * queue. The caller must have already linked itself into a wakeup
 * list (awaiter chain, mailbox waiter list, or a reactor structure)
 * before calling park — otherwise no fiber can ever unpark it.
 *
 * Phase reactor integration: when the ready queue
 * is empty but at least one fiber is parked on the reactor (timer
 * wheel, pid waiter, file-pool waiter), block in `kai_reactor_wait`
 * until an event promotes someone, then redequeue. Deadlock is now
 * `ready queue empty AND reactor empty` — only that combination
 * means no path to forward progress. */
static void kai_sched_park(void) {
    KaiFiber *current = kai_active_fiber;
    /* Mark the caller PARKED up front so the reactor drain helpers
     * (which may run inside kai_reactor_wait below) can promote us
     * back to READY via kai_sched_unpark. The unpark path bails out
     * when state != PARKED, so a fiber whose state is still RUNNING
     * when its deadline fires would be lost. */
    current->state = KAI_FIBER_PARKED;
    kai_parked_count++;

    KaiFiber *next = kai_sched_dequeue();
    while (!next) {
        if (kai_reactor_parked_count > 0) {
            kai_reactor_wait();
            next = kai_sched_dequeue();
            continue;
        }
        fprintf(stderr,
            "kai: deadlock — fiber parked with empty run queue (%d parked total)\n",
            kai_parked_count);
        exit(1);
    }
    if (next == current) {
        /* The reactor wake promoted us before we picked anyone else.
         * Skip the swapcontext (we are still on our own stack) and
         * unwind the parked accounting we just bumped. */
        current->state = KAI_FIBER_RUNNING;
        kai_parked_count--;
        /* also observe a sibling-triggered cancel here.
         * The unpark path from `kai_default_spawn_cancel`'s reactor
         * detach lands here when the canceller is on the same OS
         * thread frame as the reactor wake. */
        kai_check_cancel_yield_point();
        return;
    }
    next->state = KAI_FIBER_RUNNING;
    kai_active_fiber = next;
    swapcontext(&current->ctx, &next->ctx);
    /* see kai_sched_yield: drain pending free on resume. */
    kai_drain_pending_free();
    /* every reactor-driven park resumes here. If a
     * sibling fiber called Spawn.cancel(self) while we were parked,
     * the reactor detach + unpark wakes us and we must observe the
     * cancel before retrying the syscall the park site wrapped.
     * The yield-point check longjmps to `cancel_pad` if the flag is
     * set; otherwise the park site's syscall retry loop continues
     * normally. */
    kai_check_cancel_yield_point();
}

/* Unpark: target PARKED → READY, enqueue at run queue tail. Caller
 * stays RUNNING (does not yield); the unparked fiber runs whenever
 * the scheduler reaches it. No-op if target is not currently
 * PARKED (defensive against double-unpark). */
static void kai_sched_unpark(KaiFiber *target) {
    if (!target || target->state != KAI_FIBER_PARKED) return;
    target->state = KAI_FIBER_READY;
    kai_parked_count--;
    kai_sched_enqueue(target);
}

/* Trampoline: the entry point makecontext installs on every spawned
 * fiber's stack. Reads kai_active_fiber to find itself (set by the
 * dispatcher who swapped in), runs the thunk, walks awaiters, and
 * hands control to the next ready fiber via setcontext.
 *
 * Phase 3 — Cancel landing: setjmp(cancel_pad) before the body runs.
 * The yield-point hook in kai_evidence_lookup* longjmps here when
 * cancel_requested fires; the second-return path skips the body and
 * marks the fiber CANCELLED instead of DONE. cancel_pad_set is the
 * gate the hook reads before attempting the longjmp.
 *
 * RC contract: f->thunk is owned by f for f's entire lifetime;
 * kai_apply consumes, so the trampoline incref's the thunk
 * before each invocation to keep f->thunk's lifetime independent of
 * the call. kai_free_value's KAI_FIBER branch decrefs both thunk and
 * result when f's RC drops. */
static void kai_fiber_trampoline(void) {
    KaiFiber *self = kai_active_fiber;
    /* First entry follows a setcontext from another fiber's
     * trampoline tail or a swap from yield/park. Drain any pending
     * struct free left behind by the previous fiber's
     * `kai_decref(self->value)` before we touch our own state. */
    kai_drain_pending_free();
    if (setjmp(self->cancel_pad) == 0) {
        self->cancel_pad_set = 1;
        /* kai_apply consumes: give it its own ref, keep f->thunk. */
        self->result = kai_apply(kai_incref(self->thunk), 0, NULL);
        self->cancel_pad_set = 0;
        self->state  = KAI_FIBER_DONE;
    } else {
        /* Cancel or trap landing: the yield-point hook, the default
         * Cancel handler, or kai_trap_abort longjmped here. The body
         * did not finish; result stays NULL. `trapped` distinguishes
         * a runtime trap (a bug) from cooperative cancellation. */
        self->cancel_pad_set = 0;
        self->state = KAI_FIBER_CANCELLED;
    }

    /* Phase 5 — Link propagation. Walk the linked chain. For each
     * peer, behaviour depends on the peer's trap_exit flag (Tier 2):
     *   - trap_exit=0 (default): set cancel_requested (current
     *     behaviour, delivered at the peer's next yield-point hook).
     *   - trap_exit=1: push a "Normal"/"Crashed"/"Trapped" string
     *     into the peer's mailbox so the peer can react in user code
     *     instead of being cancelled.
     * The exit reason: DONE → Normal, trapped → Trapped, otherwise
     * CANCELLED → Crashed. */
    kai_link_propagate_terminate(self,
        self->state == KAI_FIBER_DONE ? KAI_EXIT_NORMAL
        : self->trapped ? KAI_EXIT_TRAPPED : KAI_EXIT_CRASHED);

    /* Tier 2 Monitor — push our pid into each observer's mailbox.
     * Observers do not get cancel_requested set; monitors are
     * unidirectional and fault-isolated. */
    kai_monitor_propagate_terminate(self);

    /* Wake awaiters. Each was parked in Spawn.await (Phase 2.3) or
     * Spawn.select (Phase 2.3). Walk the chain, clearing each
     * awaiter's next-link before unparking so a re-park does not see
     * stale links. */
    KaiFiber *a = self->awaiters_head;
    self->awaiters_head = NULL;
    while (a) {
        KaiFiber *nx = a->awaiters_next;
        a->awaiters_next = NULL;
        kai_sched_unpark(a);
        a = nx;
    }

    /* drop the scheduler-side incref on our wrapper, taken
     * by `kai_default_spawn_spawn` before enqueue. Pairs `enqueue`
     * with this single decref. If the user already discarded their
     * Fiber[T] handle, this brings RC to 0 and `kai_free_value`
     * defers the struct/stack free into `kai_pending_free` (we are
     * still standing on this fiber's stack); the next fiber's drain
     * hook reaps it. If awaiters or the user still hold the handle,
     * the wrapper survives this decref and is freed later by their
     * own drops. */
    if (self->value) {
        kai_decref(self->value);
    }

    /* Hand control to the next ready fiber. Awaiters we just woke
     * are now in the queue; the FIFO discipline picks the oldest
     * ready (which may be one of them, or main, or a sibling).
     *
     * if the queue is empty here but reactor waiters
     * remain (timer wheel, pid map, file-pool list), block in
     * kai_reactor_wait until a wake event promotes someone before
     * declaring deadlock. */
    KaiFiber *next = kai_sched_dequeue();
    while (!next) {
        if (kai_reactor_parked_count > 0) {
            kai_reactor_wait();
            next = kai_sched_dequeue();
            continue;
        }
        fprintf(stderr,
            "kai: fiber finished with empty run queue (%d parked) — deadlock\n",
            kai_parked_count);
        exit(1);
    }
    next->state = KAI_FIBER_RUNNING;
    kai_active_fiber = next;
    setcontext(&next->ctx);
    /* setcontext does not return. */
}
#if defined(__APPLE__) || defined(__clang__)
#  pragma clang diagnostic pop
#endif

/* Walk a fiber's linked chain at termination. For each peer:
 *   - if peer has trap_exit=1 AND a current mailbox, push a
 *     "Normal" or "Crashed" KAI_STR (per `reason`) into the
 *     mailbox. The peer learns of the termination in user code
 *     and is NOT cancelled.
 *   - otherwise, set cancel_requested (the v1 default — delivered
 *     at the peer's next yield-point hook).
 * In either branch, remove our back-link from the peer's chain so
 * the peer's own future termination doesn't re-enter our (now-
 * freed) chain. Each KaiLinkNode is freed as the walk passes it. */
static void kai_link_propagate_terminate(KaiFiber *self, KaiExitReason reason) {
    KaiLinkNode *ln = self->linked_head;
    self->linked_head = NULL;
    while (ln) {
        KaiLinkNode *next = ln->next;
        KaiFiber *peer = ln->peer;
        if (peer) {
            if (peer->trap_exit && peer->mailbox) {
                /* Trap-exit delivery: push the reason string into the
                 * peer's mailbox. The mailbox holds an owning ref on
                 * each msg (kai_mailbox_push convention via
                 * mailbox_send's incref). Wake any parked receiver
                 * — that's exactly what kai_mailbox_push already does
                 * via its recv_waiter handoff. */
                if (reason == KAI_EXIT_TRAPPED) {
                    char buf[256];
                    snprintf(buf, sizeof(buf), "Trapped: %s",
                             self->trap_msg ? self->trap_msg : "runtime trap");
                    kai_mailbox_push(peer->mailbox, kai_str(buf));
                } else {
                    const char *txt = (reason == KAI_EXIT_NORMAL) ? "Normal" : "Crashed";
                    kai_mailbox_push(peer->mailbox, kai_str(txt));
                }
            } else {
                peer->cancel_requested = 1;
            }
            /* Remove our back-link from peer's chain (linear scan;
             * v1 chains are short — typically 1-2 entries). */
            KaiLinkNode **slot = &peer->linked_head;
            while (*slot) {
                if ((*slot)->peer == self) {
                    KaiLinkNode *rm = *slot;
                    *slot = rm->next;
                    free(rm);
                    break;
                }
                slot = &(*slot)->next;
            }
        }
        free(ln);
        ln = next;
    }
}

/* Tier 2 Monitor — walk the target fiber's monitor chain at
 * termination. For each (observer, target_pid) entry, push
 * target_pid into observer->mailbox and free the node.
 * Observers without a current mailbox silently drop the
 * delivery (matching trap-exit's "no-mailbox falls back" shape;
 * monitors do not propagate faults so there is no cancel-side
 * fallback to take). The cause distinction (Normal / Crashed) is
 * not encoded in the v1 message — observers that need it can pair
 * Monitor with Link+trap_exit, which delivers the
 * "Normal"/"Crashed" string into the same mailbox. */
static void kai_monitor_propagate_terminate(KaiFiber *self) {
    KaiMonitorNode *mn = self->monitor_head;
    self->monitor_head = NULL;
    while (mn) {
        KaiMonitorNode *next = mn->next;
        KaiFiber *observer = mn->observer;
        if (observer && observer->mailbox && mn->target_pid) {
            /* kai_mailbox_push takes ownership of the incref we
             * stamped at kai_monitor_add time — we hand the ref
             * to the mailbox and don't decref locally. */
            kai_mailbox_push(observer->mailbox, mn->target_pid);
        } else if (mn->target_pid) {
            /* No mailbox to deliver into — drop our owning ref so
             * the pid value can be reclaimed. */
            kai_decref(mn->target_pid);
        }
        free(mn);
        mn = next;
    }
}

/* (typedef forward-declared above, before KaiFiber.) */
struct KaiEvidence {
    KaiEvidence *parent;
    const char  *eff_label;     /* canonical effect name (literal or interned). */
    void        *handler;       /* *Ev<Eff> struct; opaque to the runtime. */
    /* m7a #6e: handle's setjmp target + slot to deposit the discarded
     * clause's return value. Set by kai_evidence_push_with_jmp; the
     * op-call site reads them via kai_evidence_lookup_node when
     * status stays UNRESUMED after the clause returns, then longjmps
     * with the clause's value as the handle's body result. NULL when
     * the handle didn't allocate a jmp_buf (the m7a #7 default
     * handlers always resume, so they never longjmp). */
    jmp_buf     *handle_jmp;
    KaiValue   **discard_slot;
};

/* Pop the topmost Evidence node. The compiled `handle` epilogue
 * always pairs with a matching push (Doc C §*Per-fiber isolation*
 * balance invariant). Pop on an empty stack is a compiler bug; it
 * silently no-ops here so a malformed prologue/epilogue cannot
 * corrupt unrelated memory. */
static void kai_evidence_pop(void) {
    KaiFiber *f = kai_current_fiber();
    if (f->evidence_top != NULL) {
        f->evidence_top = f->evidence_top->parent;
    }
}

/* Walk the current fiber's stack and return the innermost handler
 * for `eff_label`. Returns NULL if no matching handler is in
 * scope — which would indicate a compiler bug, since the type
 * checker rejects unhandled effects. The fast path is pointer
 * equality (most labels are literal strings shared at the call
 * site); strcmp is the fallback for edge cases like dynamically-
 * generated label strings. */

/* mirror of the compiler-emitted `struct EvCancel` so
 * the runtime can dispatch `Cancel.raise()` synthetically when a
 * sibling-initiated cancel lands at a yield point with a user
 * `with Cancel { raise(_) -> ... }` handler in scope. The compiler
 * emits the same layout in every translation unit that imports the
 * Cancel effect (see the EvCancel struct in the generated C); the
 * prefix (`handler_id`, `env`, `state`, then op fn pointers) is
 * fixed by the Ev-struct convention documented in
 * `docs/effects-impl.md` §*Evidence layout*. Since Cancel has a
 * single op (`raise`), the runtime mirror is two pointers wide and
 * stable across compiler versions within an edition. */
typedef struct KaiRtEvCancel KaiRtEvCancel;
struct KaiRtEvCancel {
    KaiHandlerId handler_id;
    void        *env;
    KaiValue    *state;
    KaiValue   *(*raise)(KaiRtEvCancel *self, KaiCont *k);
};

/* Walk the current fiber's evidence stack and, if a user `with Cancel`
 * handler is in scope, dispatch its `raise` clause and longjmp to the
 * handle's landing pad — the call does not return. Returns 0 when no
 * user handler is in scope, leaving the caller to pick its own
 * fallback (cancel pad, banner, exit).
 *
 * A user handler is one with a live `handle_jmp`; default Cancel
 * handlers allocate no jmp_buf because they never longjmp out of their
 * clause. The walk skips `in_dispatch_node` so a Cancel handler that is
 * itself mid-dispatch resolves to an outer Cancel frame instead of
 * recursing into itself — the same per-fiber rule
 * `kai_evidence_lookup_node` enforces for user-driven dispatch. */
static int kai_cancel_dispatch_user_handler(void) {
    KaiFiber    *f    = kai_current_fiber();
    KaiEvidence *node = f->evidence_top;
    KaiEvidence *user_node = NULL;
    while (node) {
        if (node != f->in_dispatch_node
            && node->handle_jmp != NULL
            && node->eff_label
            && strcmp(node->eff_label, "Cancel") == 0) {
            user_node = node;
            break;
        }
        node = node->parent;
    }
    if (user_node == NULL) return 0;

    /* Mirrors the op-call shape emitted for `Cancel.raise()`: bind an
     * identity continuation, mark the node in-dispatch across the call,
     * invoke the clause, and — `resume` discarded, the only legal
     * outcome because raise() returns `Nothing` — store the discarded
     * value, pop evidence, and longjmp to the handle's landing pad. */
    KaiRtEvCancel *ev = (KaiRtEvCancel *) user_node->handler;
    KaiCont k;
    kai_cont_init_identity(&k, ev->handler_id);

    KaiEvidence *saved_disp = f->in_dispatch_node;
    f->in_dispatch_node = user_node;
    KaiValue *op_r = ev->raise(ev, &k);
    f->in_dispatch_node = saved_disp;

    if (k.status == KAI_CONT_UNRESUMED && user_node->handle_jmp != NULL) {
        *user_node->discard_slot = op_r;
        kai_evidence_pop();
        longjmp(*user_node->handle_jmp, 1);
        /* Unreachable. */
    }

    /* Defensive: a Cancel clause that calls `resume(_)` is a compiler
     * bug — raise() returns Nothing, so there is no value to feed back.
     * Report no handler so the caller takes its terminal path. */
    return 0;
}

/* Deliver a requested cancellation at a yield point. Every effect-op
 * call goes through a kai_evidence_lookup* function, which makes those
 * the natural delivery points. With the pad unset (the root fiber, or
 * outside trampoline scope) the check falls through and dispatch
 * proceeds normally; a later `Cancel.raise()` still reaches the default
 * handler. */
static void kai_check_cancel_yield_point(void) {
    KaiFiber *f = kai_current_fiber();
    if (!(f->cancel_requested && !f->cancel_delivered && f->cancel_pad_set)) {
        return;
    }

    /* Delivered marker is flipped *before* invoking the clause. The
     * clause body may call into ops that re-enter
     * kai_check_cancel_yield_point — without the early flip those
     * re-entries would see the flag still set and try to dispatch
     * again. */
    f->cancel_delivered = 1;

    (void) kai_cancel_dispatch_user_handler();

    /* No user handler in scope (or a clause that illegally resumed):
     * fall back to the pad — the trampoline's second return marks the
     * fiber CANCELLED and continues with the awaiter walk. */
    longjmp(f->cancel_pad, 1);
    /* Unreachable. */
}

#if defined(__GNUC__) || defined(__clang__)
#  pragma GCC diagnostic pop
#endif

#endif /* KAI_RUNTIME_H */
