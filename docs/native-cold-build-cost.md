# Where a cold native build spends its CPU time

Measured on 2026-12-23 at the v0.210.1 compiler sources (`d25a9976b`): `kai build` of the compiler itself (`stage2/main.kai`), starting from an empty cache. No generated code changed. Causes 1, 2 and 4 have been acted on since; every number outside *The prologue, once per build*, *Inlining less of the runtime* and *The code generator of `--debug`* is from before that.

## Summary

- **Inlining the runtime is half of the build.** Without the runtime bitcode the same build retires 49 % fewer instructions. Merging the bitcode is only 3 %; the rest is O2 and codegen working on IR that inlining made 4.8 times larger.
- **Lowering repeats whole-program work in every partition.** Each of the 435 partitions declares every function of the program, registers every evidence frame and builds an index over all of them before it lowers its own functions. That is 25 % of the instructions, on one thread, and it takes most of the wall time.
- **No user function is compiled twice.** Sharing generic code between partitions would save nothing.
- **`kai build --debug` on an empty cache does not use LLVM in 0.210.1.** It falls back to the C backend because of a bug, and native `--debug` cannot build the compiler because of another. The `--debug` time in the request for this note (719 CPU seconds in 137 s, on Linux x86_64) most likely measures `cc -O0` too: it kept about 5 cores busy, and native `--debug` uses one thread. That was not reproduced on Linux.

## Machine and method

Apple M3 Max (12 performance and 4 efficiency cores), 64 GB, macOS 27.3, 16 emit threads. `kaic2` was built with `cc -O2` and linked to the static libLLVM 22.1.8 of the release (`make llvm-prebuilt`). The wrapper, stdlib and `runtime_inline.bc` are those of the installed 0.210.1. The numbers are for arm64; shares on x86_64 will differ.

The phases come from a scratch patch to `stage2/llvm/` (at the end of this note) that reads the clock of the current thread around each phase. It has two modes: retired instructions and CPU time.

**Instructions are the reference.** Other work was running on the machine, and the CPU seconds of identical builds went from 519 to 770. Their instruction counts stayed within 0.6 %: 3,819 and 3,820 G for the unmodified release, 3,818 to 3,839 G with the patch. The phases add up to 99.97 % of the total.

## Default level

One build in instructions, three in CPU seconds (range).

| Phase | Instructions | Share | CPU seconds |
|---|---:|---:|---:|
| Front end, up to the first partition | 377 G | 9.8 % | 36 – 43 |
| Cache keys and lookups inside `kaic2` | 15 G | 0.4 % | 2.4 – 2.8 |
| Lowering: whole-program prologue, per partition | 971 G | 25.3 % | 102 – 125 |
| Lowering: the function bodies | 26 G | 0.7 % | 4.5 – 6.0 |
| Verify | 16 G | 0.4 % | 2.2 – 2.7 |
| Runtime bitcode: parse, trim, link | 101 G | 2.6 % | 14 – 18 |
| `globaldce` of what the partition does not reach | 22 G | 0.6 % | 3.7 – 4.6 |
| O2 | 1,043 G | 27.2 % | 166 – 205 |
| Instruction selection and object writing | 1,264 G | 32.9 % | 186 – 227 |
| Other in `kaic2`, and unattributed | 4 G | 0.1 % | < 1 |
| **`kaic2`** | **3,839 G** | **100 %** | **516 – 628** |
| `cc`: runtime owner object and native shim | | | 2.7 |
| Link | | | 0.5 |
| Wrapper: the rest of `kai` | 3 G | | < 1 |

The prologue seconds of the first run are a fit over partition size; the other two runs time it directly.

**Core objects are not a cause.** This build has no separate core object: the 8 stdlib modules are partitions like the others, and take 51 G (1.3 %).

**Wall time follows the lowering thread.** Emission took 116 to 157 s of wall, and lowering kept its single thread busy for 108 to 130 s of that. The emit threads averaged about 3 busy cores of 16. They wait for partitions.

## Partitions and IR

