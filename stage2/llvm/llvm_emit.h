/* Fragment of runtime.h; include runtime.h, never this file. */
/* The program unit's constants arrive as zeroed globals and one function that
 * stores their values: make each store its global's initialiser and drop the
 * function, so a read folds wherever the definition is in sight. A module
 * without the function only declares them. All stay inside the linked image. */
static void kai_llvm_settle_consts(LLVMModuleRef m) {
    LLVMValueRef f = LLVMGetNamedFunction(m, "_kai_unit_consts");
    for (LLVMValueRef g = LLVMGetFirstGlobal(m); g; g = LLVMGetNextGlobal(g)) {
        const char *nm = LLVMGetValueName(g);
        if (strncmp(nm, "_kaiu_ctor_", 11) != 0 && strncmp(nm, "_kaiu_cell_", 11) != 0
            && strncmp(nm, "_kaiu_head_", 11) != 0) continue;
        if (LLVMGetLinkage(g) == LLVMExternalLinkage) LLVMSetVisibility(g, LLVMHiddenVisibility);
        LLVMSetGlobalConstant(g, 1);
    }
    if (!f) return;
    for (LLVMValueRef i = LLVMGetFirstInstruction(LLVMGetEntryBasicBlock(f)); i; i = LLVMGetNextInstruction(i)) {
        if (LLVMIsAStoreInst(i)) LLVMSetInitializer(LLVMGetOperand(i, 1), LLVMGetOperand(i, 0));
    }
    LLVMDeleteFunction(f);
}

/* Bitcode laid out for another architecture links without complaint once its
 * triple is overwritten, and miscompiles; refuse it. */
static int kai_llvm_bc_arch_clash(LLVMModuleRef src, const char *dst_triple, const char *bc_path) {
    const char *src_triple = LLVMGetTarget(src);
    size_t n = 0;
    while (src_triple && dst_triple && src_triple[n] && src_triple[n] != '-') n++;
    if (!src_triple || !dst_triple || (strncmp(src_triple, dst_triple, n) == 0 && (dst_triple[n] == '-' || dst_triple[n] == 0)))
        return 0;
    kai_eprintf("kai: runtime bitcode %s is for %s, but this build targets %s\n", bc_path, src_triple, dst_triple);
    return 1;
}

/* Modular runtime-bc merge: link the SEPARATE-COMPILATION runtime bitcode (its
 * state globals are `external`, owned by the one runtime TU at link) into a
 * partition so O2 inlines the `kaix_*` hot ops, WITHOUT duplicating runtime
 * STATE across the N partition objects.
 *
 * Only the RUNTIME functions the merge brought in are relinked: a function is
 * "from the runtime" iff it was NOT defined in the partition before the
 * merge. The user's own fns keep their linkage, and the runtime's state
 * globals stay `external` references resolved by the runtime owner, so one
 * runtime-state instance survives. The bitcode is already trimmed by
 * tools/runtime-bc-trim.c, so a partition parses and links it as it is.
 * Returns 0 on success or no-op (bc path unset), non-zero only on a real
 * parse/link failure. */
static int64_t kai_llvm_link_runtime_bc_modular(void *m) {
    const char *bc_path = getenv("KAI_NATIVE_RUNTIME_INLINE_BC");
    if (!bc_path || !bc_path[0]) return 0;             /* opt-out: runtime stays an owner-TU call */

    LLVMModuleRef mod = (LLVMModuleRef) m;

    /* Snapshot the partition's OWN function names before the merge, so the
     * post-merge internaliser can tell a runtime body (to fold away) from a
     * user body (to keep external for cross-TU linkage). A partition has a
     * bounded fn count; a flat name set keeps the check simple and allocation
     * a single grow-on-demand array. */
    size_t pre_cap = 64, pre_n = 0;
    char **pre = (char **) malloc(pre_cap * sizeof(char *));
    if (!pre) { kai_eprintf("kai: native modular merge OOM\n"); return 1; }
    for (LLVMValueRef f = LLVMGetFirstFunction(mod); f; f = LLVMGetNextFunction(f)) {
        if (LLVMIsDeclaration(f)) continue;
        const char *nm = LLVMGetValueName(f);
        if (!nm) continue;
        if (pre_n == pre_cap) {
            pre_cap *= 2;
            char **np = (char **) realloc(pre, pre_cap * sizeof(char *));
            if (!np) { free(pre); kai_eprintf("kai: native modular merge OOM\n"); return 1; }
            pre = np;
        }
        pre[pre_n++] = strdup(nm);
    }

    LLVMContextRef ctx = LLVMGetModuleContext(mod);
    LLVMModuleRef src = NULL;
    char *err = NULL;
    if (kai_spare_state == 2 && kai_spare_ctx == ctx && kai_spare_mod) {
        src = kai_spare_mod;
        kai_spare_mod = NULL;
    } else {
        LLVMMemoryBufferRef buf = NULL;
        if (LLVMCreateMemoryBufferWithContentsOfFile(bc_path, &buf, &err)) {
            kai_eprintf("kai: native runtime inline bitcode unreadable (%s): %s\n",
                    bc_path, err ? err : "?");
            if (err) LLVMDisposeMessage(err);
            for (size_t i = 0; i < pre_n; i++) free(pre[i]);
            free(pre);
            return 1;
        }
        if (LLVMGetBitcodeModuleInContext2(ctx, buf, &src)) {
            kai_eprintf("kai: native runtime inline bitcode parse failed (%s)\n", bc_path);
            for (size_t i = 0; i < pre_n; i++) free(pre[i]);
            free(pre);
            return 1;
        }
    }
    if (kai_llvm_bc_arch_clash(src, LLVMGetTarget(mod), bc_path)) {
        for (size_t i = 0; i < pre_n; i++) free(pre[i]);
        free(pre);
        return 1;
    }
    {
        const char *dst_triple = LLVMGetTarget(mod);
        if (dst_triple) LLVMSetTarget(src, dst_triple);
        LLVMSetModuleDataLayout(src, LLVMGetModuleDataLayout(mod));
    }
    /* The linker always takes an external body and takes an
     * available_externally one only where the partition names it, so what the
     * partition cannot reach is never read from the bitcode. */
    for (LLVMValueRef f = LLVMGetFirstFunction(src); f; f = LLVMGetNextFunction(f)) {
        if (!LLVMIsDeclaration(f) && LLVMGetLinkage(f) == LLVMExternalLinkage)
            LLVMSetLinkage(f, LLVMAvailableExternallyLinkage);
    }
    if (LLVMLinkModules2(mod, src)) {
        kai_eprintf("kai: native runtime inline bitcode link failed (%s)\n", bc_path);
        for (size_t i = 0; i < pre_n; i++) free(pre[i]);
        free(pre);
        return 1;
    }

    /* A merged runtime body the owner exports (external in the bitcode) becomes
     * `available_externally`: O2 may still inline it, and a copy it does not
     * consume is dropped before codegen, leaving a call the owner resolves.
     * The bitcode's static helpers go internal. User fns (in the pre set) and
     * the runtime's external state globals are untouched. */
    for (LLVMValueRef f = LLVMGetFirstFunction(mod); f; f = LLVMGetNextFunction(f)) {
        if (LLVMIsDeclaration(f)) continue;
        const char *nm = LLVMGetValueName(f);
        if (!nm) continue;
        int was_user = 0;
        for (size_t i = 0; i < pre_n; i++) {
            if (strcmp(pre[i], nm) == 0) { was_user = 1; break; }
        }
        if (was_user) continue;
        LLVMLinkage l = LLVMGetLinkage(f);
        int exported = l == LLVMExternalLinkage || l == LLVMAvailableExternallyLinkage;
        LLVMSetLinkage(f, exported ? LLVMAvailableExternallyLinkage : LLVMInternalLinkage);
    }

    for (size_t i = 0; i < pre_n; i++) free(pre[i]);
    free(pre);
    return 0;
}

