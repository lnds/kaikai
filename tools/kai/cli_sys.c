/* POSIX calls the kai CLI needs that the runtime does not expose. */
#define _XOPEN_SOURCE 700
#define _DEFAULT_SOURCE
#define _DARWIN_C_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <ftw.h>
#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#ifdef __APPLE__
#include <sys/clonefile.h>
#endif
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <poll.h>
#include <time.h>
#include <unistd.h>

int64_t kaicli_mtime(const char *path) {
    struct stat st;
    return stat(path, &st) == 0 ? (int64_t) st.st_mtime : -1;
}

int64_t kaicli_size(const char *path) {
    struct stat st;
    return stat(path, &st) == 0 ? (int64_t) st.st_size : -1;
}

/* What tells one state of a file from the next without reading it: size,
   modification and change times to the nanosecond, and inode. Empty when
   it cannot be stat'ed. */
const char *kaicli_stat_id(const char *path) {
    static char buf[128];
    struct stat st;
    if (stat(path, &st) != 0) return "";
#ifdef __APPLE__
    long long mn = st.st_mtimespec.tv_nsec, cn = st.st_ctimespec.tv_nsec;
#else
    long long mn = st.st_mtim.tv_nsec, cn = st.st_ctim.tv_nsec;
#endif
    snprintf(buf, sizeof(buf), "%lld %lld.%09lld %lld.%09lld %llu", (long long) st.st_size,
             (long long) st.st_mtime, mn, (long long) st.st_ctime, cn, (unsigned long long) st.st_ino);
    return buf;
}

/* True when the file was last written and last changed more than two
   seconds ago: a later write then shows in its times on any filesystem,
   however coarse its clock. */
int kaicli_settled(const char *path) {
    struct stat st;
    time_t now = time(NULL);
    return stat(path, &st) == 0 && st.st_mtime + 2 < now && st.st_ctime + 2 < now;
}

/* True when the file was last written and last changed strictly before
   `mark` was written. A file whose clock keeps whole seconds is compared
   by the second, so a write in the mark's own second counts as later. */
int kaicli_before(const char *path, const char *mark) {
    struct stat st, mk;
    if (stat(path, &st) != 0 || stat(mark, &mk) != 0) return 0;
#ifdef __APPLE__
    long long mn = st.st_mtimespec.tv_nsec, cn = st.st_ctimespec.tv_nsec, kn = mk.st_mtimespec.tv_nsec;
#else
    long long mn = st.st_mtim.tv_nsec, cn = st.st_ctim.tv_nsec, kn = mk.st_mtim.tv_nsec;
#endif
    long long ms = st.st_mtime, cs = st.st_ctime, ks = mk.st_mtime;
    int ctime_later = cs > ms || (cs == ms && cn > mn);
    long long s = ctime_later ? cs : ms, n = ctime_later ? cn : mn;
    if (mn == 0 && cn == 0) return s < ks;
    return s < ks || (s == ks && n < kn);
}

/* True when both files hold the same bytes. */
int kaicli_same_bytes(const char *a, const char *b) {
    struct stat sa, sb;
    if (stat(a, &sa) != 0 || stat(b, &sb) != 0 || sa.st_size != sb.st_size) return 0;
    FILE *fa = fopen(a, "rb"), *fb = fopen(b, "rb");
    int same = fa && fb;
    char ba[65536], bb[65536];
    while (same) {
        size_t na = fread(ba, 1, sizeof(ba), fa), nb = fread(bb, 1, sizeof(bb), fb);
        if (na != nb || memcmp(ba, bb, na) != 0) same = 0;
        if (na == 0) break;
    }
    if (fa) fclose(fa);
    if (fb) fclose(fb);
    return same;
}

/* True when the file holds `text` followed by a NUL: the form a name has in an
   object's string table, also when it ends a longer one. A file that cannot be
   read may hold it. */
int kaicli_has_cstring(const char *path, const char *text) {
    int fd = open(path, O_RDONLY);
    if (fd < 0) return 1;
    struct stat st;
    int found = 1;
    if (fstat(fd, &st) == 0) {
        size_t n = strlen(text) + 1, size = (size_t) st.st_size;
        if (size < n) {
            found = 0;
        } else {
            const char *map = mmap(NULL, size, PROT_READ, MAP_PRIVATE, fd, 0);
            if (map != MAP_FAILED) {
                const char *p = map, *end = map + size - n + 1;
                found = 0;
                while (!found && (p = memchr(p, text[0], (size_t) (end - p))) != NULL) {
                    found = memcmp(p, text, n) == 0;
                    p++;
                }
                munmap((void *) map, size);
            }
        }
    }
    close(fd);
    return found;
}

/* Copy `from` to `to` with its mode, through a sibling renamed into place:
   a reader sees the old file or the new one, and a binary that already
   ran is never rewritten under its inode. */
