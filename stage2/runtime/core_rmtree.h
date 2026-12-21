/* Recursive removal. It descends with openat on directory descriptors, opens
 * every directory with O_NOFOLLOW and removes with unlinkat, so an entry
 * swapped for a link mid-walk is unlinked as a link and never followed. */

#define KAI_RM_GONE   0
#define KAI_RM_PUSHED (-1)

typedef struct { DIR *d; size_t plen, name_off; int dirty; } KaiRmFrame;

/* `path` names the entry being handled, for the error message. */
typedef struct {
    char *path; size_t len, cap;
    KaiRmFrame *fr; size_t n, fcap;
} KaiRmState;

static void *_kai_rm_grow(void *p, size_t bytes) {
    void *q = realloc(p, bytes);
    if (!q) { kai_eprintf("kai: out of memory\n"); kai_exit(1); }
    return q;
}

/* Appends `name` to the path and returns the offset of the name in it. */
static size_t _kai_rm_path_add(KaiRmState *st, const char *name) {
    size_t nl = strlen(name);
    int slash = st->len > 0 && st->path[st->len - 1] != '/';
    if (st->len + slash + nl + 1 > st->cap) {
        while (st->len + slash + nl + 1 > st->cap) st->cap *= 2;
        st->path = (char *) _kai_rm_grow(st->path, st->cap);
    }
    if (slash) st->path[st->len++] = '/';
    size_t off = st->len;
    memcpy(st->path + off, name, nl + 1);
    st->len += nl;
    return off;
}

static void _kai_rm_path_cut(KaiRmState *st, size_t len) {
    st->len = len;
    st->path[len] = '\0';
}

static int _kai_rm_push(KaiRmState *st, int fd, size_t keep, size_t name_off) {
    DIR *d = fdopendir(fd);
    if (!d) { int e = kai_errno(); close(fd); return e; }
    if (st->n == st->fcap) {
        st->fcap = st->fcap ? st->fcap * 2 : 16;
        st->fr = (KaiRmFrame *) _kai_rm_grow(st->fr, st->fcap * sizeof(KaiRmFrame));
    }
    st->fr[st->n++] = (KaiRmFrame){ d, keep, name_off, 0 };
    return KAI_RM_PUSHED;
}

/* unlinkat for a non-directory; an absent entry counts as removed. */
static int _kai_rm_unlink(int pfd, const char *name) {
    if (unlinkat(pfd, name, 0) == 0) return KAI_RM_GONE;
    int e = kai_errno();
    return e == ENOENT ? KAI_RM_GONE : e;
}