435 partitions: 426 compiler modules, 8 stdlib modules and the root.

| Over all partitions | Function bodies | Declarations | IR instructions |
|---|---:|---:|---:|
| As lowered | 18,566 | 6,451,796 | 3,617,310 |
| After linking the runtime bitcode | 365,696 | 6,500,570 | 17,429,865 |
| After `globaldce`: what O2 receives | 45,403 | 28,019 | 4,586,479 |
| After O2: what codegen receives | 20,230 | 31,716 | 6,629,203 |
| After O2, without the runtime bitcode | 18,566 | 31,978 | 1,382,169 |

- **Size.** What O2 receives per partition: smallest 47 instructions, median 8,937, 90th percentile 19,541. The largest is the root, with 178,244. It holds 18 % of the functions and takes 70 G in the emit threads, 1.8 % of the build.
- **Duplicated runtime.** 21 % of the IR that O2 receives is runtime code: 26,837 copies of 251 functions, nearly all of it repeated. After O2, 1,664 copies of 11 helpers are left, about 1 % of the IR.
- **Duplicated user code.** No symbol is defined in two partitions, because the program is specialised once, before it is partitioned. Bodies that are identical under different names are 0.5 %.

## `--debug`

On an empty cache the unmodified 0.210.1 takes the C backend: `kai` reads the tag a debug build leaves empty as a compiler without libLLVM. User CPU seconds, one run:

| C backend, `cc -O0` | CPU seconds |
|---|---:|
| `kaic2`, front end and C emission | 52.5 |
| `cc -c`, 436 units | 100.0 |
| Link | 0.5 |
| Wrapper: splitting the stream, keys, lookups | 4.8 |
| **Total** | **157.8** |

The machine was loaded: the same `kaic2` work took 34, 46 and 53 CPU seconds in three runs, so read the shares, not the seconds.

Building the compiler this way also needs `-DKAI_LLVM_BRIDGE` in `CFLAGS` and `stage2/llvm/` beside `runtime.h`.

Native `--debug` emits one object for the whole program, on one thread. LLVM's verifier rejects that module, so these numbers come from a build that ignored the verdict:

| Native `--debug`, one partition | As it is | Codegen level `none` |
|---|---:|---:|
| Front end | 364 G | 364 G |
| Lowering, DWARF included | 34 G | 34 G |
| Verify, runtime bitcode, `globaldce` | 11 G | 11 G |
| O0 pipeline | 9 G | 9 G |
| Instruction selection and object writing | 621 G | 192 G |
| **Total** | **1,038 G** | **609 G** |

With a single partition the prologue costs 6 G instead of 971 G.

## Experiments

Each row is the default build with the change it names.

| Build | `kaic2` | Change |
|---|---:|---:|
| Default | 3,839 G | |
| Without the runtime bitcode | 1,945 G | −49 % |
| O0 pipeline, codegen level `none` | 1,716 G | −55 % |
| Both | 1,541 G | −60 % |

- **What gets inlined.** Lowering emits 746,026 calls to runtime operations. Weighting each by the size of the body it brings in, `kaix_decref`, `kaix_internal_drop` and `kaix_internal_dup` are 57 % of the volume, and `kaix_variant_fresh` 10 %.
- **What the prologue does.** Sampling puts 36 % in declaring functions, 32 % in registering evidence frames and 30 % in building the call-site index. About 45 % of the prologue is spelling the same symbol names again.
- **How libLLVM is built.** The release uses `MinSizeRel`. On 24 partitions, Homebrew's speed-optimised build of the same 22.1.8 saves 3 %.

## Causes worth fixing

Savings are shares of the default cold build, in instructions. They are not additive.

