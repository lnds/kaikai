// The C API has no exception-model option, and WebAssembly codegen needs it to keep invoke and landingpad.
#include "llvm/Config/llvm-config.h"
#include "llvm/MC/MCAsmInfo.h"
#include "llvm/Target/TargetMachine.h"
#include "llvm/Target/TargetOptions.h"
#include <llvm-c/TargetMachine.h>

extern "C" void kai_llvm_select_wasm_exception_model(LLVMTargetMachineRef ref) {
    auto *tm = reinterpret_cast<llvm::TargetMachine *>(ref);
    tm->Options.ExceptionModel = llvm::ExceptionHandling::Wasm;
#if LLVM_VERSION_MAJOR >= 23
    const llvm::MCAsmInfo &mai = tm->getMCAsmInfo();
#else
    const llvm::MCAsmInfo &mai = *tm->getMCAsmInfo();
#endif
    const_cast<llvm::MCAsmInfo &>(mai).setExceptionsType(llvm::ExceptionHandling::Wasm);
}