#if KAI_LLVM_STATE_HERE
static void *kai_spare_parse(void *arg) {
    char *bc_path = (char *) arg;
    LLVMMemoryBufferRef buf = NULL;
    char *err = NULL;
    if (LLVMCreateMemoryBufferWithContentsOfFile(bc_path, &buf, &err)) {
        if (err) LLVMDisposeMessage(err);
    } else if (LLVMGetBitcodeModuleInContext2(kai_spare_ctx, buf, &kai_spare_mod)) {
        kai_spare_mod = NULL;
    }
    free(bc_path);
    return NULL;
}

static void kai_spare_join_at_exit(void) {
    if (kai_spare_state == 1) { pthread_join(kai_spare_th, NULL); kai_spare_state = 2; }
}

/* A native emit names the runtime bitcode in its environment; parsing it now
 * takes the work off the path between the last pass and the object. */
__attribute__((constructor)) static void kai_spare_boot(void) {
    const char *bc = getenv("KAI_NATIVE_RUNTIME_INLINE_BC");
    if (!bc || !bc[0]) return;
    kai_spare_ctx = LLVMContextCreate();
    if (pthread_create(&kai_spare_th, NULL, kai_spare_parse, strdup(bc)) != 0) {
        LLVMContextDispose(kai_spare_ctx);
        kai_spare_ctx = NULL;
        return;
    }
    kai_spare_state = 1;
    atexit(kai_spare_join_at_exit);
}
#endif

/* Copy one function attribute (by name) from `src` onto `dst` if `dst` lacks it. */
static void kai_llvm_copy_fn_str_attr(LLVMValueRef dst, LLVMValueRef src,
                                      const char *name, unsigned nlen) {
    if (LLVMGetStringAttributeAtIndex(dst, LLVMAttributeFunctionIndex, name, nlen)) return;
    LLVMAttributeRef a = LLVMGetStringAttributeAtIndex(src, LLVMAttributeFunctionIndex, name, nlen);
    if (a) LLVMAddAttributeAtIndex(dst, LLVMAttributeFunctionIndex, a);
}

/* Give every emitted program function the SAME `target-cpu`/`tune-cpu`/`target-features`
 * the linked runtime bitcode carries, so the inliner sees caller ⊇ callee and
 * folds the `kaix_*` ops into the hot path — without this the featureless
 * program function is not a superset of the featured runtime callee and
 * `areInlineCompatible` refuses every runtime-op inline. The attributes are
 * copied from a runtime function already in the module (clang baked host
 * features into the bc), which guarantees an exact match regardless of what
 * `LLVMGetHostCPUFeatures` reports on this libLLVM build. MUST run after the bc
 * is linked (so a donor is present) and before the opt pipeline. No-op when no
 * runtime function carries the attributes (the legacy cc-links path). */
static void kai_llvm_stamp_host_features(LLVMModuleRef m) {
    LLVMValueRef donor = NULL;
    for (LLVMValueRef f = LLVMGetFirstFunction(m); f; f = LLVMGetNextFunction(f)) {
        if (LLVMIsDeclaration(f)) continue;
        if (LLVMGetStringAttributeAtIndex(f, LLVMAttributeFunctionIndex, "target-features", 15)) {
            donor = f; break;
        }
    }
    if (!donor) return;
    for (LLVMValueRef f = LLVMGetFirstFunction(m); f; f = LLVMGetNextFunction(f)) {
        if (LLVMIsDeclaration(f)) continue;
        kai_llvm_copy_fn_str_attr(f, donor, "target-cpu", 10);
        /* A tuning is a set of features too: a callee tuned past its caller is not inlined. */
        kai_llvm_copy_fn_str_attr(f, donor, "tune-cpu", 8);
        kai_llvm_copy_fn_str_attr(f, donor, "target-features", 15);
    }
}

/* A frame larger than the guard page must touch each page on its way down, or
 * it lands in the stack mapped below without faulting. Only frames past the
 * probe size (4 KiB, no larger than any host page) get the probe loop. */
static void kai_llvm_probe_stacks(LLVMModuleRef m) {
    LLVMAttributeRef probe = LLVMCreateStringAttribute(LLVMGetModuleContext(m),
                                                       "probe-stack", 11, "inline-asm", 10);
    for (LLVMValueRef f = LLVMGetFirstFunction(m); f; f = LLVMGetNextFunction(f)) {
        if (!LLVMIsDeclaration(f)) LLVMAddAttributeAtIndex(f, LLVMAttributeFunctionIndex, probe);
    }
}