1. **Do the prologue once per build.** Done; see *The prologue, once per build*. Expected saving: up to 25 %, and most of the wall time of emission. Build the call-site index and the symbol names once and pass them to every partition. Declare functions, and register evidence frames, only for what a partition defines or calls.
2. **Inline less of the runtime.** Measured; see *Inlining less of the runtime*. A smaller inline body for the reference counts saves 5 % and suits every build. Keeping them as calls saves 39 %, but the programs run slower, so it is an option for development builds only.
3. **Ship the runtime bitcode already trimmed.** Done; see *Trimming the runtime bitcode once*. Expected saving was up to 3 %; measured 0.9 %.
4. **Use the fast instruction selector in native `--debug`.** Done; see *The code generator of `--debug`*. Expected saving: 41 % of that build. It ran the O0 pipeline but left codegen at its default level.

Not worth an issue: sharing generic code, the core objects, the link, the wrapper, and the build mode of libLLVM.

**For development builds**, the cheap path is less IR and no repeated prologue. With O0, no runtime bitcode and the prologue done once, the build would retire about 576 G, 15 % of today's (projected from the rows above). The front end would be 375 G of that, 65 %.

A direct code generator would replace all the work of the emit threads, 156 G in that build: 4 % of today's build, but 27 % of the projected one. It is worth designing only after causes 1 and 2, and against a front end that by then costs more than twice as much.

## The prologue, once per build

Measured afterwards on the same machine, with cause 1 fixed. The call-site index, the symbol names, the labels of the evidence frames and the handler table are built once and shared. A partition declares, and registers frames for, the functions it defines or names, in program order.

`kaic2` alone, `--emit=native-modular` from an empty directory, both compilers linked the same way and reading the same sources. The package is generated: 40 modules in a chain and a root, 6,360 lines.

| | Before | After | Change |
|---|---:|---:|---:|
| The compiler, instructions | 3,792 – 3,808 G | 2,800 – 2,817 G | −26 % |
| The package, instructions | 92.2 G | 88.6 G | −4 % |
| The package, declarations as lowered | 75,227 | 3,417 | −95 % |

Wall time is not as firm: other jobs kept the load average between 17 and 62 on the 16 cores, and the same build took from 138 to 697 s. Running both compilers at the same moment gives each the same contention:

| Side by side, 8 emit threads each | Before | After |
|---|---:|---:|
| The compiler, first pair | 393 s | 223 s |
| The compiler, second pair | 785 s | 697 s |
| The package, three pairs | 5.7, 10.9, 15.4 s | 5.7, 11.2, 15.6 s |

One at a time, with 12 emit threads, the compiler took 236, 255 and 439 s before and 138, 294 and 294 s after; a fourth run before, of 825 s, shared the machine with the test gates and is left out. The package shows no difference in wall time.

The objects did not change. All 435 objects of the compiler, those of the package and the 5,200 of the example programs, which include the whole native parity corpus, are byte-identical before and after. LLVM drops an unused declaration before it writes the object, and the ones that stay keep their order. `tests/native_partition_decls.sh` checks that no partition declares a function it never names.

## Inlining less of the runtime

Measured on 2026-12-24 at v0.210.2, with cause 1 fixed: same machine, Homebrew LLVM 21.1.8 for `kaic2` and the bitcode. The variants differ in the reference-count operations `kaix_decref`, `kaix_internal_drop` and `kaix_internal_dup`:

- **Before:** each operation inlined whole.
- **Fast path:** a plain count, an immortal cell and the call that frees are inline; atomic cells, a recorded count and the overflow trap are behind one call. This is what every build does now. The change is in `kai_incref` and `kai_decref`, so the other runtime operations and the C backend get it too.
- **Calls:** the three operations are calls, and the rest of the runtime is still inlined.
- **None:** no runtime body is inlined.

*Calls* and *None* run on the new runtime.

| | Before | Fast path | Calls | None |
|---|---:|---:|---:|---:|
| Cold build of the compiler, instructions | 2,233 – 2,236 G | 2,117 G (−5 %) | 1,353 G (−39 %) | 789 G (−65 %) |
| Code of the compiler built | 36.5 MB | 31.0 MB | 19.0 MB | 12.4 MB |
| That compiler on its own source, instructions | 348.9 G | 336.4 G (−3.6 %) | 384.9 G (+10 %) | 459.3 G (+32 %) |
| The same, cycles | 85.1 – 86.1 G | 83.5 – 85.2 G | 100.2 – 100.7 G | 123.9 – 124.9 G |