int kaicli_copy_file(const char *from, const char *to) {
    struct stat st;
    char part[4096];
    if (stat(from, &st) != 0 || snprintf(part, sizeof(part), "%s.%ld.part", to, (long) getpid()) >= (int) sizeof(part)) return 0;
#ifdef __APPLE__
    /* A clone shares the blocks; it also takes the source's time, so the time is reset.
       Where the filesystem cannot clone, the bytes are copied below. */
    unlink(part);
    if (S_ISREG(st.st_mode) && clonefile(from, part, CLONE_NOOWNERCOPY) == 0) {
        if (chmod(part, st.st_mode & 0777) == 0 && utimensat(AT_FDCWD, part, NULL, 0) == 0 && rename(part, to) == 0) return 1;
        unlink(part);
    }
#endif
    int in = open(from, O_RDONLY);
    if (in < 0) return 0;
    int out = open(part, O_WRONLY | O_CREAT | O_TRUNC, st.st_mode & 0777);
    if (out < 0) { close(in); return 0; }
    char buf[65536];
    ssize_t n;
    int ok = 1;
    while (ok && (n = read(in, buf, sizeof(buf))) > 0) {
        for (ssize_t off = 0; ok && off < n; ) {
            ssize_t w = write(out, buf + off, (size_t) (n - off));
            if (w < 0) ok = 0; else off += w;
        }
    }
    if (n < 0) ok = 0;
    close(in);
    if (fchmod(out, st.st_mode & 0777) != 0) ok = 0;
    if (close(out) != 0) ok = 0;
    if (ok && rename(part, to) != 0) ok = 0;
    if (!ok) unlink(part);
    return ok;
}

/* Marks a kept file as used, unless it was marked within the last minute. */
static void used_now(const char *path) {
    struct stat st;
    if (stat(path, &st) == 0 && time(NULL) - st.st_mtime >= 60)
        (void) utimensat(AT_FDCWD, path, NULL, 0);
}

/* `ln -f from to`. A free `to` takes the link directly; one that exists is
   replaced through a sibling renamed into place. */
int kaicli_link_file(const char *from, const char *to) {
    if (link(from, to) == 0) return 1;
    if (errno != EEXIST) return 0;
    char part[4096];
    if (snprintf(part, sizeof(part), "%s.%ld.part", to, (long) getpid()) >= (int) sizeof(part)) return 0;
    unlink(part);
    if (link(from, part) != 0) return 0;
    if (rename(part, to) != 0) { unlink(part); return 0; }
    return 1;
}

/* Work queued on files and done on several threads: a directory entry costs
   enough that a few hundred are worth it. */
#define LINKERS 8
#define SWEEPERS 4
static struct { char *from, *to; } *links;
static size_t link_n, link_cap, link_next;
static pthread_mutex_t link_lock = PTHREAD_MUTEX_INITIALIZER;

int kaicli_remove_tree(const char *path);

void kaicli_link_add(const char *from, const char *to) {
    if (link_n == link_cap) {
        link_cap = link_cap ? 2 * link_cap : 64;
        links = realloc(links, link_cap * sizeof *links);
        if (!links) abort();
    }
    links[link_n].from = strdup(from);
    links[link_n].to = strdup(to);
    if (!links[link_n].from || !links[link_n].to) abort();
    link_n++;
}

/* The next queued entry, or `link_n` when none is left. */
static size_t queue_take(void) {
    pthread_mutex_lock(&link_lock);
    size_t i = link_next < link_n ? link_next++ : link_n;
    pthread_mutex_unlock(&link_lock);
    return i;
}

/* Run `work` over the queue on up to `width` threads, then empty it. */
static void queue_run(void *(*work)(void *), void *arg, int width) {
    pthread_t threads[LINKERS - 1];
    int started = 0;
    while (started < width - 1 && (size_t) started + 1 < link_n &&
           pthread_create(&threads[started], NULL, work, arg) == 0)
        started++;
    work(arg);
    for (int i = 0; i < started; i++) pthread_join(threads[i], NULL);
    for (size_t i = 0; i < link_n; i++) { free(links[i].from); free(links[i].to); }
    link_n = link_next = 0;
}

static void *link_queued(void *arg) {
    size_t i;
    while ((i = queue_take()) < link_n)
        if (kaicli_link_file(links[i].from, links[i].to)) used_now(links[i].from);
    return arg;
}

void kaicli_link_run(void) { queue_run(link_queued, NULL, LINKERS); }

struct scan { const char *text; int found; };

static void *scan_queued(void *arg) {
    struct scan *sc = arg;
    size_t i;
    while ((i = queue_take()) < link_n) {
        if (kaicli_has_cstring(links[i].from, sc->text)) {
            pthread_mutex_lock(&link_lock);
            sc->found = 1;
            link_next = link_n;
            pthread_mutex_unlock(&link_lock);
        }
    }
    return arg;
}

/* True when a file queued by `kaicli_link_add` holds `text` as `kaicli_has_cstring` reads it. */
int kaicli_any_has_cstring(const char *text) {
    struct scan sc = { text, 0 };
    queue_run(scan_queued, &sc, SWEEPERS);
    return sc.found;
}

static void *unlink_queued(void *arg) {
    size_t i;
    while ((i = queue_take()) < link_n) unlink(links[i].from);
    return arg;
}

