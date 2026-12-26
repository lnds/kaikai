/* runtime-bc-trim: write a runtime bitcode with its large exported bodies
 * replaced by declarations. tools/gen-runtime-bc.sh runs it once per build, on
 * every runtime_inline bitcode it ships.
 *
 *   runtime-bc-trim <in.bc> <out.bc>
 *
 * Exits 1 when the input cannot be read, parsed or written, and 2 when a
 * deleted block is still referenced.
 *
 * Built against the libLLVM that kaic2 links, so the bitcode it writes is read
 * by that same version. */
#include <stdio.h>
#include <string.h>
#include <llvm-c/BitWriter.h>
#include <llvm-c/Core.h>
#include <llvm-c/IRReader.h>

/* Exported runtime bodies above this many instructions are never worth
 * inlining; the runtime owner object defines them. */
#define TRIM_MAX_INSNS 30

static int has_enum_attr(LLVMValueRef f, const char *name) {
    unsigned kind = LLVMGetEnumAttributeKindForName(name, strlen(name));
    return LLVMGetEnumAttributeAtIndex(f, LLVMAttributeFunctionIndex, kind) != NULL;
}

/* A function keeps its body when the owner must not replace it: a declaration,
 * an internal helper, a `kaix_*` op, or one hinted for inlining. */
static int keeps_body(LLVMValueRef f) {
    if (LLVMIsDeclaration(f) || LLVMGetLinkage(f) != LLVMExternalLinkage) return 1;
    const char *nm = LLVMGetValueName(f);
    if (!nm || strncmp(nm, "kaix_", 5) == 0) return 1;
    return has_enum_attr(f, "alwaysinline") || has_enum_attr(f, "inlinehint");
}

static unsigned insn_count(LLVMValueRef f) {
    unsigned n = 0;
    for (LLVMBasicBlockRef bb = LLVMGetFirstBasicBlock(f); bb; bb = LLVMGetNextBasicBlock(bb))
        for (LLVMValueRef i = LLVMGetFirstInstruction(bb); i; i = LLVMGetNextInstruction(i)) n++;
    return n;
}

static void undef_results(LLVMValueRef f) {
    for (LLVMBasicBlockRef bb = LLVMGetFirstBasicBlock(f); bb; bb = LLVMGetNextBasicBlock(bb))
        for (LLVMValueRef i = LLVMGetFirstInstruction(bb); i; i = LLVMGetNextInstruction(i))
            if (LLVMGetTypeKind(LLVMTypeOf(i)) != LLVMVoidTypeKind)
                LLVMReplaceAllUsesWith(i, LLVMGetUndef(LLVMTypeOf(i)));
}

/* Every instruction goes before any block: a terminator still using a deleted
 * block would write to freed memory when it is erased. */
static void erase_instructions(LLVMValueRef f) {
    for (LLVMBasicBlockRef bb = LLVMGetFirstBasicBlock(f); bb; bb = LLVMGetNextBasicBlock(bb)) {
        LLVMValueRef i;
        while ((i = LLVMGetFirstInstruction(bb)) != NULL) LLVMInstructionEraseFromParent(i);
    }
}

/* Returns 1 if a block is still in use when it is deleted. */
static int delete_blocks(LLVMValueRef f) {
    LLVMBasicBlockRef bb;
    while ((bb = LLVMGetFirstBasicBlock(f)) != NULL) {
        if (LLVMGetFirstUse(LLVMBasicBlockAsValue(bb))) return 1;
        LLVMDeleteBasicBlock(bb);
    }
    return 0;
}

static int trim_runtime_bc(LLVMModuleRef src) {
    for (LLVMValueRef f = LLVMGetFirstFunction(src); f; f = LLVMGetNextFunction(f)) {
        if (keeps_body(f) || insn_count(f) <= TRIM_MAX_INSNS) continue;
        undef_results(f);
        erase_instructions(f);
        if (delete_blocks(f)) return 1;
    }
    return 0;
}

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "usage: runtime-bc-trim <in.bc> <out.bc>\n");
        return 1;
    }
    LLVMContextRef ctx = LLVMContextCreate();
    LLVMMemoryBufferRef buf = NULL;
    char *err = NULL;
    if (LLVMCreateMemoryBufferWithContentsOfFile(argv[1], &buf, &err)) {
        fprintf(stderr, "runtime-bc-trim: %s: %s\n", argv[1], err ? err : "unreadable");
        return 1;
    }
    LLVMModuleRef mod = NULL;
    if (LLVMParseIRInContext(ctx, buf, &mod, &err)) {
        fprintf(stderr, "runtime-bc-trim: %s: %s\n", argv[1], err ? err : "unparsable");
        return 1;
    }
    if (trim_runtime_bc(mod)) {
        fprintf(stderr, "runtime-bc-trim: %s: a trimmed block is still in use\n", argv[1]);
        return 2;
    }
    if (LLVMWriteBitcodeToFile(mod, argv[2])) {
        fprintf(stderr, "runtime-bc-trim: cannot write %s\n", argv[2]);
        return 1;
    }
    return 0;
}