The build is `kaic2 --emit=native-modular` from an empty directory. The compiler it produces then emits the C of `stage2/main.kai` on one thread, three rounds with the variants side by side; the C is identical in all of them. Built with the C backend, the compiler goes from 340.0 to 327.4 G instructions (−3.7 %).

The programs of `tools/native-perf`, change against *Before*, as instructions / cycles (best of four rounds):

| Program | Fast path | Calls | None |
|---|---:|---:|---:|
| `rc_shared` | −7 % / −3 % | +34 % / +74 % | +50 % / +111 % |
| `rc_walk` | −7 % / −1 % | +43 % / +71 % | +106 % / +186 % |
| `rc_one_cell` | −21 % / **+47 %** | +28 % / +17 % | +39 % / +19 % |
| `list_fold` | −1 % / 0 % | +9 % / +28 % | +37 % / +69 % |
| `rbtree_corpus` | 0 % / 0 %¹ | +3 % / +9 % | +151 % / +55 % |
| `variant_match` | +1 % / +2 % | −2 % / −10 % | +32 % / +20 % |
| `deep_rec` | 0 % / −1 % | 0 % / +2 % | +168 % / +166 % |
| `vec_*`, four programs | −1 to +1 % / −1 to +3 % | −1 to +3 % / −1 to +3 % | +164 to +294 % / +61 to +167 % |
| `arith_*`, two programs | 0 % / 0 % | 0 % / +1 % | 0 % / +1 % |

¹ The cycles are the median of 15 alternating rounds, 3.09 G against 3.08 G: that program varies by 20 % between runs.

**`rc_one_cell` is the exception.** Every count in it is on the same cell, so each one waits for the store of the one before. Both versions make about nine updates per round, and the shorter code takes more cycles for each. *Calls* and *None*, which do more work, are also faster there than *Fast path*. The likely cause is the delay of reading back a store that has just been issued; no hardware counter was read to confirm it. With distinct cells (`rc_shared`) it does not appear.

Two other shapes of the fast path were measured and dropped. Sending the free through the slow call as well saves one more point of the build and costs `list_fold` 2 % more instructions. Marking the atomic and immortal branch as unlikely makes `rc_walk` 5 % slower in cycles.

**For development builds**, *Calls* is the candidate: 39 % fewer instructions to build, for a compiler that takes 17 % more cycles and loops of reference counts that take 70 % more. Whether development builds get a different default is not decided.

## The code generator of `--debug`

Measured afterwards on the same machine, with cause 4 fixed: `--debug` runs the code generator at level `none`, to match its O0 pipeline. `kaic2` alone, `kai build --backend=native --debug` from an empty cache, two builds of each, with LLVM 21.

| Program | Before | After | Change |
|---|---:|---:|---:|
| The `kai` CLI (`tools/kai/main.kai`, 11,113 lines with its modules) | 59.3 G | 38.1 G | −36 % |
| `demos/poker/main.kai` | 6.7 G | 4.4 G | −34 % |

The `--debug` binary of the second grows from 714,800 to 797,456 bytes. Its default and `--release` binaries are byte-identical before and after.

At this level the branch from a function's prologue into its body is a real instruction. A self-recursive function is a loop, and a line on that branch would hold its breakpoint outside the loop, so the prologue of a loop carries no line.

## Trimming the runtime bitcode once

Every partition used to parse `runtime_inline.bc`, replace the large exported bodies with declarations, and link it. The trim is now done once, when the file is built: `tools/runtime-bc-trim.c` writes the trimmed bitcode, and `tools/gen-runtime-bc.sh` ships that file for the native and the WebAssembly inline twins. A partition parses and links it as it is. The whole-program `runtime_llvm.bc` is not trimmed, as before.

Measured at this commit on the same machine as above, Homebrew LLVM 23.1.8: `kaic2 --emit=native-modular` of the compiler from empty cache and object directories, one process, instructions from `time -l`. These totals are not comparable with the tables above, which were taken another way.

