// Invoked as `ld.lld`, kaic2 is the linker: the libLLVM it already carries holds most of lld.
#include "lld/Common/Driver.h"
#include "llvm/Support/raw_ostream.h"
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <sched.h>
#include <signal.h>
#include <sys/syscall.h>
#include <unistd.h>

LLD_HAS_DRIVER(elf)

// Read by a linked jemalloc, ignored otherwise: a build ends before small pages
// pay for themselves, or before a large block handed back to the kernel at once
// is worth faulting in again.
extern "C" const char *malloc_conf =
    "thp:always,metadata_thp:always,oversize_threshold:0";

// The runtime's trim request, where a linked jemalloc owns the heap.
extern "C" int __wrap_malloc_trim(size_t) { return 0; }

extern "C" int __real_main(int argc, char **argv);

// Releasing a heap of hundreds of megabytes takes tens of milliseconds, which
// whoever waits for this process would pay. A second process shares the address
// space, so ours drops no page when it exits; that one waits for us to go, seen
// as the end of a pipe, and releases the memory with nobody waiting.
static int linger(void *end) {
    int fd = static_cast<int>(reinterpret_cast<long>(end));
    // It must hold no descriptor of ours: a reader of our output waits for all.
    if (syscall(SYS_close_range, static_cast<unsigned>(fd) + 1, ~0U, 0) != 0 ||
        (fd > 0 && syscall(SYS_close_range, 0U, static_cast<unsigned>(fd) - 1, 0) != 0)) {
        for (int i = 0; i < 4096; i++)
            if (i != fd) syscall(SYS_close, i);
    }
    char c;
    while (syscall(SYS_read, fd, &c, 1) < 0 && errno == EINTR) {}
    syscall(SYS_exit_group, 0);
    return 0;
}

static void leave_teardown() {
    static char stack[64 * 1024] __attribute__((aligned(16)));
    int ends[2];
    if (pipe2(ends, O_CLOEXEC) != 0) return;
    // The write end stays open until this process is gone.
    if (clone(linger, stack + sizeof stack, CLONE_VM | SIGCHLD,
              reinterpret_cast<void *>(static_cast<long>(ends[0]))) < 0)
        close(ends[1]);
    close(ends[0]);
}

// Static initialisers have run by the time `main` would, which lld's options need.
extern "C" int __wrap_main(int argc, char **argv) {
    const char *slash = argc > 0 ? std::strrchr(argv[0], '/') : nullptr;
    if (argc == 0 || std::strcmp(slash ? slash + 1 : argv[0], "ld.lld") != 0) {
        // Registered first, so it runs after the program's own exit handlers.
        std::atexit(leave_teardown);
        return __real_main(argc, argv);
    }
    lld::Result r = lld::lldMain(llvm::ArrayRef<const char *>(argv, argc), llvm::outs(), llvm::errs(),
                                 {{lld::Gnu, &lld::elf::link}});
    llvm::outs().flush();
    llvm::errs().flush();
    // A profiling run needs the exit that runs the handlers writing the profile.
    if (std::getenv("KAI_LLD_FULL_EXIT")) std::exit(r.retCode);
    leave_teardown();
    _exit(r.retCode);
}
