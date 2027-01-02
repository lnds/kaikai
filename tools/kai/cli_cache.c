/* Recency and eviction of the shared build caches. */
#define _XOPEN_SOURCE 700
#define _DEFAULT_SOURCE
#define _DARWIN_C_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <ftw.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

/* A hit younger than this is not worth a metadata write. */
#define REFRESH_AFTER 60

int kaicli_refresh(const char *path) {
    struct stat st;
    if (stat(path, &st) != 0) return 0;
    if (time(NULL) - st.st_mtime >= REFRESH_AFTER)
        (void) utimensat(AT_FDCWD, path, NULL, 0);
    return 1;
}

static int64_t tree_total;

static int add_size(const char *p, const struct stat *st, int flag, struct FTW *ftw) {
    (void) p; (void) ftw;
    if (flag == FTW_F) tree_total += (int64_t) st->st_size;
    return 0;
}

int64_t kaicli_tree_bytes(const char *root) {
    tree_total = 0;
    nftw(root, add_size, 16, FTW_PHYS);
    return tree_total;
}

static int remove_entry(const char *p, const struct stat *st, int flag, struct FTW *ftw) {
    (void) st; (void) ftw;
    if (flag == FTW_DP) rmdir(p);
    else unlink(p);
    return 0;
}

static void remove_tree(const char *path) {
    struct stat st;
    if (lstat(path, &st) != 0) return;
    if (S_ISDIR(st.st_mode)) nftw(path, remove_entry, 16, FTW_DEPTH | FTW_PHYS);
    else unlink(path);
}

/* ---- running builds ---- */

/* A build that reads the caches holds a lock on `<running>/<pid>`, whose
   mtime is when it began. The lock goes with the process, so a killed build
   leaves a file and no claim. */
static char build_path[PATH_MAX];
static int build_fd = -1, build_depth;
static pid_t build_pid;

static int lock_build(void) {
    for (;;) {
        int fd = open(build_path, O_RDWR | O_CREAT | O_CLOEXEC, 0666);
        if (fd < 0) return -1;
        struct stat held, named;
        int locked;
        while ((locked = flock(fd, LOCK_EX)) != 0 && errno == EINTR) {}
        if (locked != 0) {
            close(fd);
            return -1;
        }
        if (fstat(fd, &held) == 0 && stat(build_path, &named) == 0 &&
            held.st_ino == named.st_ino) {
            futimens(fd, NULL);
            return fd;
        }
        close(fd);
    }
}

void kaicli_build_begin(const char *running) {
    if (build_pid != getpid()) {
        /* A forked child leaves its parent's claim alone. */
        if (build_fd >= 0) close(build_fd);
        build_fd = -1;
        build_depth = 0;
        build_pid = getpid();
    }
    if (build_depth++ > 0) return;
    int n = snprintf(build_path, sizeof build_path, "%s/%ld", running, (long) build_pid);
    if (n < (int) sizeof build_path) build_fd = lock_build();
}

void kaicli_build_end(void) {
    if (--build_depth > 0 || build_fd < 0) return;
    unlink(build_path);
    close(build_fd);
    build_fd = -1;
}

/* When the oldest running build began, or `now` when none runs. */
static time_t oldest_build(const char *running, time_t now) {
    DIR *d = opendir(running);
    if (!d) return now;
    struct dirent *e;
    time_t oldest = now;
    while ((e = readdir(d)) != NULL) {
        char p[PATH_MAX];
        struct stat st;
        if (e->d_name[0] == '.') continue;
        if (snprintf(p, sizeof p, "%s/%s", running, e->d_name) >= (int) sizeof p) continue;
        int fd = open(p, O_RDWR | O_CLOEXEC);
        if (fd < 0) continue;
        if (flock(fd, LOCK_EX | LOCK_NB) == 0) unlink(p);
        else if (fstat(fd, &st) == 0 && st.st_mtime < oldest) oldest = st.st_mtime;
        close(fd);
    }
    closedir(d);
    return oldest;
}