| | Before | After | Change |
|---|---:|---:|---:|
| `kaic2`, instructions | 969.7 G | 960.7 G | −0.9 % |
| `runtime_inline.bc`, bytes | 464,336 | 393,728 | −15 % |

The 445 objects are byte-identical: the two builds produce the same set of object contents, compared by SHA-256.

The trim turns 23 of the 809 function definitions into declarations, which is why the parse saves little.

## Bugs found on the way

**Native `--debug` rejects a program that tail-calls a closure parameter.** The stub that calls the `__bounce` body carries no debug location, and the module fails verification: `inlinable function call in a function with debug info must have a !dbg location`. This program builds at the default level and fails with `kai build --backend=native --debug`:

```kaikai
fn each(xs: [Int], f: (Int) -> Int, k: (Int) -> Int) : Int = match xs {
  [] -> k(0)
  [x, ...rest] -> {
    let y = f(x)
    if y > 2 { f(y) } else { each(rest, f, k) }
  }
}

fn twice(f: (Int) -> Int, n: Int) : Int = if n > 3 { f(n) } else { each([n, n + 1], f, f) }

fn main() : Unit / Console = print("#{twice(x => twice(y => y + 1, x + 1), 1)}")
```

## Commands

```sh
make llvm-prebuilt
git apply clock.patch                 # the patch below
LLVM_CONFIG=$PWD/stage0/third_party/llvm/build/bin/llvm-config \
  LIBRARY_PATH=/opt/homebrew/lib KAIC_BOOT_MODULAR=1 make KAI_LLVM=1 kaic2

# A copy of the installed release with only kaic2 replaced.
cp -RL ~/.kaikai /tmp/pfx && cp stage2/kaic2 /tmp/pfx/libexec/kaikai/kaic2

cd stage2
XDG_CACHE_HOME=$(mktemp -d) KAI_EMIT_CLOCK=insn /tmp/pfx/bin/kai build main.kai -o /tmp/out 2>/tmp/log
XDG_CACHE_HOME=$(mktemp -d) KAI_EMIT_CLOCK=1    /tmp/pfx/bin/kai build main.kai -o /tmp/out 2>/tmp/log.ns

# Sum of each phase over the partitions.
awk '/^emit-part/ { for (i = 3; i <= NF; i++) { split($i, f, "="); if (f[2] !~ "/") s[f[1]] += f[2] } }
     END { for (k in s) printf "%-7s %.2f\n", k, s[k] / 1e9 }' /tmp/log
```

`emit-main` lines give the lowering thread: `begin` to the first `body` is the prologue, `body` to `end` the function bodies, and `end` to the next `begin` the keys. Sizes are `bodies/declarations/instructions` as lowered (`own`), linked (`merged`), after `globaldce` (`in`) and after O2 (`out`).

The variants:

- **Per-process totals:** `kaic2` and `cc` (through `CC`) replaced by a program that runs the real one under `/usr/bin/time -l`.
- **Without the runtime bitcode:** `runtime_inline.bc` removed from the copy. Every object is emitted, then the link of the compiler fails, so only `kaic2` is counted.
- **O0:** `KAI_NATIVE_OPT=0` set by the program that replaces `kaic2`, since the wrapper overwrites it, and `KAI_NATIVE_CGLEVEL=0`.
- **Native `--debug`:** `--backend=native --debug` with `KAI_EMIT_NOVERIFY=1`.
- **Duplicates:** `KAI_EMIT_DUMP=<dir>` writes each partition as lowered, after `globaldce` and after O2.

<details>
<summary><code>clock.patch</code></summary>