static void kai_llvm_init_targets_once(void) {
    LLVMInitializeNativeTarget();
    LLVMInitializeNativeAsmPrinter();
    if (!kai_llvm_wasm_target()) return;
#ifdef KAI_LLVM_WEBASSEMBLY
    LLVMInitializeWebAssemblyTargetInfo();
    LLVMInitializeWebAssemblyTarget();
    LLVMInitializeWebAssemblyTargetMC();
    LLVMInitializeWebAssemblyAsmPrinter();
    LLVMInitializeWebAssemblyAsmParser();
    static const char *eh[] = { "kai", "-wasm-enable-sjlj", "-wasm-use-legacy-eh=false" };
    LLVMParseCommandLineOptions(3, eh, NULL);
#else
    kai_eprintf("kai: this kai was built without the WebAssembly LLVM target\n");
#endif
}

/* Registers the native target and, for a wasm build, the WebAssembly one.
 * Emit workers call it concurrently and LLVM's option registry is not
 * thread-safe, so it runs once. A kai built without the target says so. */
static int kai_llvm_init_targets(void) {
    static pthread_once_t once = PTHREAD_ONCE_INIT;
    pthread_once(&once, kai_llvm_init_targets_once);
#ifdef KAI_LLVM_WEBASSEMBLY
    return 0;
#else
    return kai_llvm_wasm_target() != 0;
#endif
}

#ifdef KAI_LLVM_WEBASSEMBLY
extern void kai_llvm_select_wasm_exception_model(LLVMTargetMachineRef tm);
#endif

static LLVMTargetMachineRef kai_llvm_create_target_machine(LLVMTargetRef target, const char *triple) {
    if (kai_llvm_wasm_target()) {
        LLVMTargetMachineRef tm = LLVMCreateTargetMachine(target, triple, "generic",
            "+exception-handling,+mutable-globals,+sign-ext,+bulk-memory,+nontrapping-fptoint,+reference-types,+multivalue,+tail-call",
            kai_llvm_cgen_level(), LLVMRelocStatic, LLVMCodeModelDefault);
#ifdef KAI_LLVM_WEBASSEMBLY
        if (tm) kai_llvm_select_wasm_exception_model(tm);
#endif
        return tm;
    }
    char *cpu = LLVMGetHostCPUName();
    char *features = LLVMGetHostCPUFeatures();
    LLVMTargetMachineRef tm = LLVMCreateTargetMachine(
        target, triple, cpu ? cpu : "", features ? features : "",
        kai_llvm_cgen_level(), LLVMRelocPIC, LLVMCodeModelDefault);
    /* Unoptimised codegen selects with FastISel, which costs less than the
     * GlobalISel some targets default to at that level. */
    if (tm && kai_llvm_cgen_level() == LLVMCodeGenLevelNone) {
        LLVMSetTargetMachineGlobalISel(tm, 0);
        LLVMSetTargetMachineFastISel(tm, 1);
    }
    if (cpu) LLVMDisposeMessage(cpu);
    if (features) LLVMDisposeMessage(features);
    return tm;
}

/* The wasm lowerings find `setjmp` by name and accept only the wasm C++
 * personality on a function with cleanup pads. */
static void kai_llvm_wasm_prepare(LLVMModuleRef m) {
    LLVMValueRef sj = LLVMGetNamedFunction(m, "_setjmp");
    if (sj) {
        LLVMValueRef plain = LLVMGetNamedFunction(m, "setjmp");
        if (plain) { LLVMReplaceAllUsesWith(sj, plain); LLVMDeleteFunction(sj); }
        else LLVMSetValueName2(sj, "setjmp", 6);
    }
    LLVMContextRef cx = LLVMGetModuleContext(m);
    for (LLVMValueRef f = LLVMGetFirstFunction(m); f; f = LLVMGetNextFunction(f)) {
        size_t n = 0;
        const char *nm = LLVMGetValueName2(f, &n);
        if (!LLVMIsDeclaration(f) || n <= 7 || strncmp(nm, "kai_js:", 7) != 0) continue;
        static const char mod[] = "kai_js";
        LLVMAddAttributeAtIndex(f, LLVMAttributeFunctionIndex,
            LLVMCreateStringAttribute(cx, "wasm-import-module", 18, mod, sizeof mod - 1));
        LLVMAddAttributeAtIndex(f, LLVMAttributeFunctionIndex,
            LLVMCreateStringAttribute(cx, "wasm-import-name", 16, nm + 7, (unsigned) (n - 7)));
    }
    LLVMValueRef pers = NULL;
    for (LLVMValueRef f = LLVMGetFirstFunction(m); f; f = LLVMGetNextFunction(f)) {
        if (LLVMIsDeclaration(f) || !LLVMHasPersonalityFn(f)) continue;
        if (!pers) {
            LLVMTypeRef pty = LLVMFunctionType(LLVMInt32TypeInContext(LLVMGetModuleContext(m)), NULL, 0, 1);
            pers = LLVMGetNamedFunction(m, "__gxx_wasm_personality_v0");
            if (!pers) pers = LLVMAddFunction(m, "__gxx_wasm_personality_v0", pty);
        }
        LLVMSetPersonalityFn(f, pers);
    }
}

/* --- object emission --- */
/* Record the FNV-1a digest of the object at `obj` (decimal), then its size and
 * modification time, in `<dest>.sum`, published by rename before the object
 * itself so a reader that sees the new record with the old object, or the
 * reverse, finds a mismatch. A cached object is trusted only while its size
 * and time, or else its bytes, match this record. */
/* Two threads of one process may publish the same content-named file, so a
 * temporary name carries a serial besides the process id. */
static unsigned long kai_tmp_serial(void) {
    static unsigned long next = 0;
    return __atomic_add_fetch(&next, 1, __ATOMIC_RELAXED);
}

static void kai_obj_seal(const char *obj, const char *dest) {
    FILE *fp = fopen(obj, "rb");
    if (!fp) return;
    unsigned char *all = NULL;
    size_t len = 0, cap = 0, n;
    char buf[65536];
    while ((n = fread(buf, 1, sizeof buf, fp)) > 0) {
        if (len + n > cap) {
            cap = (len + n) * 2;
            unsigned char *g = (unsigned char *) realloc(all, cap);
            if (!g) { free(all); fclose(fp); return; }
            all = g;
        }
        memcpy(all + len, buf, n);
        len += n;
    }
    int bad = ferror(fp);
    fclose(fp);
    int64_t h = (int64_t) kai_fnv1a64((const char *) all, len);
    free(all);
    struct stat st;
    if (bad || stat(obj, &st) != 0) return;
#if defined(__APPLE__)
    struct timespec mt = st.st_mtimespec;
#else
    struct timespec mt = st.st_mtim;
#endif
    char sum[4096], tmp[4096];
    snprintf(sum, sizeof sum, "%s.sum", dest);
    snprintf(tmp, sizeof tmp, "%s.tmp%ld.%lu", sum, (long) getpid(), kai_tmp_serial());
    FILE *out = fopen(tmp, "wb");
    if (!out) return;
    int wrote = fprintf(out, "%lld %lld %lld %lld", (long long) h, (long long) st.st_size,
                        (long long) mt.tv_sec, (long long) mt.tv_nsec) > 0;
    if (fclose(out) != 0) wrote = 0;
    if (!wrote || rename(tmp, sum) != 0) unlink(tmp);
}

