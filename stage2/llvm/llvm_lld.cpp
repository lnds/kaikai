// Invoked as `ld.lld`, kaic2 is the linker: the libLLVM it already carries holds most of lld.
#include "lld/Common/Driver.h"
#include "llvm/Support/raw_ostream.h"
#include <cstring>
#include <unistd.h>

LLD_HAS_DRIVER(elf)

extern "C" int __real_main(int argc, char **argv);

// Static initialisers have run by the time `main` would, which lld's options need.
extern "C" int __wrap_main(int argc, char **argv) {
    const char *slash = argc > 0 ? std::strrchr(argv[0], '/') : nullptr;
    if (argc == 0 || std::strcmp(slash ? slash + 1 : argv[0], "ld.lld") != 0)
        return __real_main(argc, argv);
    lld::Result r = lld::lldMain(llvm::ArrayRef<const char *>(argv, argc), llvm::outs(), llvm::errs(),
                                 {{lld::Gnu, &lld::elf::link}});
    llvm::outs().flush();
    llvm::errs().flush();
    _exit(r.retCode);
}