/* `kaicli_remove_tree` for a directory of many files: they go on several
   threads, and whatever else is there goes with the walk. */
int kaicli_remove_files_and_tree(const char *path) {
    struct stat st;
    DIR *d = lstat(path, &st) == 0 && S_ISDIR(st.st_mode) ? opendir(path) : NULL;
    if (d) {
        struct dirent *e;
        char file[4096];
        while ((e = readdir(d)) != NULL) {
            if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0 || e->d_type == DT_DIR) continue;
            if (snprintf(file, sizeof file, "%s/%s", path, e->d_name) < (int) sizeof file)
                kaicli_link_add(file, "");
        }
        closedir(d);
        queue_run(unlink_queued, NULL, SWEEPERS);
    }
    return kaicli_remove_tree(path);
}

/* Set the file's times to now, as `touch` on a file that exists. */
int kaicli_touch(const char *path) {
    return utimensat(AT_FDCWD, path, NULL, 0) == 0;
}

int kaicli_exists(const char *path) {
    struct stat st;
    return stat(path, &st) == 0;
}

int kaicli_is_dir(const char *path) {
    struct stat st;
    return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

int kaicli_is_file(const char *path) {
    struct stat st;
    return stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

int kaicli_is_exec(const char *path) {
    struct stat st;
    return stat(path, &st) == 0 && !S_ISDIR(st.st_mode) && access(path, X_OK) == 0;
}

int kaicli_is_writable(const char *path) {
    return access(path, W_OK) == 0;
}

/* ---- argv and per-child environment, consumed by the next spawn/exec ---- */

typedef struct { char **items; int len; } StrList;

static StrList exec_argv, child_set, child_unset;
static char *child_fd3;

static void list_push(StrList *l, const char *s) {
    char **grown = realloc(l->items, (size_t) (l->len + 2) * sizeof(char *));
    if (!grown) abort();
    l->items = grown;
    l->items[l->len++] = strdup(s);
    l->items[l->len] = NULL;
}

static void list_clear(StrList *l) {
    for (int i = 0; i < l->len; i++) free(l->items[i]);
    l->len = 0;
    if (l->items) l->items[0] = NULL;
}

void kaicli_argv_push(const char *arg) { list_push(&exec_argv, arg); }

/* Environment changes applied in the next child only. */
void kaicli_child_setenv(const char *name, const char *value) {
    list_push(&child_set, name);
    list_push(&child_set, value);
}

void kaicli_child_unsetenv(const char *name) { list_push(&child_unset, name); }

/* Open `path` for appending as the next child's fd 3 (the test-record stream). */
void kaicli_child_fd3(const char *path) {
    free(child_fd3);
    child_fd3 = strdup(path);
}

static void reset_signals(void) {
    sigset_t empty;
    sigemptyset(&empty);
    sigprocmask(SIG_SETMASK, &empty, NULL);
    signal(SIGPIPE, SIG_DFL);
    signal(SIGINT, SIG_DFL);
    signal(SIGTERM, SIG_DFL);
    signal(SIGHUP, SIG_DFL);
    signal(SIGQUIT, SIG_DFL);
}

/* The runtime blocks signals and may ignore SIGPIPE; both survive execv,
   so restore the defaults the replacement program expects. Returns only
   on failure, with the reason. */
const char *kaicli_exec(const char *path) {
    reset_signals();
    execv(path, exec_argv.items);
    return strerror(errno);
}

/* `&2` sends stdout to stderr, as `>&2` does. */
static int redirect(const char *path, int fd) {
    if (!path || !*path) return 0;
    if (strcmp(path, "&2") == 0) return dup2(2, fd) < 0 ? -1 : 0;
    int f = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (f < 0 || dup2(f, fd) < 0) return -1;
    close(f);
    return 0;
}

/* The runtime reaps any child with waitpid(-1) whenever a fiber parks on
   I/O, so a status must never depend on our own waitpid winning that race.
   Each spawn goes through a forked middleman that waits for the real child
   and reports the status down a pipe; the handle is the pipe's read end. */

#define KAICLI_MAX_FD 4096
static pid_t middleman[KAICLI_MAX_FD];

static void run_child(const char *dir, const char *out, const char *err) {
    reset_signals();
    for (int i = 0; i + 1 < child_set.len; i += 2) setenv(child_set.items[i], child_set.items[i + 1], 1);
    for (int i = 0; i < child_unset.len; i++) unsetenv(child_unset.items[i]);
    if ((dir && *dir && chdir(dir) != 0) || redirect(out, 1) != 0 || redirect(err, 2) != 0) _exit(126);
    if (child_fd3) {
        int f = open(child_fd3, O_WRONLY | O_CREAT | O_APPEND, 0644);
        if (f < 0 || (f != 3 && (dup2(f, 3) < 0 || close(f) != 0))) _exit(126);
    }
    execvp(exec_argv.items[0], exec_argv.items);
    dprintf(2, "kai: %s: %s\n", exec_argv.items[0], strerror(errno));
    _exit(127);
}

/* Shell-style status: the exit code, or 128 + the signal that killed it. */
static int shell_status(int st) {
    if (WIFEXITED(st)) return WEXITSTATUS(st);
    if (WIFSIGNALED(st)) return 128 + WTERMSIG(st);
    return -1;
}

/* Whether `argv0` names a program a build runs, rather than the user's own. */
static int is_build_tool(const char *argv0) {
    static const char *const names[] = { "kaic2", "cc", "clang", "gcc", "tcc", "ld", "lld",
                                         "wasm-ld", "wasm-merge", "ar", "dsymutil" };
    const char *base = strrchr(argv0, '/');
    base = base ? base + 1 : argv0;
    for (size_t i = 0; i < sizeof names / sizeof *names; i++) {
        size_t n = strlen(names[i]);
        if (strncmp(base, names[i], n) == 0 && (base[n] == '\0' || base[n] == '-')) return 1;
    }
    return 0;
}

/* A build tool that crashed, or failed without a word, must not leave the
   command silent. `err` is the file its stderr went to, empty when inherited. */
static void report_death(int st, const char *err) {
    const char *argv0 = exec_argv.items[0];
    if (!is_build_tool(argv0)) return;
    int quiet = 0;
    struct stat sb;
    if (err && *err && strcmp(err, "&2") != 0) quiet = stat(err, &sb) == 0 && S_ISREG(sb.st_mode) && sb.st_size == 0;
    if (WIFSIGNALED(st)) {
        int sig = WTERMSIG(st);
        if (sig == SIGINT || sig == SIGPIPE) return;
        dprintf(2, "kai: error: %s was killed by signal %d (%s)\n", argv0, sig, strsignal(sig));
    } else if (WIFEXITED(st) && WEXITSTATUS(st) != 0 && (quiet || WEXITSTATUS(st) >= 128)) {
        dprintf(2, "kai: error: %s exited with status %d without a message\n", argv0, WEXITSTATUS(st));
    }
}

static void run_middleman(int report, const char *dir, const char *out, const char *err) {
    signal(SIGCHLD, SIG_DFL);
    signal(SIGINT, SIG_IGN);
    signal(SIGTERM, SIG_IGN);
    signal(SIGHUP, SIG_IGN);
    signal(SIGQUIT, SIG_IGN);
    pid_t pid = fork();
    if (pid == 0) run_child(dir, out, err);
    int st = 0, code = -1;
    if (pid > 0) {
        while (waitpid(pid, &st, 0) < 0 && errno == EINTR) {}
        code = shell_status(st);
        report_death(st, err);
    }
    ssize_t w = write(report, &code, sizeof(code));
    (void) w;
    _exit(0);
}

/* Start the pushed argv (execvp) in `dir` with stdout/stderr sent to the
   named files (empty inherits). Returns a handle for kaicli_wait, or -1. */
int64_t kaicli_spawn(const char *dir, const char *out, const char *err) {
    int p[2];
    int64_t handle = -1;
    fflush(NULL);
    if (pipe(p) == 0) {
        fcntl(p[0], F_SETFD, FD_CLOEXEC);
        fcntl(p[1], F_SETFD, FD_CLOEXEC);
        pid_t pid = p[0] < KAICLI_MAX_FD ? fork() : -1;
        if (pid == 0) {
            close(p[0]);
            run_middleman(p[1], dir, out, err);
        }
        close(p[1]);
        if (pid > 0) {
            middleman[p[0]] = pid;
            handle = p[0];
        } else {
            close(p[0]);
        }
    }
    list_clear(&exec_argv);
    list_clear(&child_set);
    list_clear(&child_unset);
    free(child_fd3);
    child_fd3 = NULL;
    return handle;
}

/* The status of a spawned child: its exit code, or 128 + the signal that
   killed it; -1 when it could not be observed. */
int64_t kaicli_wait(int64_t handle) {
    int code = -1;
    ssize_t n;
    if (handle < 0 || handle >= KAICLI_MAX_FD) return -1;
    while ((n = read((int) handle, &code, sizeof(code))) < 0 && errno == EINTR) {}
    if (n != (ssize_t) sizeof(code)) code = -1;
    close((int) handle);
    while (waitpid(middleman[handle], NULL, 0) < 0 && errno == EINTR) {}
    middleman[handle] = 0;
    return code;
}

/* The handle of a spawned child that has ended, waiting for one; -1 when
   none is running. Its status is still to be read with kaicli_wait. */
int64_t kaicli_wait_any(void) {
    static struct pollfd live[KAICLI_MAX_FD];
    nfds_t n = 0;
    for (int h = 0; h < KAICLI_MAX_FD; h++)
        if (middleman[h] > 0) live[n++] = (struct pollfd) { .fd = h, .events = POLLIN };
    if (n == 0) return -1;
    int r;
    while ((r = poll(live, n, -1)) < 0 && errno == EINTR) {}
    for (nfds_t i = 0; r > 0 && i < n; i++)
        if (live[i].revents) return live[i].fd;
    return -1;
}

/* Start the pushed argv with its stdout on a pipe: the read end, or -1.
   Nothing waits for this child; it ends when its output does. */
int64_t kaicli_spawn_reader(void) {
    int p[2];
    int64_t fd = -1;
    fflush(NULL);
    if (pipe(p) == 0) {
        pid_t pid = fork();
        if (pid == 0) {
            close(p[0]);
            if (dup2(p[1], 1) < 0) _exit(126);
            close(p[1]);
            run_child("", "", "");
        }
        close(p[1]);
        if (pid > 0) {
            fcntl(p[0], F_SETFD, FD_CLOEXEC);
            fd = p[0];
        } else {
            close(p[0]);
        }
    }
    list_clear(&exec_argv);
    list_clear(&child_set);
    list_clear(&child_unset);
    return fd;
}

/* Block until one more line arrives on `fd`; false once it is closed. */
int kaicli_read_line(int64_t fd) {
    char c;
    for (;;) {
        ssize_t n = read((int) fd, &c, 1);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) return 0;
        if (c == '\n') return 1;
    }
}

/* ---- interrupts: a Ctrl-C lands in the foreground child; kai outlives it
   to clean up, then exits 128 + the signal ---- */

static volatile sig_atomic_t pending_signal;

static void note_signal(int sig) { pending_signal = sig; }

void kaicli_defer_signals(void) {
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = note_signal;
    sa.sa_flags = SA_RESTART;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGHUP, &sa, NULL);
    sigset_t s;
    sigemptyset(&s);
    sigaddset(&s, SIGINT);
    sigaddset(&s, SIGTERM);
    sigaddset(&s, SIGHUP);
    sigprocmask(SIG_UNBLOCK, &s, NULL);
}