/* Partition emit pool. With KAI_NATIVE_JOBS > 1 a partition's verify, runtime
 * merge, O2 and emit run on a worker while the walk builds the next partition.
 * A partition owns its LLVMContext, so a worker shares no LLVM state with the
 * walk or another worker, and it never touches the kaikai heap. The `exit`
 * prim drains the queue, so every queued object is published before the
 * process exits; a failed one exits 1. */
typedef struct KaiEmitJob { LLVMModuleRef m; char *out; struct KaiEmitJob *next; } KaiEmitJob;

#define KAI_EMIT_MAX_WORKERS 64
#if defined(KAI_SEPARATE_COMPILATION)
extern pthread_mutex_t kai_emit_mu;
extern pthread_cond_t kai_emit_work_cv;
extern pthread_cond_t kai_emit_idle_cv;
extern KaiEmitJob *kai_emit_head;
extern KaiEmitJob *kai_emit_tail;
extern pthread_t kai_emit_threads[KAI_EMIT_MAX_WORKERS];
extern int kai_emit_nworkers;
extern int kai_emit_started;
extern int kai_emit_busy;
extern int kai_emit_failed;
extern int kai_emit_stop;
extern int kai_emit_dumped;
extern char **kai_emit_outs;
extern size_t kai_emit_nouts;
extern size_t kai_emit_capouts;
#endif
#if KAI_LLVM_STATE_HERE
KAI_LLVM_STATE pthread_mutex_t kai_emit_mu = PTHREAD_MUTEX_INITIALIZER;
KAI_LLVM_STATE pthread_cond_t kai_emit_work_cv = PTHREAD_COND_INITIALIZER;
KAI_LLVM_STATE pthread_cond_t kai_emit_idle_cv = PTHREAD_COND_INITIALIZER;
KAI_LLVM_STATE KaiEmitJob *kai_emit_head = NULL;
KAI_LLVM_STATE KaiEmitJob *kai_emit_tail = NULL;
KAI_LLVM_STATE pthread_t kai_emit_threads[KAI_EMIT_MAX_WORKERS];
KAI_LLVM_STATE int kai_emit_nworkers = -1;
KAI_LLVM_STATE int kai_emit_started = 0;
KAI_LLVM_STATE int kai_emit_busy = 0;
KAI_LLVM_STATE int kai_emit_failed = 0;
KAI_LLVM_STATE int kai_emit_stop = 0;
KAI_LLVM_STATE int kai_emit_dumped = 0;
KAI_LLVM_STATE char **kai_emit_outs = NULL;
KAI_LLVM_STATE size_t kai_emit_nouts = 0;
KAI_LLVM_STATE size_t kai_emit_capouts = 0;
#endif

/* Print `m` to `path`, after the modules this process printed there before. */
static void kai_llvm_dump_ir(LLVMModuleRef m, const char *path) {
    char *text = LLVMPrintModuleToString(m);
    pthread_mutex_lock(&kai_emit_mu);
    FILE *f = fopen(path, kai_emit_dumped ? "ab" : "wb");
    if (f) {
        fputs(text, f);
        fclose(f);
        kai_emit_dumped = 1;
    }
    pthread_mutex_unlock(&kai_emit_mu);
    LLVMDisposeMessage(text);
}

/* --- codegen on several threads --- */
/* A large optimised module is lowered in contiguous runs of its functions, each
 * in its own context, and `ld -r` joins the objects: the passes have already
 * run on the whole module, so the machine code is the same. */
#if defined(__APPLE__)
#define KAI_SPLIT_MAX 8
#define KAI_SPLIT_MIN 16000
#define KAI_SPLIT_GRAIN 6000

static size_t kai_split_size(LLVMValueRef f) {
    size_t n = 0;
    for (LLVMBasicBlockRef b = LLVMGetFirstBasicBlock(f); b; b = LLVMGetNextBasicBlock(b))
        for (LLVMValueRef i = LLVMGetFirstInstruction(b); i; i = LLVMGetNextInstruction(i)) n++;
    return n;
}

/* How many runs `m` is worth, 1 for none: KAI_NATIVE_SPLIT caps them. */
static int kai_split_parts(LLVMModuleRef m) {
    /* `ld -r` would leave debug info behind in the parts. */
    if (kai_llvm_wasm_target() || LLVMGetFirstGlobalAlias(m) || LLVMGetNamedMetadata(m, "llvm.dbg.cu", 11)) return 1;
    const char *e = getenv("KAI_NATIVE_SPLIT");
    long cap = (e && e[0]) ? strtol(e, NULL, 10) : sysconf(_SC_NPROCESSORS_ONLN);
    if (cap > KAI_SPLIT_MAX) cap = KAI_SPLIT_MAX;
    size_t total = 0;
    for (LLVMValueRef f = LLVMGetFirstFunction(m); f; f = LLVMGetNextFunction(f)) total += kai_split_size(f);
    long k = total < KAI_SPLIT_MIN ? 1 : (long) (total / KAI_SPLIT_GRAIN);
    if (k > cap) k = cap;
    return k < 2 ? 1 : (int) k;
}

/* A symbol one run may take from another: `tag` keeps it apart from the same
 * name in another object, and hidden keeps it inside the linked image. A
 * private constant of no significant address stays, copied into each run. */
