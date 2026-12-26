/* In-process libLLVM C-API forwarders (docs/kir-design.md §7.2).
 * Compiler-only: runtime.h includes this under KAI_LLVM or KAI_LLVM_BRIDGE,
 * which only builds of the compiler set; the user runtime install does not
 * carry it.
 *
 * ABI: a handle parameter or result is a raw `void *` (an LLVM object
 * pointer), typed `TyHandle` on the kaikai side (raw, MUnboxed, non-RC). It
 * must NEVER pass through `kai_int` / tagged-Int boxing, which would corrupt
 * the pointer; hence raw UFn calls and not the extern-"C" FFI shim, which
 * reboxes every result to `KaiValue *`. */
#ifndef KAI_RUNTIME_LLVM_BRIDGE_H
#define KAI_RUNTIME_LLVM_BRIDGE_H
#ifdef KAI_LLVM
#include "llvm_ctx.h"
#include "llvm_codegen.h"
#include "llvm_emit.h"
#else /* !KAI_LLVM */
#include "llvm_stubs.h"
#endif /* KAI_LLVM */
#endif /* KAI_RUNTIME_LLVM_BRIDGE_H */