int64_t kaicli_pending_signal(void) { return pending_signal; }

/* ---- filesystem ---- */

/* A fresh private directory from a mkdtemp template; empty on failure. */
const char *kaicli_mkdtemp(const char *tmpl) {
    static char buf[4096];
    if (snprintf(buf, sizeof(buf), "%s", tmpl) >= (int) sizeof(buf)) return "";
    return mkdtemp(buf) ? buf : "";
}

static int remove_entry(const char *p, const struct stat *st, int flag, struct FTW *ftw) {
    (void) st; (void) ftw;
    return flag == FTW_DP ? rmdir(p) : unlink(p);
}

/* nftw does not visit a lone non-directory on every platform, so one is
   unlinked directly; the outcome is read back rather than taken from nftw. */
int kaicli_remove_tree(const char *path) {
    struct stat st;
    if (lstat(path, &st) != 0) return errno == ENOENT;
    if (S_ISDIR(st.st_mode)) nftw(path, remove_entry, 16, FTW_DEPTH | FTW_PHYS);
    else unlink(path);
    return lstat(path, &st) != 0 && errno == ENOENT;
}

/* While set, everything kaicli_copy_to_stderr writes is also appended here. */
static char *compile_tee;

void kaicli_tee_compile_stderr(const char *path) {
    free(compile_tee);
    compile_tee = (path && *path) ? strdup(path) : NULL;
}

