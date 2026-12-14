/* Fragment of runtime.h; include runtime.h, never this file. */

/* Without SOCK_CLOEXEC a fork on another thread can land between the call
 * and the fcntl; only children of `Process` are covered in that window. */
#if KAI_HOST_SOCKETS
static int _kai_socket(int domain, int type, int protocol) {
#if defined(SOCK_CLOEXEC)
    return socket(domain, type | SOCK_CLOEXEC, protocol);
#else
    int fd = socket(domain, type, protocol);
    if (fd >= 0) fcntl(fd, F_SETFD, FD_CLOEXEC);
    return fd;
#endif
}

static int _kai_accept(int lfd, struct sockaddr *addr, socklen_t *len) {
#if defined(__linux__)
    return accept4(lfd, addr, len, SOCK_CLOEXEC);
#else
    int fd = accept(lfd, addr, len);
    if (fd >= 0) fcntl(fd, F_SETFD, FD_CLOEXEC);
    return fd;
#endif
}
#endif

/* `_kai_spawn_seal_fds` leaves a spawned child no descriptor above stderr,
 * whoever opened it and whatever the descriptor limit. It runs after the
 * stdio file actions, whose targets it keeps. Returns 0 or an errno. */
#if KAI_HOST_PROCESS
#if defined(__APPLE__)
/* Under POSIX_SPAWN_CLOEXEC_DEFAULT a standard descriptor no file action
 * names is closed too, so the inherited ones are named explicitly. */
static int _kai_spawn_keep_stdio(posix_spawn_file_actions_t *fa, int fd) {
    if (fcntl(fd, F_GETFD) < 0) return 0;
    return posix_spawn_file_actions_addinherit_np(fa, fd);
}

static int _kai_spawn_seal_fds(posix_spawn_file_actions_t *fa, short *flags) {
    (void) fa;
    *flags |= POSIX_SPAWN_CLOEXEC_DEFAULT;
    return 0;
}
#else
static int _kai_spawn_keep_stdio(posix_spawn_file_actions_t *fa, int fd) {
    (void) fa;
    (void) fd;
    return 0;
}

#if defined(__GLIBC__) && (__GLIBC__ > 2 || (__GLIBC__ == 2 && __GLIBC_MINOR__ >= 34))
static int _kai_spawn_seal_fds(posix_spawn_file_actions_t *fa, short *flags) {
    (void) flags;
    return posix_spawn_file_actions_addclosefrom_np(fa, 3);
}
#else
/* Without a close-from file action the parent marks its own descriptors
 * close-on-exec, which also reaches children forked outside `Process`. */
#if defined(__linux__)
struct _kai_dirent64 {
    uint64_t d_ino;
    int64_t d_off;
    unsigned short d_reclen;
    unsigned char d_type;
    char d_name[];
};

static int _kai_fd_of_name(const char *s) {
    int fd = 0;
    for (; *s >= '0' && *s <= '9'; s++) fd = fd * 10 + (*s - '0');
    return *s ? -1 : fd;
}

static int _kai_seal_listed_fds(void) {
    int dir = open("/proc/self/fd", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (dir < 0) return kai_errno();
    union { uint64_t align; char bytes[512]; } buf;
    long n;
    while ((n = syscall(SYS_getdents64, dir, buf.bytes, sizeof buf.bytes)) > 0) {
        for (long off = 0; off < n;) {
            const struct _kai_dirent64 *d = (const struct _kai_dirent64 *) (buf.bytes + off);
            int fd = _kai_fd_of_name(d->d_name);
            if (fd > 2) fcntl(fd, F_SETFD, FD_CLOEXEC);
            off += d->d_reclen;
        }
    }
    int e = n < 0 ? kai_errno() : 0;
    close(dir);
    return e;
}

/* Kernels without CLOSE_RANGE_CLOEXEC refuse the call; /proc covers them. */
static int _kai_seal_fds(void) {
#if defined(SYS_close_range)
    if (syscall(SYS_close_range, 3u, ~0u, 1u << 2 /* CLOSE_RANGE_CLOEXEC */) == 0) return 0;
#endif
    return _kai_seal_listed_fds();
}
#else
static int _kai_seal_fds(void) {
    long limit = sysconf(_SC_OPEN_MAX);
    for (int fd = 3; fd < limit; fd++) fcntl(fd, F_SETFD, FD_CLOEXEC);
    return 0;
}
#endif

static int _kai_spawn_seal_fds(posix_spawn_file_actions_t *fa, short *flags) {
    (void) fa;
    (void) flags;
    return _kai_seal_fds();
}
#endif
#endif
#endif