static void kai_split_promote(LLVMValueRef v, const char *tag, unsigned *anon, int is_global) {
    LLVMLinkage l = LLVMGetLinkage(v);
    if (l != LLVMInternalLinkage && l != LLVMPrivateLinkage) return;
    if (is_global && l == LLVMPrivateLinkage && LLVMIsGlobalConstant(v)
        && LLVMGetUnnamedAddress(v) == LLVMGlobalUnnamedAddr) return;
    size_t n = 0;
    const char *nm = LLVMGetValueName2(v, &n);
    char *out = (char *) malloc(n + strlen(tag) + 16);
    if (n == 0) sprintf(out, "_kai_part_%u%s", ++*anon, tag);
    else sprintf(out, "%s%s", nm, tag);
    LLVMSetValueName2(v, out, strlen(out));
    free(out);
    LLVMSetLinkage(v, LLVMExternalLinkage);
    LLVMSetVisibility(v, LLVMHiddenVisibility);
}

typedef struct {
    LLVMMemoryBufferRef bc;
    size_t lo, hi;
    int first, rc;
    char path[4096];
    pthread_t th;
} KaiSplitPart;

/* Turn a definition into a declaration, so no codegen pass visits its body. */
static void kai_split_drop_body(LLVMValueRef f) {
    for (LLVMBasicBlockRef b = LLVMGetFirstBasicBlock(f); b; b = LLVMGetNextBasicBlock(b)) {
        LLVMValueRef i, next;
        for (i = LLVMGetFirstInstruction(b); i; i = next) {
            next = LLVMGetNextInstruction(i);
            if (LLVMGetFirstUse(i)) LLVMReplaceAllUsesWith(i, LLVMGetUndef(LLVMTypeOf(i)));
            LLVMInstructionEraseFromParent(i);
        }
    }
    while (LLVMGetFirstBasicBlock(f)) LLVMDeleteBasicBlock(LLVMGetFirstBasicBlock(f));
    LLVMSetPersonalityFn(f, NULL);
    LLVMSetSubprogram(f, NULL);
    LLVMGlobalClearMetadata(f);
    LLVMSetLinkage(f, LLVMExternalLinkage);
    LLVMSetVisibility(f, LLVMHiddenVisibility);
}

/* Keep of the module in `bc` the functions [lo, hi) of its definition order;
 * the first run alone defines the variables and the appending arrays. */
static void *kai_split_worker(void *arg) {
    KaiSplitPart *p = (KaiSplitPart *) arg;
    p->rc = 1;
    LLVMContextRef cx = LLVMContextCreate();
    LLVMModuleRef m = NULL;
    LLVMMemoryBufferRef copy = LLVMCreateMemoryBufferWithMemoryRangeCopy(
        LLVMGetBufferStart(p->bc), LLVMGetBufferSize(p->bc), "part");
    if (LLVMParseBitcodeInContext2(cx, copy, &m)) { LLVMDisposeMemoryBuffer(copy); LLVMContextDispose(cx); return NULL; }
    LLVMDisposeMemoryBuffer(copy);
    size_t at = 0;
    for (LLVMValueRef f = LLVMGetFirstFunction(m); f; f = LLVMGetNextFunction(f)) {
        if (LLVMIsDeclaration(f)) continue;
        if (LLVMGetLinkage(f) == LLVMAvailableExternallyLinkage) { kai_split_drop_body(f); continue; }
        if (at < p->lo || at >= p->hi) kai_split_drop_body(f);
        at++;
    }
    if (!p->first) {
        LLVMValueRef next;
        for (LLVMValueRef g = LLVMGetFirstGlobal(m); g; g = next) {
            next = LLVMGetNextGlobal(g);
            if (LLVMIsDeclaration(g) || LLVMGetLinkage(g) == LLVMPrivateLinkage) continue;
            if (LLVMGetLinkage(g) == LLVMAppendingLinkage) { LLVMDeleteGlobal(g); continue; }
            LLVMSetInitializer(g, NULL);
            LLVMSetLinkage(g, LLVMExternalLinkage);
            /* Hidden, so a read addresses it as the run that defines it does. */
            LLVMSetVisibility(g, LLVMHiddenVisibility);
        }
    }
    char *triple = LLVMGetDefaultTargetTriple();
    LLVMTargetRef target = NULL;
    char *err = NULL;
    if (!LLVMGetTargetFromTriple(LLVMGetTarget(m), &target, &err)) {
        LLVMTargetMachineRef tm = kai_llvm_create_target_machine(target, LLVMGetTarget(m));
        if (!LLVMTargetMachineEmitToFile(tm, m, p->path, LLVMObjectFile, &err)) p->rc = 0;
        LLVMDisposeTargetMachine(tm);
    }
    if (err) LLVMDisposeMessage(err);
    LLVMDisposeMessage(triple);
    LLVMDisposeModule(m);
    LLVMContextDispose(cx);
    return NULL;
}

static int kai_split_join_objects(KaiSplitPart *parts, int k, const char *out) {
    char *argv[KAI_SPLIT_MAX + 8];
    int n = 0;
    argv[n++] = (char *) "/usr/bin/ld";
    argv[n++] = (char *) "-r";
    argv[n++] = (char *) "-keep_private_externs";
    argv[n++] = (char *) "-o";
    argv[n++] = (char *) out;
    for (int i = 0; i < k; i++) argv[n++] = parts[i].path;
    argv[n] = NULL;
    pid_t pid;
    extern char **environ;
    if (posix_spawn(&pid, argv[0], NULL, NULL, argv, environ) != 0) return 1;
    int st = 0;
    while (waitpid(pid, &st, 0) < 0) if (errno != EINTR) return 1;
    return !(WIFEXITED(st) && WEXITSTATUS(st) == 0);
}

/* Lower the optimised module `m` into the object `out` in `k` runs. Returns
 * non-zero with `m` still whole, so the caller can lower it at once. */
