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

/* `_kai_child_drop_fds(keep)` runs between fork and exec, so it makes
 * async-signal-safe calls only. It leaves no descriptor above stderr to
 * survive the exec; `keep` must already be close-on-exec. Returns 0 or an
 * errno. The open descriptors are enumerated rather than counted up to the
 * descriptor limit, which may be huge, or lower than a descriptor already
 * open. */
#if KAI_HOST_PROCESS
#if defined(__APPLE__)
static int _kai_child_drop_fds(int keep) {
    struct proc_fdinfo open_fds[64];
    int closed;
    do {
        int n = proc_pidinfo(getpid(), PROC_PIDLISTFDS, 0, open_fds, (int) sizeof open_fds);
        if (n <= 0) return kai_errno();
        closed = 0;
        for (int i = 0; i < n / (int) sizeof open_fds[0]; i++) {
            int fd = open_fds[i].proc_fd;
            if (fd > 2 && fd != keep && close(fd) == 0) closed++;
        }
    } while (closed > 0);
    return 0;
}
#elif defined(__linux__)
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

static int _kai_child_seal_listed_fds(void) {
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
static int _kai_child_drop_fds(int keep) {
    (void) keep;
#if defined(SYS_close_range)
    if (syscall(SYS_close_range, 3u, ~0u, 1u << 2 /* CLOSE_RANGE_CLOEXEC */) == 0) return 0;
#endif
    return _kai_child_seal_listed_fds();
}
#else
static int _kai_child_drop_fds(int keep) {
    (void) keep;
    long limit = sysconf(_SC_OPEN_MAX);
    for (int fd = 3; fd < limit; fd++) fcntl(fd, F_SETFD, FD_CLOEXEC);
    return 0;
}
#endif
#endif