/* `cat path >&2`: the file's exact bytes on stderr. */
void kaicli_copy_to_stderr(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return;
    FILE *tee = compile_tee ? fopen(compile_tee, "ab") : NULL;
    char buf[65536];
    size_t n;
    fflush(stdout);
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0) {
        fwrite(buf, 1, n, stderr);
        if (tee) fwrite(buf, 1, n, tee);
    }
    fflush(stderr);
    if (tee) fclose(tee);
    fclose(f);
}

/* What this run knows of kaic2's native backend: 0 nothing, 1 absent, 2 asked. */
static int llvm_state;

void kaicli_mark_no_llvm(void) { llvm_state = 1; }

void kaicli_mark_llvm_probed(void) { if (llvm_state == 0) llvm_state = 2; }

void kaicli_clear_no_llvm(void) { llvm_state = 0; }

int kaicli_no_llvm(void) { return llvm_state == 1; }

int kaicli_llvm_probed(void) { return llvm_state != 0; }

/* `cat path`: the file's exact bytes on stdout. */
void kaicli_copy_to_stdout(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return;
    char buf[65536];
    size_t n;
    fflush(stdout);
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0) fwrite(buf, 1, n, stdout);
    fflush(stdout);
    fclose(f);
}

/* The working directory the invoking shell reports: $PWD when it still
   names the current directory, else the physical path. */
const char *kaicli_cwd(void) {
    static char buf[4096];
    const char *pwd = getenv("PWD");
    struct stat a, b;
    if (pwd && pwd[0] == '/' && stat(pwd, &a) == 0 && stat(".", &b) == 0
        && a.st_dev == b.st_dev && a.st_ino == b.st_ino) {
        return pwd;
    }
    return getcwd(buf, sizeof(buf)) ? buf : ".";
}

/* ---- host ---- */

const char *kaicli_uname_s(void) {
    static struct utsname u;
    return uname(&u) == 0 ? u.sysname : "";
}