/* ---- the trim ---- */

/* The trim walks the stores twice: once to weigh what was used when, which
   settles the cutoff, and once to remove what is older. */
#define SLOTS (1 << 20)
#define SPARED (2 * REFRESH_AFTER)
static time_t trim_now, trim_cutoff;
static int trim_removes;
static int64_t *slot_bytes, slot_width;

static int64_t disk_total;

static int add_disk(const char *p, const struct stat *st, int flag, struct FTW *ftw) {
    (void) p; (void) flag; (void) ftw;
    disk_total += (int64_t) st->st_blocks * 512;
    return 0;
}

static int64_t disk_bytes(const char *p, const struct stat *st) {
    if (!S_ISDIR(st->st_mode)) return (int64_t) st->st_blocks * 512;
    disk_total = 0;
    nftw(p, add_disk, 16, FTW_PHYS);
    return disk_total;
}

static void trim_entry(const char *p, const struct stat *st, time_t used) {
    if (trim_removes) {
        if (used < trim_cutoff) remove_tree(p);
    } else if (used >= trim_cutoff) {
        int64_t slot = used < trim_now ? (trim_now - used) / slot_width : 0;
        slot_bytes[slot] += disk_bytes(p, st);
    }
}

/* A directory holding `meta` is one entry, as old as that file. */
static int sealed_entry(const char *p, struct stat *meta) {
    char m[PATH_MAX];
    return snprintf(m, sizeof m, "%s/meta", p) < (int) sizeof m && lstat(m, meta) == 0;
}

static void trim_dir(const char *dir, int unit);

/* A directory goes once it is empty, unless it is young: a fresh one is a
   build's object dir, still waiting for its first object. */
static void trim_files(const char *p, const struct stat *st) {
    struct stat meta;
    if (!S_ISDIR(st->st_mode)) trim_entry(p, st, st->st_mtime);
    else if (sealed_entry(p, &meta)) trim_entry(p, st, meta.st_mtime);
    else {
        trim_dir(p, 0);
        if (trim_removes && st->st_mtime < trim_cutoff) rmdir(p);
    }
}

/* Entries are the files below `dir` when `unit` is 0, else whatever sits
   `unit` levels down (a directory goes whole). A vanished path is someone
   else's doing and not an error. */
static void trim_dir(const char *dir, int unit) {
    DIR *d = opendir(dir);
    if (!d) return;
    struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        char p[PATH_MAX];
        struct stat st;
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        if (snprintf(p, sizeof p, "%s/%s", dir, e->d_name) >= (int) sizeof p) continue;
        if (lstat(p, &st) != 0) continue;
        if (unit == 0) trim_files(p, &st);
        else if (unit == 1) trim_entry(p, &st, st.st_mtime);
        else if (S_ISDIR(st.st_mode)) trim_dir(p, unit - 1);
    }
    closedir(d);
}

#define MAX_ROOTS 16
static char trim_roots[MAX_ROOTS][PATH_MAX];
static int trim_units[MAX_ROOTS];
static int trim_n;

void kaicli_trim_add(const char *root, int64_t unit) {
    if (trim_n >= MAX_ROOTS || strlen(root) >= PATH_MAX) return;
    strcpy(trim_roots[trim_n], root);
    trim_units[trim_n++] = (int) unit;
}

static void trim_walk(int removes) {
    trim_removes = removes;
    for (int i = 0; i < trim_n; i++) trim_dir(trim_roots[i], trim_units[i]);
}

/* Over `max_bytes`, the newest entries that fit in nine tenths of it stay:
   the rest is room for what is written before the next trim. */