static int kai_split_emit(LLVMModuleRef m, const char *out, const char *dest, int k) {
    const char *base = strrchr(dest, '/');
    char tag[24];
    snprintf(tag, sizeof tag, "$%016llx",
             (unsigned long long) kai_fnv1a64(base ? base + 1 : dest, strlen(base ? base + 1 : dest)));
    unsigned anon = 0;
    for (LLVMValueRef f = LLVMGetFirstFunction(m); f; f = LLVMGetNextFunction(f))
        if (!LLVMIsDeclaration(f)) kai_split_promote(f, tag, &anon, 0);
    for (LLVMValueRef g = LLVMGetFirstGlobal(m); g; g = LLVMGetNextGlobal(g))
        if (!LLVMIsDeclaration(g)) kai_split_promote(g, tag, &anon, 1);

    size_t total = 0, nf = 0;
    for (LLVMValueRef f = LLVMGetFirstFunction(m); f; f = LLVMGetNextFunction(f)) {
        if (LLVMIsDeclaration(f) || LLVMGetLinkage(f) == LLVMAvailableExternallyLinkage) continue;
        total += kai_split_size(f);
        nf++;
    }
    KaiSplitPart parts[KAI_SPLIT_MAX];
    LLVMMemoryBufferRef bc = LLVMWriteBitcodeToMemoryBuffer(m);
    size_t at = 0, seen = 0;
    LLVMValueRef f = LLVMGetFirstFunction(m);
    for (int i = 0; i < k; i++) {
        parts[i].bc = bc;
        parts[i].lo = at;
        parts[i].first = i == 0;
        size_t upto = total * (size_t) (i + 1) / (size_t) k;
        for (; f && at < nf && (i == k - 1 || seen < upto); f = LLVMGetNextFunction(f)) {
            if (LLVMIsDeclaration(f) || LLVMGetLinkage(f) == LLVMAvailableExternallyLinkage) continue;
            seen += kai_split_size(f);
            at++;
        }
        parts[i].hi = at;
        snprintf(parts[i].path, sizeof parts[i].path, "%s.p%d", out, i);
    }
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setstacksize(&attr, (size_t) 64 << 20);
    int started = 1;
    for (; started < k; started++)
        if (pthread_create(&parts[started].th, &attr, kai_split_worker, &parts[started]) != 0) break;
    pthread_attr_destroy(&attr);
    kai_split_worker(&parts[0]);
    int bad = started < k;
    for (int i = 1; i < started; i++) pthread_join(parts[i].th, NULL);
    for (int i = 0; i < started; i++) bad |= parts[i].rc;
    if (!bad) bad = kai_split_join_objects(parts, k, out);
    for (int i = 0; i < started; i++) unlink(parts[i].path);
    LLVMDisposeMemoryBuffer(bc);
    return bad;
}
#endif

/* A module is verified unless the build is a debug one; `KAI_NATIVE_VERIFY=1`
 * asks for it there too. */
static int kai_llvm_verifies(void) {
    const char *e = getenv("KAI_NATIVE_VERIFY");
    if (e && e[0]) return strcmp(e, "0") != 0;
    return !kai_llvm_debug_build();
}

/* A literal's cell as a constant of the image: the immortal count, the tag and
 * the payload fields, padded to a whole value. The union starts at offset 8 on
 * every target. */
static LLVMValueRef kai_llvm_literal_cell(LLVMModuleRef m, int tag, LLVMValueRef first,
                                          LLVMValueRef second) {
    LLVMContextRef ctx = LLVMGetModuleContext(m);
    LLVMTypeRef i8 = LLVMInt8TypeInContext(ctx);
    LLVMValueRef fields[7];
    unsigned n = 0;
    fields[n++] = LLVMConstInt(LLVMInt32TypeInContext(ctx), (unsigned long long) INT32_MAX, 0);
    fields[n++] = LLVMConstInt(i8, (unsigned long long) tag, 0);
    fields[n++] = LLVMConstInt(i8, 0, 0);
    fields[n++] = LLVMConstInt(LLVMInt16TypeInContext(ctx), 0, 0);
    fields[n++] = first;
    if (second) fields[n++] = second;
    fields[n++] = LLVMConstNull(LLVMArrayType(i8, (unsigned) sizeof(KaiValue)));
    LLVMValueRef init = LLVMConstStructInContext(ctx, fields, n, 0);
    LLVMValueRef g = LLVMAddGlobal(m, LLVMTypeOf(init), "lit");
    LLVMSetInitializer(g, init);
    LLVMSetGlobalConstant(g, 1);
    LLVMSetLinkage(g, LLVMPrivateLinkage);
    LLVMSetUnnamedAddr(g, 1);
    LLVMSetAlignment(g, 16);
    return g;
}

/* The emitter boxes a literal by calling its constructor on constants. Replace
 * each such call by the address of a static cell, before the constructor's body
 * is linked in, so evaluating a literal neither allocates nor counts. */
static void kai_llvm_static_literals_of(LLVMModuleRef m, const char *ctor, int is_str) {
    LLVMValueRef f = LLVMGetNamedFunction(m, ctor);
    if (!f) return;
    LLVMUseRef use = LLVMGetFirstUse(f);
    while (use) {
        LLVMValueRef call = LLVMGetUser(use);
        use = LLVMGetNextUse(use);
        if (!LLVMIsACallInst(call) || LLVMGetCalledValue(call) != f) continue;
        LLVMValueRef first = LLVMGetOperand(call, 0);
        LLVMValueRef cell;
        if (is_str) {
            LLVMValueRef len = LLVMGetOperand(call, 1);
            if (!LLVMIsAGlobalVariable(first) || !LLVMIsAConstantInt(len)) continue;
            LLVMContextRef ctx = LLVMGetModuleContext(m);
            LLVMTargetDataRef dl = LLVMGetModuleDataLayout(m);
            LLVMTypeRef size_t_ty = LLVMIntPtrTypeInContext(ctx, dl);
            cell = kai_llvm_literal_cell(
                m, KAI_STR, LLVMConstInt(size_t_ty, LLVMConstIntGetZExtValue(len), 0), first);
        } else {
            if (!LLVMIsAConstantFP(first)) continue;
            cell = kai_llvm_literal_cell(m, KAI_REAL, first, NULL);
        }
        LLVMReplaceAllUsesWith(call, cell);
        LLVMInstructionEraseFromParent(call);
    }
}

static void kai_llvm_static_literals(LLVMModuleRef m) {
    kai_llvm_static_literals_of(m, "kaix_str_n", 1);
    kai_llvm_static_literals_of(m, "kaix_real", 0);
}

/* Verify the module, link the runtime bitcode, optimise, and emit a native
 * object at `out`, in process. Returns 0 on success, non-zero on a verify, link, pass or codegen
 * failure. */