const char *kaicli_uname_m(void) {
    static struct utsname u;
    return uname(&u) == 0 ? u.machine : "";
}

void kaicli_sleep(int64_t secs) { sleep((unsigned) secs); }

int64_t kaicli_getpid(void) { return (int64_t) getpid(); }

int64_t kaicli_ncpu(void) {
    long n = sysconf(_SC_NPROCESSORS_ONLN);
    return n > 0 ? n : 4;
}

int64_t kaicli_phys_mem(void) {
    long pages = sysconf(_SC_PHYS_PAGES);
    long size = sysconf(_SC_PAGESIZE);
    return pages > 0 && size > 0 ? (int64_t) pages * (int64_t) size : 0;
}

/* ---- SHA-256 over a byte stream fed in pieces (FIPS 180-4) ---- */

static const uint32_t K[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2,
};

typedef struct {
    uint32_t h[8];
    unsigned char block[64];
    size_t fill;
    uint64_t bits;
    int done;
    char hex[65];
} Sha;

#if defined(__aarch64__) && defined(__ARM_FEATURE_SHA2)
#include <arm_neon.h>

/* The CPU's SHA-256 rounds: a first build digests every file an installation
   ships, and these are several times faster than the plain ones below. */
static void sha_compress(Sha *s, const unsigned char *p) {
    uint32x4_t abcd = vld1q_u32(s->h), efgh = vld1q_u32(s->h + 4);
    uint32x4_t abcd0 = abcd, efgh0 = efgh, w[4];
    for (int i = 0; i < 4; i++) w[i] = vreinterpretq_u32_u8(vrev32q_u8(vld1q_u8(p + 16 * i)));
    for (int i = 0; i < 16; i++) {
        uint32x4_t wk = vaddq_u32(w[i & 3], vld1q_u32(K + 4 * i)), was = abcd;
        if (i < 12)
            w[i & 3] = vsha256su1q_u32(vsha256su0q_u32(w[i & 3], w[(i + 1) & 3]), w[(i + 2) & 3], w[(i + 3) & 3]);
        abcd = vsha256hq_u32(abcd, efgh, wk);
        efgh = vsha256h2q_u32(efgh, was, wk);
    }
    vst1q_u32(s->h, vaddq_u32(abcd, abcd0));
    vst1q_u32(s->h + 4, vaddq_u32(efgh, efgh0));
}
#else
#define ROR(x, n) (((x) >> (n)) | ((x) << (32 - (n))))