```diff
diff --git a/stage2/llvm/llvm_ctx.h b/stage2/llvm/llvm_ctx.h
index 16e00018d..f48be60c2 100644
--- a/stage2/llvm/llvm_ctx.h
+++ b/stage2/llvm/llvm_ctx.h
@@ -14,2 +14,37 @@
 
+/* scratch: phase clock */
+#include <time.h>
+#ifdef __APPLE__
+extern int thread_selfcounts(int type, void *buf, size_t nbytes);
+#endif
+/* KAI_EMIT_CLOCK=insn: thread readings count retired instructions instead of ns */
+static int64_t kai_ck_now(clockid_t c) { struct timespec t;
+#ifdef __APPLE__
+    const char *e = getenv("KAI_EMIT_CLOCK");
+    if (c == CLOCK_THREAD_CPUTIME_ID && e && e[0] == 'i') { uint64_t v[2] = { 0, 0 }; thread_selfcounts(1, v, sizeof v); return (int64_t) v[0]; }
+#endif
+ clock_gettime(c, &t); return (int64_t) t.tv_sec * 1000000000 + t.tv_nsec; }
+static int kai_ck_on(void) { const char *e = getenv("KAI_EMIT_CLOCK"); return e && e[0]; }
+static void kai_ck_main(const char *what, const char *mod) {
+    if (kai_ck_on()) fprintf(stderr, "emit-main %s %s thread=%lld process=%lld wall=%lld\n", what, mod,
+        (long long) kai_ck_now(CLOCK_THREAD_CPUTIME_ID), (long long) kai_ck_now(CLOCK_PROCESS_CPUTIME_ID), (long long) kai_ck_now(CLOCK_MONOTONIC));
+}
+static void kai_ck_lap(int64_t *last, int64_t *slot) { int64_t n = kai_ck_now(CLOCK_THREAD_CPUTIME_ID); *slot += n - *last; *last = n; }
+static __thread int64_t kai_ck_parse, kai_ck_trim, kai_ck_link, kai_ck_relink;
+static void kai_ck_size(LLVMModuleRef m, long *defs, long *decls, long *insns) {
+    *defs = *decls = *insns = 0;
+    for (LLVMValueRef f = LLVMGetFirstFunction(m); f; f = LLVMGetNextFunction(f)) {
+        if (LLVMIsDeclaration(f)) { ++*decls; continue; }
+        ++*defs;
+        for (LLVMBasicBlockRef b = LLVMGetFirstBasicBlock(f); b; b = LLVMGetNextBasicBlock(b))
+            for (LLVMValueRef i = LLVMGetFirstInstruction(b); i; i = LLVMGetNextInstruction(i)) ++*insns;
+    }
+}
+static void kai_ck_dump(LLVMModuleRef m, const char *stage) {
+    const char *d = getenv("KAI_EMIT_DUMP"); if (!d || !d[0]) return;
+    size_t n; char p[4096]; char *e = NULL;
+    snprintf(p, sizeof p, "%s/%s.%s.ll", d, LLVMGetModuleIdentifier(m, &n), stage);
+    LLVMPrintModuleToFile(m, p, &e);
+}
+
 /* The native backend keeps one context + builder per compilation unit.
@@ -67,2 +102,3 @@ static LLVMContextRef kai_llvm_spare_claim(void) {
 static void *kai_llvm_module_new(KaiValue *name) {
+    kai_ck_main("begin", name->as.s.bytes);
     kai_llvm_ctx = kai_spare_state == 1 ? kai_llvm_spare_claim() : LLVMContextCreate();
@@ -260,2 +296,3 @@ static KaiValue *kai_native_ctx_fail(void *c) { ((KaiNativeCtx *) c)->ok = 0; re
 static KaiValue *kai_native_ctx_begin_fn(void *cv, void *fnval) {
+    { static void *seen; KaiNativeCtx *k = (KaiNativeCtx *) cv; size_t mn; if (seen != k->m) { seen = k->m; kai_ck_main("body", LLVMGetModuleIdentifier((LLVMModuleRef) k->m, &mn)); } }
     KaiNativeCtx *c = (KaiNativeCtx *) cv;
diff --git a/stage2/llvm/llvm_emit.h b/stage2/llvm/llvm_emit.h
index 7dae03500..f9ecfe262 100644
--- a/stage2/llvm/llvm_emit.h
+++ b/stage2/llvm/llvm_emit.h
@@ -226,2 +226,3 @@ static int64_t kai_llvm_link_runtime_bc_modular(void *m) {
     LLVMContextRef ctx = LLVMGetModuleContext(mod);
+    int64_t ck = kai_ck_now(CLOCK_THREAD_CPUTIME_ID);
     LLVMModuleRef src = NULL;
@@ -250,3 +251,6 @@ static int64_t kai_llvm_link_runtime_bc_modular(void *m) {
         }
-        if (kai_llvm_trim_runtime_bc(src)) {
+        kai_ck_lap(&ck, &kai_ck_parse);
+        int trim_bad = kai_llvm_trim_runtime_bc(src);
+        kai_ck_lap(&ck, &kai_ck_trim);
+        if (trim_bad) {
             kai_eprintf("kai: native runtime inline bitcode trim left a block in use (%s)\n", bc_path);
@@ -269,2 +273,3 @@ static int64_t kai_llvm_link_runtime_bc_modular(void *m) {
 
+    kai_ck_lap(&ck, &kai_ck_link);
     /* A merged runtime body the owner exports (external in the bitcode) becomes
@@ -290,2 +295,3 @@ static int64_t kai_llvm_link_runtime_bc_modular(void *m) {
     free(pre);
+    kai_ck_lap(&ck, &kai_ck_relink);
     return 0;
@@ -295,2 +301,3 @@ static int64_t kai_llvm_link_runtime_bc_modular(void *m) {
 static void *kai_spare_parse(void *arg) {
+    int64_t t0 = kai_ck_now(CLOCK_THREAD_CPUTIME_ID);
     char *bc_path = (char *) arg;
@@ -307,2 +314,3 @@ static void *kai_spare_parse(void *arg) {
     free(bc_path);
+    if (kai_ck_on()) fprintf(stderr, "emit-spare ns=%lld\n", (long long) (kai_ck_now(CLOCK_THREAD_CPUTIME_ID) - t0));
     return NULL;
@@ -493,2 +501,8 @@ static int64_t kai_llvm_emit_object_impl(void *m, const char *out, int link_runt
     char *err = NULL;
+    int64_t verify = 0, setup = 0, merge = 0, stamp = 0, prune = 0, opt = 0, cgen = 0, seal = 0;
+    long d0 = 0, e0 = 0, i0 = 0, d1 = 0, e1 = 0, i1 = 0, d2 = 0, e2 = 0, i2 = 0, d3 = 0, e3 = 0, i3 = 0;
+    int ckon = kai_ck_on();
+    kai_ck_parse = kai_ck_trim = kai_ck_link = kai_ck_relink = 0;
+    if (ckon) { kai_ck_size((LLVMModuleRef) m, &d0, &e0, &i0); kai_ck_dump((LLVMModuleRef) m, "0own"); }
+    int64_t ck = kai_ck_now(CLOCK_THREAD_CPUTIME_ID);
 
@@ -506,3 +520,3 @@ static int64_t kai_llvm_emit_object_impl(void *m, const char *out, int link_runt
 
-    if (LLVMVerifyModule((LLVMModuleRef) m, LLVMReturnStatusAction, &err)) {
+    if (LLVMVerifyModule((LLVMModuleRef) m, LLVMReturnStatusAction, &err) && !getenv("KAI_EMIT_NOVERIFY")) {
         kai_eprintf("kai: native module verify failed: %s\n", err ? err : "?");
@@ -513,2 +527,3 @@ static int64_t kai_llvm_emit_object_impl(void *m, const char *out, int link_runt
 
+    kai_ck_lap(&ck, &verify);
     if (kai_llvm_init_targets()) return 1;
@@ -539,2 +554,3 @@ static int64_t kai_llvm_emit_object_impl(void *m, const char *out, int link_runt
      * merge (the runtime is one owner TU linked by cc). */
+    kai_ck_lap(&ck, &setup);
     int merge_rc = 0;
@@ -542,2 +558,5 @@ static int64_t kai_llvm_emit_object_impl(void *m, const char *out, int link_runt
     else if (link_runtime == 2) merge_rc = kai_llvm_link_runtime_bc_modular(m);
+    kai_ck_lap(&ck, &merge);
+    if (ckon) kai_ck_size((LLVMModuleRef) m, &d1, &e1, &i1);
+    ck = kai_ck_now(CLOCK_THREAD_CPUTIME_ID);
     if (merge_rc) {
@@ -554,2 +573,12 @@ static int64_t kai_llvm_emit_object_impl(void *m, const char *out, int link_runt
 
+    kai_ck_lap(&ck, &stamp);
+    if (ckon && link_runtime) {
+        LLVMPassBuilderOptionsRef po = LLVMCreatePassBuilderOptions();
+        LLVMErrorRef pe = LLVMRunPasses((LLVMModuleRef) m, "globaldce", tm, po);
+        if (pe) return 1;
+        LLVMDisposePassBuilderOptions(po);
+        kai_ck_lap(&ck, &prune);
+        kai_ck_size((LLVMModuleRef) m, &d2, &e2, &i2); kai_ck_dump((LLVMModuleRef) m, "1in");
+        ck = kai_ck_now(CLOCK_THREAD_CPUTIME_ID);
+    }
     /* L4 (issue #498): optimise the module in-process before codegen.
@@ -564,2 +593,5 @@ static int64_t kai_llvm_emit_object_impl(void *m, const char *out, int link_runt
 
+    kai_ck_lap(&ck, &opt);
+    if (ckon) { kai_ck_size((LLVMModuleRef) m, &d3, &e3, &i3); kai_ck_dump((LLVMModuleRef) m, "2out"); }
+    ck = kai_ck_now(CLOCK_THREAD_CPUTIME_ID);
     /* ELF garbage-collects at section granularity, and the C API has no
@@ -602,2 +634,3 @@ static int64_t kai_llvm_emit_object_impl(void *m, const char *out, int link_runt
         } else {
+            kai_ck_lap(&ck, &cgen);
             if (link_runtime == 2) kai_obj_seal(tmp_out, out);
@@ -613,2 +646,10 @@ static int64_t kai_llvm_emit_object_impl(void *m, const char *out, int link_runt
     LLVMDisposeMessage(triple);
+    kai_ck_lap(&ck, &seal);
+    if (ckon) {
+        size_t mn;
+        fprintf(stderr, "emit-part %s verify=%lld setup=%lld merge=%lld parse=%lld trim=%lld link=%lld relink=%lld stamp=%lld prune=%lld opt=%lld cgen=%lld seal=%lld"
+            " own=%ld/%ld/%ld merged=%ld/%ld/%ld in=%ld/%ld/%ld out=%ld/%ld/%ld\n", LLVMGetModuleIdentifier((LLVMModuleRef) m, &mn),
+            (long long) verify, (long long) setup, (long long) merge, (long long) kai_ck_parse, (long long) kai_ck_trim, (long long) kai_ck_link, (long long) kai_ck_relink,
+            (long long) stamp, (long long) prune, (long long) opt, (long long) cgen, (long long) seal, d0, e0, i0, d1, e1, i1, d2, e2, i2, d3, e3, i3);
+    }
     return rc;
@@ -688,2 +729,3 @@ static void *kai_emit_worker(void *arg) {
 static void kai_emit_pool_drain(int code) {
+    kai_ck_main("drain", "-");
     if (!kai_emit_started) return;
@@ -777,2 +819,3 @@ static int64_t kai_llvm_emit_object(void *m, KaiValue *path) {
 static int64_t kai_llvm_emit_object_raw(void *m, KaiValue *path) {
+    { size_t mn; kai_ck_main("end", LLVMGetModuleIdentifier((LLVMModuleRef) m, &mn)); }
     int64_t rc = kai_emit_pool_on() ? kai_emit_pool_submit((LLVMModuleRef) m, path->as.s.bytes)
```

</details>