static int64_t kai_llvm_emit_object_impl(void *m, const char *out) {
    int64_t rc = 0;
    char *err = NULL;

    kai_llvm_settle_consts((LLVMModuleRef) m);

    /* Debug hook (KIR native walk): dump the in-memory IR of every module to
     * the file KAI_NATIVE_DUMP_IR names before verify, so a malformed module can
     * be inspected. Off by default; never affects the emitted object. */
    {
        const char *ir_path = getenv("KAI_NATIVE_DUMP_IR");
        if (ir_path && ir_path[0]) kai_llvm_dump_ir((LLVMModuleRef) m, ir_path);
    }

    if (kai_llvm_verifies() &&
        LLVMVerifyModule((LLVMModuleRef) m, LLVMReturnStatusAction, &err)) {
        kai_eprintf("kai: native module verify failed: %s\n", err ? err : "?");
        if (err) LLVMDisposeMessage(err);
        return 1;
    }
    if (err) { LLVMDisposeMessage(err); err = NULL; }

    if (kai_llvm_init_targets()) return 1;

    char *triple = kai_llvm_target_triple();
    LLVMTargetRef target = NULL;
    if (LLVMGetTargetFromTriple(triple, &target, &err)) {
        kai_eprintf("kai: native target lookup failed: %s\n", err ? err : "?");
        if (err) LLVMDisposeMessage(err);
        LLVMDisposeMessage(triple);
        return 1;
    }
    LLVMTargetMachineRef tm = kai_llvm_create_target_machine(target, triple);
    LLVMSetTarget((LLVMModuleRef) m, triple);
    LLVMSetModuleDataLayout((LLVMModuleRef) m, LLVMCreateTargetDataLayout(tm));

    /* Needs the target's data layout, and the constructors still undefined. */
    kai_llvm_static_literals((LLVMModuleRef) m);

    /* Link the runtime as bitcode BEFORE opt, so the passes see the `kaix_*`
     * bodies; needs the triple and data layout set above.
     *
     * Only the merged FUNCTIONS are internalised, so neither runtime state is
     * duplicated nor the linkage of the partition's own functions stripped. */
    if (kai_llvm_link_runtime_bc_modular(m)) {
        LLVMDisposeTargetMachine(tm);
        LLVMDisposeMessage(triple);
        return 1;
    }

    /* Propagate the runtime bc's host target-cpu/features onto the emitted
     * program functions so the opt pipeline can inline the runtime ops. Runs
     * on the linked module (donor present) and before the passes. */
    kai_llvm_stamp_host_features((LLVMModuleRef) m);
    if (kai_llvm_wasm_target()) kai_llvm_wasm_prepare((LLVMModuleRef) m);
    else kai_llvm_probe_stacks((LLVMModuleRef) m);

    /* Optimise in process before codegen (see kai_llvm_pass_pipeline). A pass
     * error aborts before EmitToFile: no half-optimised object. */
    if (kai_llvm_run_passes((LLVMModuleRef) m, tm)) {
        LLVMDisposeTargetMachine(tm);
        LLVMDisposeMessage(triple);
        return 1;
    }

    /* ELF garbage-collects at section granularity, and the C API has no
     * FunctionSections toggle, so stamp every defined function into its own
     * .text.<name> section; the executable link then passes --gc-sections.
     * Mach-O needs nothing here: LLVM emits subsections-via-symbols and the
     * link dead-strips per atom. A debug link drops nothing, so a debug
     * object keeps one text section; wasm needs them in every build. */
#if !defined(__APPLE__) && !defined(_WIN32)
    int sectioned = kai_llvm_wasm_target() || !kai_llvm_debug_build();
    for (LLVMValueRef fsec = sectioned ? LLVMGetFirstFunction((LLVMModuleRef) m) : NULL;
         fsec; fsec = LLVMGetNextFunction(fsec)) {
        if (LLVMIsDeclaration(fsec)) continue;
        const char *cursec = LLVMGetSection(fsec);
        if (cursec && cursec[0]) continue;
        size_t fnlen = 0;
        const char *fname = LLVMGetValueName2(fsec, &fnlen);
        if (!fname || fnlen == 0) continue;
        char *secname = (char *) malloc(fnlen + 7);
        if (!secname) continue;
        memcpy(secname, ".text.", 6);
        memcpy(secname + 6, fname, fnlen);
        secname[fnlen + 6] = '\0';
        LLVMSetSection(fsec, secname);
        free(secname);
    }
#endif

    /* Atomic publish: emit to a pid-suffixed sibling, then rename() onto the
     * final path. A content-addressed object (the shared core cache) can be
     * read by a concurrent build the moment it exists, so it must never be
     * observable half-written; rename within one directory is atomic. */
    {
        char tmp_out[4096];
        snprintf(tmp_out, sizeof tmp_out, "%s.tmp%ld.%lu", out, (long) getpid(), kai_tmp_serial());
        int joined = 0;
#if defined(__APPLE__)
        int parts = kai_split_parts((LLVMModuleRef) m);
        if (parts > 1) joined = !kai_split_emit((LLVMModuleRef) m, tmp_out, out, parts);
#endif
        if (!joined && LLVMTargetMachineEmitToFile(tm, (LLVMModuleRef) m, tmp_out, LLVMObjectFile, &err)) {
            kai_eprintf("kai: native object emit failed: %s: %s\n", tmp_out, err ? err : "?");
            if (err) LLVMDisposeMessage(err);
            unlink(tmp_out);
            rc = 1;
        } else {
            kai_obj_seal(tmp_out, out);
            if (rename(tmp_out, out) != 0) {
                kai_eprintf("kai: native object publish failed: %s -> %s\n", tmp_out, out);
                unlink(tmp_out);
                rc = 1;
            }
        }
    }

    LLVMDisposeTargetMachine(tm);
    LLVMDisposeMessage(triple);
    return rc;
}

static int kai_emit_pool_on(void) {
    if (kai_emit_nworkers < 0) {
        const char *e = getenv("KAI_NATIVE_JOBS");
        long n = (e && e[0]) ? strtol(e, NULL, 10) : 1;
        kai_emit_nworkers = n > KAI_EMIT_MAX_WORKERS ? KAI_EMIT_MAX_WORKERS : (int) n;
    }
    return kai_emit_nworkers > 1;
}

