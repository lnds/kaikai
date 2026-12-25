#define _XOPEN_SOURCE 700
#include <fcntl.h>
#include <stdint.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <unistd.h>

static int lower_descriptor_limit(rlim_t soft) {
    struct rlimit lim;
    if (getrlimit(RLIMIT_NOFILE, &lim) != 0) return -1;
    lim.rlim_cur = soft;
    return setrlimit(RLIMIT_NOFILE, &lim);
}

/* Descriptors without close-on-exec from 100 up, then a descriptor limit
 * below them. Returns how many were opened. */
int64_t fd_probe_open_inheritable(int64_t count) {
    int null = open("/dev/null", O_RDONLY);
    if (null < 0) return -1;
    int64_t opened = 0;
    while (opened < count && fcntl(null, F_DUPFD, 100) >= 0) opened++;
    close(null);
    return lower_descriptor_limit(100) == 0 ? opened : -1;
}

static int is_socket(int fd) {
    struct stat st;
    return fstat(fd, &st) == 0 && S_ISSOCK(st.st_mode);
}

static int closes_on_exec(int fd) {
    return (fcntl(fd, F_GETFD) & FD_CLOEXEC) != 0;
}

/* Sockets above stderr: all of them, or only those an exec would keep. */
int64_t fd_probe_sockets(int inheritable_only) {
    int64_t found = 0;
    for (int fd = 3; fd < 256; fd++) {
        if (is_socket(fd) && !(inheritable_only && closes_on_exec(fd))) found++;
    }
    return found;
}