static void cut_to_size(int64_t max_age, int64_t max_bytes) {
    slot_width = max_age / SLOTS + 1;
    slot_bytes = calloc(SLOTS, sizeof *slot_bytes);
    if (!slot_bytes) return;
    trim_walk(0);
    int64_t total = 0, kept = 0, slot = 0;
    for (int64_t i = 0; i < SLOTS; i++) total += slot_bytes[i];
    if (total > max_bytes) {
        while (kept + slot_bytes[slot] <= max_bytes - max_bytes / 10) kept += slot_bytes[slot++];
        trim_cutoff = trim_now - slot * slot_width + 1;
    }
    free(slot_bytes);
}

/* What a running build has used is as young as its beginning, give or take
   the refresh a hit skips and the time it took to claim. */
static void spare_running(const char *running) {
    time_t used = oldest_build(running, trim_now + SPARED) - SPARED;
    if (used < trim_cutoff) trim_cutoff = used;
}

/* The next trim waits twenty times as long as this one took. */
static void write_due(const char *stamp) {
    time_t now = time(NULL);
    int64_t wait = 20 * (int64_t) (now - trim_now);
    FILE *f = fopen(stamp, "w");
    if (!f) return;
    fprintf(f, "%lld", (long long) now + (wait > 60 ? wait : 60));
    fclose(f);
}

/* A record names an executable and then the objects its debug map reads: they
   count as used while the executable is there, and the record goes with it. */
static void pin_outputs(const char *base) {
    char dir[PATH_MAX], rec[PATH_MAX], line[PATH_MAX];
    if (snprintf(dir, sizeof dir, "%s/debug-outputs", base) >= (int) sizeof dir) return;
    DIR *d = opendir(dir);
    if (!d) return;
    struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        if (e->d_name[0] == '.') continue;
        if (snprintf(rec, sizeof rec, "%s/%s", dir, e->d_name) >= (int) sizeof rec) continue;
        FILE *f = fopen(rec, "r");
        if (!f) continue;
        struct stat st;
        int live = 0;
        if (fgets(line, sizeof line, f)) {
            line[strcspn(line, "\n")] = '\0';
            live = stat(line, &st) == 0;
        }
        while (live && fgets(line, sizeof line, f)) {
            line[strcspn(line, "\n")] = '\0';
            (void) utimensat(AT_FDCWD, line, NULL, 0);
        }
        fclose(f);
        if (!live) unlink(rec);
    }
    closedir(d);
}

static void trim(const char *base, int64_t max_age, int64_t max_bytes) {
    char running[PATH_MAX], stamp[PATH_MAX];
    snprintf(running, sizeof running, "%s/running", base);
    snprintf(stamp, sizeof stamp, "%s/trim-stamp", base);
    trim_now = time(NULL);
    trim_cutoff = trim_now - (time_t) max_age;
    pin_outputs(base);
    if (max_bytes > 0) cut_to_size(max_age, max_bytes);
    spare_running(running);
    trim_walk(1);
    write_due(stamp);
}

/* The trim runs in a detached, low-priority child so the build that
   triggered it never waits; the child holds no stdio of the caller. It does
   hold `trim-lock`, taken here before the fork: once the command that started
   it has returned, whoever locks that file knows no trim is still writing. */
int kaicli_trim_spawn(const char *base, int64_t max_age, int64_t max_bytes) {
    char lock[PATH_MAX];
    if (snprintf(lock, sizeof lock, "%s/trim-lock", base) >= (int) sizeof lock) return 0;
    int fd = open(lock, O_RDWR | O_CREAT | O_CLOEXEC, 0666);
    if (fd < 0 || flock(fd, LOCK_EX | LOCK_NB) != 0) {
        if (fd >= 0) close(fd);
        return 0;
    }
    pid_t pid = fork();
    if (pid != 0) {
        close(fd);
        return pid > 0;
    }
    setsid();
    int null = open("/dev/null", O_RDWR);
    if (null >= 0) {
        dup2(null, 0);
        dup2(null, 1);
        dup2(null, 2);
        if (null > 2) close(null);
    }
    nice(10);
    trim(base, max_age, max_bytes);
    _exit(0);
}