static void *kai_emit_worker(void *arg) {
    (void) arg;
    for (;;) {
        pthread_mutex_lock(&kai_emit_mu);
        while (!kai_emit_head && !kai_emit_stop) pthread_cond_wait(&kai_emit_work_cv, &kai_emit_mu);
        KaiEmitJob *job = kai_emit_head;
        if (!job) { pthread_mutex_unlock(&kai_emit_mu); return NULL; }
        kai_emit_head = job->next;
        if (!kai_emit_head) kai_emit_tail = NULL;
        pthread_mutex_unlock(&kai_emit_mu);
        int64_t rc = kai_llvm_emit_object_impl(job->m, job->out);
        free(job->out);
        free(job);
        pthread_mutex_lock(&kai_emit_mu);
        if (rc) kai_emit_failed++;
        if (--kai_emit_busy == 0) pthread_cond_broadcast(&kai_emit_idle_cv);
        pthread_mutex_unlock(&kai_emit_mu);
    }
}

/* A failing exit may come from one fiber thread while others still run LLVM,
 * whose statics exit() destroys under them: once the queue is drained, such an
 * exit leaves through _exit. */
static void kai_emit_pool_drain(int code) {
    static pthread_mutex_t leaving = PTHREAD_MUTEX_INITIALIZER;
    int leave = code != 0 && kai_rc_mt;
    if (!kai_emit_started && !leave) return;
    if (leave) pthread_mutex_lock(&leaving); /* the first exit keeps its status */
    pthread_mutex_lock(&kai_emit_mu);
    while (code != 0 && kai_emit_head) {
        KaiEmitJob *job = kai_emit_head;
        kai_emit_head = job->next;
        free(job->out);
        free(job);
        kai_emit_busy--;
    }
    kai_emit_tail = kai_emit_head;
    kai_emit_stop = 1;
    pthread_cond_broadcast(&kai_emit_work_cv);
    while (kai_emit_busy > 0) pthread_cond_wait(&kai_emit_idle_cv, &kai_emit_mu);
    int failed = kai_emit_failed;
    int started = kai_emit_started;
    kai_emit_started = 0;
    pthread_mutex_unlock(&kai_emit_mu);
    for (int i = 0; i < started; i++) pthread_join(kai_emit_threads[i], NULL);
    if (failed && code == 0) { fflush(NULL); _exit(1); }
    if (leave) { fflush(NULL); _exit(code); }
}

/* Workers block SIGCHLD so the reactor's wake signal stays on the scheduler. */
static void kai_emit_worker_start(void) {
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setstacksize(&attr, (size_t) 64 << 20);
    sigset_t block_set, prev_set;
    sigemptyset(&block_set);
    sigaddset(&block_set, SIGCHLD);
    pthread_sigmask(SIG_BLOCK, &block_set, &prev_set);
    kai_rc_go_mt();
    if (pthread_create(&kai_emit_threads[kai_emit_started], &attr, kai_emit_worker, NULL) != 0) {
        kai_eprintf("kai: native emit pthread_create failed: %s\n", strerror(errno));
        _exit(1);
    }
    pthread_sigmask(SIG_SETMASK, &prev_set, NULL);
    pthread_attr_destroy(&attr);
    kai_emit_started++;
}

/* An object already queued is not queued again: outputs are content-addressed,
 * and two writers of one path would race on its temp name. */
static int kai_emit_seen(const char *out) {
    for (size_t i = 0; i < kai_emit_nouts; i++) if (strcmp(kai_emit_outs[i], out) == 0) return 1;
    if (kai_emit_nouts == kai_emit_capouts) {
        kai_emit_capouts = kai_emit_capouts ? kai_emit_capouts * 2 : 64;
        kai_emit_outs = (char **) realloc(kai_emit_outs, kai_emit_capouts * sizeof(char *));
    }
    kai_emit_outs[kai_emit_nouts++] = strdup(out);
    return 0;
}

static int64_t kai_emit_pool_submit(LLVMModuleRef m, const char *out) {
    pthread_mutex_lock(&kai_emit_mu);
    /* The process is exiting: a job queued now would start a worker the drain
     * does not wait for. */
    while (kai_emit_stop) pthread_cond_wait(&kai_emit_work_cv, &kai_emit_mu);
    if (kai_emit_seen(out)) { pthread_mutex_unlock(&kai_emit_mu); return 0; }
    KaiEmitJob *job = (KaiEmitJob *) malloc(sizeof(KaiEmitJob));
    job->m = m;
    job->out = strdup(out);
    job->next = NULL;
    if (kai_emit_tail) kai_emit_tail->next = job; else kai_emit_head = job;
    kai_emit_tail = job;
    kai_emit_busy++;
    /* A worker per job in flight, up to the limit: one object needs one thread. */
    if (kai_emit_started < kai_emit_nworkers && kai_emit_busy > kai_emit_started)
        kai_emit_worker_start();
    pthread_cond_signal(&kai_emit_work_cv);
    pthread_mutex_unlock(&kai_emit_mu);
    /* Test hook: an exit taken while partitions are in flight. */
    const char *after = getenv("KAI_NATIVE_EMIT_EXIT_AFTER");
    if (after && (size_t) strtol(after, NULL, 10) == kai_emit_nouts) kai_exit(3);
    return 0;
}

/* One partition of a modular build. With KAI_NATIVE_RUNTIME_INLINE_BC set,
 * merges the separate-compilation runtime bc so O2 inlines the `kaix_*` hot
 * ops into this partition (runtime state stays external, owned by the runtime
 * TU — no per-partition duplication). Unset → no merge, the runtime is one
 * owner TU linked by cc (the legacy path). Cross-TU user symbols keep external
 * linkage either way. */
/* The name of a specialised copy settles its code, so each object defines the
 * ones it reaches, with the lambdas lifted out of them, and the linker keeps one. */
static void kai_llvm_merge_copies(LLVMModuleRef m) {
    for (LLVMValueRef f = LLVMGetFirstFunction(m); f; f = LLVMGetNextFunction(f)) {
        size_t n;
        if (LLVMIsDeclaration(f) || LLVMGetLinkage(f) != LLVMExternalLinkage) continue;
        if (strstr(LLVMGetValueName2(f, &n), "__copy__")) LLVMSetLinkage(f, LLVMWeakODRLinkage);
    }
}

static int64_t kai_llvm_emit_object_raw(void *m, KaiValue *path) {
    kai_llvm_merge_copies((LLVMModuleRef) m);
    int64_t rc = kai_emit_pool_on() ? kai_emit_pool_submit((LLVMModuleRef) m, path->as.s.bytes)
                                    : kai_llvm_emit_object_impl(m, path->as.s.bytes);
    kai_decref(path);
    return rc;
}