static void sha_compress(Sha *s, const unsigned char *p) {
    uint32_t w[64], a, b, c, d, e, f, g, h;
    for (int i = 0; i < 16; i++)
        w[i] = (uint32_t) p[4 * i] << 24 | (uint32_t) p[4 * i + 1] << 16 | (uint32_t) p[4 * i + 2] << 8 | p[4 * i + 3];
    for (int i = 16; i < 64; i++) {
        uint32_t s0 = ROR(w[i - 15], 7) ^ ROR(w[i - 15], 18) ^ (w[i - 15] >> 3);
        uint32_t s1 = ROR(w[i - 2], 17) ^ ROR(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    a = s->h[0]; b = s->h[1]; c = s->h[2]; d = s->h[3];
    e = s->h[4]; f = s->h[5]; g = s->h[6]; h = s->h[7];
    for (int i = 0; i < 64; i++) {
        uint32_t t1 = h + (ROR(e, 6) ^ ROR(e, 11) ^ ROR(e, 25)) + ((e & f) ^ (~e & g)) + K[i] + w[i];
        uint32_t t2 = (ROR(a, 2) ^ ROR(a, 13) ^ ROR(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
        h = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
    }
    s->h[0] += a; s->h[1] += b; s->h[2] += c; s->h[3] += d;
    s->h[4] += e; s->h[5] += f; s->h[6] += g; s->h[7] += h;
}
#endif

static void sha_feed(Sha *s, const unsigned char *p, size_t n) {
    if (s->done) {
        fputs("kai: SHA-256 stream fed after its digest was taken\n", stderr);
        abort();
    }
    s->bits += (uint64_t) n * 8;
    while (n > 0) {
        size_t take = 64 - s->fill < n ? 64 - s->fill : n;
        memcpy(s->block + s->fill, p, take);
        s->fill += take; p += take; n -= take;
        if (s->fill == 64) { sha_compress(s, s->block); s->fill = 0; }
    }
}

/* A digest owns its state and is never freed: the process is short-lived. */
void *kaicli_sha_new(void) {
    static const uint32_t init[8] = {
        0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19,
    };
    Sha *s = calloc(1, sizeof(Sha));
    if (!s) abort();
    memcpy(s->h, init, sizeof(init));
    return s;
}

void kaicli_sha_str(void *h, const char *str) { sha_feed(h, (const unsigned char *) str, strlen(str)); }

/* Feeds the file's bytes; false when it cannot be read. */
int kaicli_sha_file(void *h, const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    unsigned char buf[65536];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0) sha_feed(h, buf, n);
    int ok = !ferror(f);
    fclose(f);
    return ok;
}

/* Feeds the lines of `path` that name `import`, the only ones that change
   which modules a source brings in. False when it cannot be read. */
int kaicli_sha_imports(void *h, const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) return 0;
    char *line = NULL;
    size_t cap = 0;
    ssize_t n;
    while ((n = getline(&line, &cap, f)) > 0)
        if (strstr(line, "import")) sha_feed(h, (const unsigned char *) line, (size_t) n);
    int ok = !ferror(f);
    free(line);
    fclose(f);
    return ok;
}

/* One file cut into pieces, each hashed on its own; workers take the next one. */
#define PIECE ((off_t) 4 << 20)
#define HASHERS 8

typedef struct {
    pthread_mutex_t lock;
    int fd, bad;
    off_t size, next;
    uint32_t (*sums)[8];
} Pieces;

const char *kaicli_sha_hex(void *h);

static void *hash_pieces(void *arg) {
    Pieces *p = arg;
    unsigned char *buf = malloc(65536);
    for (;;) {
        pthread_mutex_lock(&p->lock);
        if (!buf) p->bad = 1;
        off_t i = p->next++;
        int done = p->bad || i * PIECE >= p->size;
        pthread_mutex_unlock(&p->lock);
        if (done) break;
        Sha *s = kaicli_sha_new();
        off_t at = i * PIECE, end = at + PIECE < p->size ? at + PIECE : p->size;
        while (at < end) {
            size_t want = end - at < 65536 ? (size_t) (end - at) : 65536;
            ssize_t n = pread(p->fd, buf, want, at);
            if (n < 0 && errno == EINTR) continue;
            if (n <= 0) break;
            sha_feed(s, buf, (size_t) n);
            at += n;
        }
        kaicli_sha_hex(s);
        memcpy(p->sums[i], s->h, sizeof s->h);
        free(s);
        if (at < end) {
            pthread_mutex_lock(&p->lock);
            p->bad = 1;
            pthread_mutex_unlock(&p->lock);
        }
    }
    free(buf);
    return NULL;
}

/* Feeds the digest of each piece of the file, in order: a large file is
   hashed on several threads. False when it cannot be read. */
int kaicli_sha_pieces(void *h, const char *path) {
    struct stat st;
    Pieces p = { .fd = open(path, O_RDONLY | O_CLOEXEC) };
    if (p.fd < 0) return 0;
    if (fstat(p.fd, &st) != 0) {
        close(p.fd);
        return 0;
    }
    p.size = st.st_size;
    size_t n = (size_t) ((p.size + PIECE - 1) / PIECE);
    p.sums = calloc(n + 1, sizeof *p.sums);
    if (!p.sums) abort();
    pthread_mutex_init(&p.lock, NULL);
    pthread_t threads[HASHERS];
    int64_t started = 0, others = kaicli_ncpu() < HASHERS ? kaicli_ncpu() - 1 : HASHERS - 1;
    while (started < others && started + 1 < (int64_t) n &&
           pthread_create(&threads[started], NULL, hash_pieces, &p) == 0)
        started++;
    hash_pieces(&p);
    while (started > 0) pthread_join(threads[--started], NULL);
    pthread_mutex_destroy(&p.lock);
    close(p.fd);
    for (size_t i = 0; i < n && !p.bad; i++) {
        char hex[65];
        for (int j = 0; j < 8; j++) snprintf(hex + 8 * j, 9, "%08x", p.sums[i][j]);
        kaicli_sha_str(h, hex);
    }
    free(p.sums);
    return !p.bad;
}

/* The state of every entry of `dir` and of `extra`, as one digest, stat'ed on
   several threads. Empty when one cannot be stat'ed or was written in the
   last two seconds. Entries are stat'ed from the open directory, which costs
   half of resolving each path from the root. */
typedef struct {
    char **paths;
    struct stat *stats;
    size_t n, first, step, skip;
    int failed, dir;
} StatRun;

static void *stat_stride(void *arg) {
    StatRun *r = arg;
    for (size_t i = r->first; i < r->n; i += r->step)
        if (fstatat(r->dir, r->paths[i] + (i ? r->skip : 0), &r->stats[i], 0) != 0) r->failed = 1;
    return arg;
}

static int by_bytes(const void *a, const void *b) {
    return strcmp(*(char *const *) a, *(char *const *) b);
}

#define STATTERS 4

const char *kaicli_dir_state(const char *dir, const char *extra) {
    static char hex[65];
    DIR *d = opendir(dir);
    if (!d) return "";
    size_t n = 0, cap = 2048;
    char **paths = malloc(cap * sizeof *paths);
    if (!paths) abort();
    paths[n++] = strdup(extra);
    for (struct dirent *e; (e = readdir(d));) {
        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0) continue;
        if (n == cap) {
            cap *= 2;
            paths = realloc(paths, cap * sizeof *paths);
            if (!paths) abort();
        }
        size_t len = strlen(dir) + strlen(e->d_name) + 2;
        paths[n] = malloc(len);
        if (!paths[n]) abort();
        snprintf(paths[n++], len, "%s/%s", dir, e->d_name);
    }
    qsort(paths + 1, n - 1, sizeof *paths, by_bytes);
    struct stat *stats = malloc(n * sizeof *stats);
    if (!stats) abort();
    StatRun runs[STATTERS];
    pthread_t threads[STATTERS];
    int started = 0;
    for (int i = 0; i < STATTERS; i++)
        runs[i] = (StatRun){ paths, stats, n, (size_t) i, STATTERS, strlen(dir) + 1, 0, dirfd(d) };
    while (started < STATTERS - 1 &&
           pthread_create(&threads[started], NULL, stat_stride, &runs[started + 1]) == 0)
        started++;
    stat_stride(&runs[0]);
    for (int i = started + 1; i < STATTERS; i++) stat_stride(&runs[i]);
    int failed = 0;
    for (int i = 0; i < started; i++) pthread_join(threads[i], NULL);
    for (int i = 0; i < STATTERS; i++) failed |= runs[i].failed;
    closedir(d);
    time_t now = time(NULL);
    Sha *s = kaicli_sha_new();
    for (size_t i = 0; i < n; i++) {
        const struct stat *st = &stats[i];
        if (!failed && (st->st_mtime + 2 >= now || st->st_ctime + 2 >= now)) failed = 1;
        if (!failed) {
#ifdef __APPLE__
            long long mn = st->st_mtimespec.tv_nsec, cn = st->st_ctimespec.tv_nsec;
#else
            long long mn = st->st_mtim.tv_nsec, cn = st->st_ctim.tv_nsec;
#endif
            char row[160];
            snprintf(row, sizeof row, "\t%lld %lld.%09lld %lld.%09lld %llu\n",
                     (long long) st->st_size, (long long) st->st_mtime, mn,
                     (long long) st->st_ctime, cn, (unsigned long long) st->st_ino);
            kaicli_sha_str(s, paths[i]);
            kaicli_sha_str(s, row);
        }
        free(paths[i]);
    }
    free(paths);
    free(stats);
    memcpy(hex, kaicli_sha_hex(s), sizeof hex);
    free(s);
    return failed ? "" : hex;
}

/* File digests queued by `kaicli_digest_add`, taken together by
   `kaicli_digest_run`: an installation holds a thousand files to check. */
static struct { char *path, *head, hex[65]; } *digests;
static size_t digest_n, digest_cap, digest_next;
static pthread_mutex_t digest_lock = PTHREAD_MUTEX_INITIALIZER;

void kaicli_digest_add(const char *path, const char *head) {
    if (digest_n == digest_cap) {
        digest_cap = digest_cap ? 2 * digest_cap : 64;
        digests = realloc(digests, digest_cap * sizeof *digests);
        if (!digests) abort();
    }
    digests[digest_n].path = strdup(path);
    digests[digest_n].head = strdup(head);
    if (!digests[digest_n].path || !digests[digest_n].head) abort();
    digests[digest_n].hex[0] = 0;
    digest_n++;
}

static void *digest_queued(void *arg) {
    for (;;) {
        pthread_mutex_lock(&digest_lock);
        size_t i = digest_next++;
        pthread_mutex_unlock(&digest_lock);
        if (i >= digest_n) return arg;
        Sha *s = kaicli_sha_new();
        kaicli_sha_str(s, digests[i].head);
        (void) kaicli_sha_pieces(s, digests[i].path);
        memcpy(digests[i].hex, kaicli_sha_hex(s), sizeof digests[i].hex);
        free(s);
    }
}

void kaicli_digest_run(void) {
    pthread_t threads[HASHERS - 1];
    digest_next = 0;
    int64_t started = 0, others = kaicli_ncpu() < HASHERS ? kaicli_ncpu() - 1 : HASHERS - 1;
    while (started < others && started + 1 < (int64_t) digest_n &&
           pthread_create(&threads[started], NULL, digest_queued, NULL) == 0)
        started++;
    digest_queued(NULL);
    while (started > 0) pthread_join(threads[--started], NULL);
}

/* The digest of the `i`th queued file; the last one taken empties the queue. */
const char *kaicli_digest_take(int64_t i) {
    static char hex[65];
    memcpy(hex, digests[i].hex, sizeof hex);
    free(digests[i].path);
    free(digests[i].head);
    if ((size_t) i + 1 == digest_n) digest_n = 0;
    return hex;
}

const char *kaicli_sha_hex(void *h) {
    Sha *s = h;
    uint64_t bits = s->bits;
    unsigned char pad = 0x80, zero = 0, len[8];
    sha_feed(s, &pad, 1);
    while (s->fill != 56) sha_feed(s, &zero, 1);
    for (int i = 0; i < 8; i++) len[i] = (unsigned char) (bits >> (56 - 8 * i));
    sha_feed(s, len, 8);
    s->done = 1;
    for (int i = 0; i < 8; i++) snprintf(s->hex + 8 * i, 9, "%08x", s->h[i]);
    return s->hex;
}