/* Pushes the directory `name` as a frame; ENOTDIR or ELOOP when it is not one. */
static int _kai_rm_descend(KaiRmState *st, int pfd, const char *name, size_t keep, size_t name_off) {
    int fd = openat(pfd, name, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    if (fd >= 0) return _kai_rm_push(st, fd, keep, name_off);
    int e = kai_errno();
    return e == ENOENT ? KAI_RM_GONE : e;
}

/* Removes the entry `name` of `pfd`, or pushes it when it is a directory;
 * otherwise an errno. The retries cover an entry that changes kind between the
 * two calls; unlinking a directory fails with EISDIR or EPERM. */
static int _kai_rm_entry(KaiRmState *st, int pfd, const char *name, size_t keep, size_t name_off, int is_dir) {
    int unl = 0;
    for (int attempt = 0; attempt < 4; attempt++) {
        if (!is_dir) {
            unl = _kai_rm_unlink(pfd, name);
            if (unl != EISDIR && unl != EPERM) return unl;
        }
        int r = _kai_rm_descend(st, pfd, name, keep, name_off);
        if (r != ENOTDIR && r != ELOOP) return r;
        if (unl == EPERM) return EPERM;
        is_dir = 0;
    }
    return ELOOP;
}

/* Removes the children of the top frame until one is a directory to descend
 * into (KAI_RM_PUSHED) or the stream ends (KAI_RM_GONE); otherwise an errno. */
static int _kai_rm_drain(KaiRmState *st) {
    size_t top = st->n - 1;
    DIR *d = st->fr[top].d;
    struct dirent *e;
    /* A tolerated race leaves errno set, so it is cleared before each read. */
    while ((kai_set_errno(0), e = readdir(d)) != NULL) {
        const char *nm = e->d_name;
        if (strcmp(nm, ".") == 0 || strcmp(nm, "..") == 0) continue;
        size_t keep = st->len;
        size_t off = _kai_rm_path_add(st, nm);
#ifdef DT_DIR
        int r = _kai_rm_entry(st, dirfd(d), nm, keep, off, e->d_type == DT_DIR);
#else
        int r = _kai_rm_entry(st, dirfd(d), nm, keep, off, 0);
#endif
        if (r != KAI_RM_GONE) return r;
        _kai_rm_path_cut(st, keep);
        st->fr[top].dirty = 1;
    }
    return kai_errno();
}

/* Removes the drained directory of the top frame from its parent. A stream
 * that lost entries while being read is rewound first, as it may have skipped
 * some. */
static int _kai_rm_finish(KaiRmState *st, int root_pfd) {
    KaiRmFrame f = st->fr[st->n - 1];
    if (f.dirty) {
        st->fr[st->n - 1].dirty = 0;
        rewinddir(f.d);
        return 0;
    }
    closedir(f.d);
    st->n--;
    int up = st->n > 0 ? dirfd(st->fr[st->n - 1].d) : root_pfd;
    if (unlinkat(up, st->path + f.name_off, AT_REMOVEDIR) != 0) {
        int e = kai_errno();
        if (e != ENOENT) return e;
    }
    if (st->n > 0) {
        _kai_rm_path_cut(st, f.plen);
        st->fr[st->n - 1].dirty = 1;
    }
    return 0;
}

/* Removes the entry of `pfd` that starts at `base_off` of the path; 0 or an
 * errno, with the failing entry left in the path. */
static int _kai_rm_tree(KaiRmState *st, int pfd, size_t base_off) {
    int r = _kai_rm_entry(st, pfd, st->path + base_off, 0, base_off, 0);
    if (r > 0) return r;
    while (st->n > 0) {
        r = _kai_rm_drain(st);
        if (r == KAI_RM_GONE) r = _kai_rm_finish(st, pfd);
        if (r > 0) return r;
    }
    return 0;
}

static KaiValue *_kai_rm_ok(void) {
    return kai_variant_u(2, "Ok", 1, 0, (KaiVarSlot[]){{.ptr = kai_unit()}});
}

static KaiValue *_kai_rm_refuse(const char *msg) {
    return kai_variant_u(3, "Err", 1, 0, (KaiVarSlot[]){{.ptr = kai_str(msg)}});
}

/* Why `path[0..len)` is not removable, or NULL; `base_off` gets the start of
 * its last component. */
static const char *_kai_rm_split(const char *path, size_t len, size_t *base_off) {
    size_t off = len;
    while (off > 0 && path[off - 1] != '/') off--;
    *base_off = off;
    if (len == 0) return "dir_remove_all: empty path";
    const char *base = path + off;
    size_t n = len - off;
    if (n == 0 || (n == 1 && base[0] == '.') || (n == 2 && base[0] == '.' && base[1] == '.'))
        return "dir_remove_all: refusing to remove '/', '.' or '..'";
    return NULL;
}

/* The parent is resolved as any path is; only the last component and what is
 * below it are never followed. A missing parent means there is nothing to
 * remove. */
static KaiValue *_kai_rm_run(const char *path, size_t len, size_t base_off) {
    KaiRmState st = { NULL, len, len + 64, NULL, 0, 0 };
    st.path = (char *) _kai_rm_grow(NULL, st.cap);
    memcpy(st.path, path, len);
    st.path[len] = '\0';
    char *parent = (char *) _kai_rm_grow(NULL, base_off + 2);
    memcpy(parent, path, base_off);
    strcpy(parent + base_off, base_off == 0 ? "." : "");
    KaiValue *r;
    int pfd = open(parent, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (pfd < 0) {
        int err = kai_errno();
        r = err == ENOENT || err == ENOTDIR ? _kai_rm_ok() : _kai_fs_err(parent, strlen(parent), err);
    } else {
        int err = _kai_rm_tree(&st, pfd, base_off);
        r = err == 0 ? _kai_rm_ok() : _kai_fs_err(st.path, st.len, err);
        while (st.n > 0) closedir(st.fr[--st.n].d);
        close(pfd);
    }
    free(parent);
    free(st.fr);
    free(st.path);
    return r;
}

/* dir_remove_all(path) : Result[Unit, String] — removes `path` and its tree;
 * a symlink is unlinked, never followed; an absent path is Ok. */
static KaiValue *kai_core_dir_remove_all(KaiValue *path) {
    KaiValue *r;
    if (!path || path->tag != KAI_STR) {
        r = _kai_rm_refuse("dir_remove_all: path is not a String");
    } else {
        const char *b = path->as.s.bytes;
        size_t len = path->as.s.len, base_off = 0;
        while (len > 1 && b[len - 1] == '/') len--;
        const char *why = _kai_rm_split(b, len, &base_off);
        r = why ? _kai_rm_refuse(why) : _kai_rm_run(b, len, base_off);
    }
    if (path) kai_decref(path);
    return r;
}
