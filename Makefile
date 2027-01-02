.PHONY: test-asan-switch-gate fast-gates kaic2-gates kaic2-gates-symid kaic2-gates-demos kaic2-gates-rest kaic2-gates-subject test-compiler-lint-ratchet test-symid-names-static test-symid-names-compiled bench-mn-throughput all kaic0 kaic1 kaic2 kaic2-fast kaic2-fast-verify kaic-boot-verify kaic-boot-verify-one kaic-boot-verify-cross test test-stage0 test-stage1 test-stage2 test-demos test-multi-module test-import-stdlib test-import-prelude-dedup test-import-qualified-record test-fmt test-fmt-package test-fmt-paths test-migrate-paths test-fmt-width test-fmt-ledger test-fmt-selfhost test-fmt-help-scope test-fmt-property test-fmt-tree test-namespace-matrix test-namespace-matrix-status test-km-ledger test-namespace-classes test-corrective-ratchet test-km-new-files test-migrate test-bench test-check test-typecheck test-check-parity test-library-mode test-lsp test-diagnostics-collected test-native-diag-path test-watch-survives-error test-negative test-stage1-rejections test-stage1-imports test-stage1-homonyms test-stage1-shadow-capture test-stage2-graph test-symtab test-resolve-sym test-symid-survives test-symid-pipeline test-decl-symid-survives test-field-types test-respelling-confined test-rboxed-prim-scope test-kai-namespace test-native-namespace test-module-name-ident test-private-type-shadow-audit test-runtime-global-audit test-wiring-audit test-perceus-position-audit test-perceus-read-audit test-tls-hoist-gate test-stdlib-modules test-independence-oracle test-packages test-editions test-binserialize-budget demos-verify demos-no-regression selfhost test-arena test-heap-limit test-modular-selfhost test-perceus-1131-modular-escape test-mn-tsan test-mn-determinism test-mn-corpus test-mn-reactor-bench test-mn-idle-cpu test-upgrade-resolver test-release-platforms test-kaic-boot test-native-probe test-cli-flags test-kai-cli test-kai-cli-rebuilds test-eval-order-gcc test-musttail-gcc clean tier0 test-header-deps test-bin-kai-prereq test-llvm-force-guard test-parity-preserve-native tier1 tier1-shard-1 tier1-shard-2 tier1-shard-3 tier1-shard-4 tier1-shard-5 tier1-shard-6 tier1-shard-7 tier1-shard-8 tier1-shard-9 tier1-shard-10 tier1-shard-11 test-light-partition test-core-cache-tid test-doc tier1-asan tier1-asan-a tier1-asan-b tier1-asan-c tier1-backend-parity daily daily-tail tier1-unsharded coverage-probe stress-fixtures test-posix-shell rc-leak-gate test-partition-linearity test-binserialize-linearity test-rc-budget bin/kai test-walker-catchall-audit test-diag-channel-audit test-errno-audit test-record-layout test-core-full test-stdlib-naming test-ci-toolchain

# A bare kaic2 with no `--edition` runs the OLDEST edition (tongariki),
# so a recipe driving the binary directly would test the previous
# surface while `bin/kai` tests the current one. $(KAIC2) is the binary
# already carrying the flag.
KAI_EDITION  := $(shell cat EDITION)
EDITION_FLAG := --edition $(KAI_EDITION)
KAIC2        := ./stage2/kaic2 $(EDITION_FLAG)

# Tests keep their caches in scratch directories: a background trim outlives its
# build and would write there while the directory is removed.
export KAI_CACHE_TRIM := 0

# The gates measure and check optimised programs, not the debug default.
export KAI_PROFILE ?= optimized
# Debug builds skip the LLVM module verifier; the suites keep it.
export KAI_NATIVE_VERIFY ?= 1

all: kaic1 kaic2 bin/kai

kaic0:
	$(MAKE) -C stage0 kaic0

kaic1: kaic0
	$(MAKE) -C stage1 kaic1

# The kai binary is built with kaic2 so no gate pays for it inside its own timeout.
# Only the kaic1 boot needs the stage0 -> stage1 chain (see KAIC_BOOT in stage2/Makefile).
kaic2: $(if $(filter kaic1,$(KAIC_BOOT)),kaic1)
	$(MAKE) -C stage2 kaic2
	$(MAKE) -s -C tools/kai kai

# Dev fast rebuild — an EXISTING kaic2 recompiles itself modularly
# (no kaic1, no bundle). Deliberately not wired into the bootstrap
# chain: `make kaic2` stays the trust path. See docs/build-system.md.
kaic2-fast:
	$(MAKE) -C stage2 kaic2-fast

kaic2-fast-verify:
	$(MAKE) -C stage2 kaic2-fast-verify

# A release-booted and a seed-booted kaic2 emit the same C. See docs/build-system.md.
kaic-boot-verify:
	$(MAKE) -C stage2 kaic-boot-verify

kaic-boot-verify-one:
	$(MAKE) -C stage2 kaic-boot-verify-one BOOT=$(BOOT)

kaic-boot-verify-cross:
	$(MAKE) -C stage2 kaic-boot-verify-cross

# The kai binary; tools/kai/Makefile decides staleness.
bin/kai:
	$(MAKE) -s -C tools/kai kai

test: test-stage0 test-stage1 test-stage2 test-demos test-multi-module test-import-stdlib test-import-prelude-dedup test-import-qualified-record

test-stage0:
	$(MAKE) -C stage0 test

test-stage1:
	$(MAKE) -C stage1 test

test-stage2:
	$(MAKE) -C stage2 test

# Build + run + test every phase 4 demo via bin/kai.
test-demos: kaic2
	@set -e; \
	for f in examples/phase4/*.kai; do \
	  name=$$(basename $$f .kai); \
	  ./bin/kai run  $$f > /tmp/kaikai-$$name.out; \
	  ./bin/kai test $$f > /tmp/kaikai-$$name-t.out 2>&1 \
	    || { echo "demo FAIL $$name (kai test)"; cat /tmp/kaikai-$$name-t.out; exit 1; }; \
	  echo "demo OK $$name"; \
	done

# `bin/kai run` auto-discovers sibling modules and nested directories under the
# entry file.
#
# Two invocation modes per fixture:
#   abs: from a foreign cwd (`/`) with an absolute source path, so
#        `--path "$(dirname "$src")"` is absolute.
#   rel: cd into the fixture dir and run `kai run main.kai`, where `dirname`
#        returns `.` and `bin/kai` must absolutize it.
test-multi-module: kaic2
	@set -e; \
	root=$$(pwd); \
	kai="$$root/bin/kai"; \
	for case in multi-module multi-module/issue-237 multi-module/issue-897-shadow multi-module/issue-898-qualified-generic multi-module/issue-962-root-fns-isolation multi-module/pipe_custom_type multi-module/pipe_two_types_same_pkg multi-module/bound_impl_other_module multi-module/orphan_protocol_arg_local; do \
	  src_dir="$$root/examples/$$case"; \
	  exp="$$src_dir/main.out.expected"; \
	  out_abs=$$(mktemp); \
	  (cd / && "$$kai" run "$$src_dir/main.kai") > "$$out_abs" \
	    || { echo "$$case FAIL (abs kai run)"; rm -f "$$out_abs"; exit 1; }; \
	  diff -q "$$exp" "$$out_abs" > /dev/null \
	    || { echo "$$case DIFF (abs)"; diff "$$exp" "$$out_abs"; rm -f "$$out_abs"; exit 1; }; \
	  rm -f "$$out_abs"; \
	  out_rel=$$(mktemp); \
	  (cd "$$src_dir" && "$$kai" run main.kai) > "$$out_rel" \
	    || { echo "$$case FAIL (rel kai run)"; rm -f "$$out_rel"; exit 1; }; \
	  diff -q "$$exp" "$$out_rel" > /dev/null \
	    || { echo "$$case DIFF (rel)"; diff "$$exp" "$$out_rel"; rm -f "$$out_rel"; exit 1; }; \
	  rm -f "$$out_rel"; \
	  echo "$$case OK (abs+rel)"; \
	done

# `kai run` must pass the resolved stdlib root as `--path`, not `$$ROOT/stdlib`,
# which does not exist in an installed layout; `import loop` (any non-prelude
# stdlib import) breaks otherwise. Driven through `bin/kai run`, not kaic2, so
# kai's argv is exercised.
test-import-stdlib: kaic2
	@set -e; \
	root=$$(pwd); \
	kai="$$root/bin/kai"; \
	src="$$root/examples/imports/import_loop_basic.kai"; \
	exp="$$root/examples/imports/import_loop_basic.out.expected"; \
	out=$$(mktemp); \
	"$$kai" run "$$src" > "$$out" \
	  || { echo "import_loop_basic FAIL (kai run)"; rm -f "$$out"; exit 1; }; \
	diff -q "$$exp" "$$out" > /dev/null \
	  || { echo "import_loop_basic DIFF"; diff "$$exp" "$$out"; rm -f "$$out"; exit 1; }; \
	rm -f "$$out"; \
	echo "import_loop_basic OK"

# Importing a prelude-loaded module (`encoding.json`, `core.list`) must be a
# no-op instead of producing duplicate `kai_<mod>__*` symbols in the C output.
# Driven through `bin/kai run` so the prelude wiring + the resolver dedup both
# participate.
test-import-prelude-dedup: kaic2
	@set -e; \
	root=$$(pwd); \
	kai="$$root/bin/kai"; \
	for case in double_import_prelude_json double_import_prelude_list; do \
	  src="$$root/examples/imports/$$case.kai"; \
	  exp="$$root/examples/imports/$$case.out.expected"; \
	  out=$$(mktemp); \
	  "$$kai" run "$$src" > "$$out" \
	    || { echo "$$case FAIL (kai run)"; rm -f "$$out"; exit 1; }; \
	  diff -q "$$exp" "$$out" > /dev/null \
	    || { echo "$$case DIFF"; diff "$$exp" "$$out"; rm -f "$$out"; exit 1; }; \
	  rm -f "$$out"; \
	  echo "$$case OK"; \
	done

# Qualified record literal `mod.Type { ... }` parses + resolves end-to-end. Each
# case lives in its own directory (main + 1..2 sibling modules) so the resolver
# walks the multi-file discovery path.
test-import-qualified-record: kaic2
	@set -e; \
	root=$$(pwd); \
	kai="$$root/bin/kai"; \
	for case in qualified_record_basic qualified_record_ambiguous qualified_record_with_spread; do \
	  src_dir="$$root/examples/imports/$$case"; \
	  exp="$$src_dir/main.out.expected"; \
	  out=$$(mktemp); \
	  "$$kai" run "$$src_dir/main.kai" > "$$out" \
	    || { echo "$$case FAIL (kai run)"; rm -f "$$out"; exit 1; }; \
	  diff -q "$$exp" "$$out" > /dev/null \
	    || { echo "$$case DIFF"; diff "$$exp" "$$out"; rm -f "$$out"; exit 1; }; \
	  rm -f "$$out"; \
	  echo "$$case OK"; \
	done

# Core demo gate. Delegates to stage2's `test-demos-core` which builds
# each demo under examples/portfolio/ and examples/usd_to_eur/ with the
# C backend, redirects stdin from the `.in` fixture when present, and
# diffs against `.out.expected`.
demos-verify: kaic2
	$(MAKE) -C stage2 test-demos-core

# Demo probe gate. Runs the full demo probe set under demos/ and fails when the
# OK + PASS count drops below the baseline pinned in `demos/baseline.txt`,
# covering what the Core demo gate (`demos-verify`) does not exercise.
demos-no-regression: kaic2
	$(MAKE) -C demos no-regression

# Perceus RC leak ledger: every examples/perceus fixture's allocation count
# pinned in tools/baselines/rc-leak/. The corpus's other harnesses diff
# stdout, which a leak survives untouched.
rc-leak-gate: kaic2
	$(MAKE) -C stage2 rc-leak-gate

test-rc-budget: kaic2
	tools/rc-budget-gate.sh

# The home-module partition must stay O(decls). A per-decl append that
# copies its bucket spine is quadratic in decls-per-module: invisible on
# the compiler's own sources and dominant on one large generated file.
test-partition-linearity: kaic2
	@./tools/partition-linearity-gate.sh

# Checking derives must cost O(types): a check of one file pays for every
# module it reaches.
test-derive-linearity: kaic2
	@./tools/derive-linearity-gate.sh

.PHONY: test-derive-linearity

# In a package of 700 modules and 400 test files, one file costs what it
# reaches and `--only` a small part of a whole run.
test-pkg-cost: kaic2
	@python3 -I tools/pkg-test-cost.py .

.PHONY: test-pkg-cost

# After an edit the incremental cache never costs time, on packages of three sizes.
# The builds are native, so it needs a kaic2 with libLLVM.
test-edit-cost: kaic2
	@python3 -I tools/edit-cost.py --sizes small,medium,large --fail-above 3 .

.PHONY: test-edit-cost

# A derived BinSerialize encode must grow linearly with the payload.
test-binserialize-linearity: kaic2
	@./tools/binserialize-linearity-gate.sh

# Self-hosting: per-compiler determinism for stage 1 and stage 2.
# Each stage compiles its own source twice; output must match
# byte-for-byte. Stage 1 and stage 2 are NOT required to agree on
# emission shape — see
# docs/decisions/bootstrap-relax-byte-identical-2026-05-22.md.
selfhost:
	$(MAKE) -C stage1 selfhost
	$(MAKE) -C stage2 selfhost

clean:
	$(MAKE) -C stage0 clean
	$(MAKE) -C stage1 clean
	$(MAKE) -C stage2 clean
	$(MAKE) -C tools/kai clean

# ---- testing tiers (see docs/testing-tiers.md) ----------------------

# Tier 0: pre-commit gate. ~30-60s. Every agent / human runs this
# before every commit. If it fails, no commit happens.
tier0: selfhost tier0-gates
	@echo "tier0 OK — selfhost deterministic (kaic2b.c == kaic2c.c), emitted kai_* confined to the runtime namespace on both backends, a non-identifier basename still mints valid C symbols, demos baseline holds, arena gate passes, heap ceiling contains, evidence-frame gate holds, runtime globals classified, no thread-local escapes into an inlinable hot-bitcode function, timeout shim honours its exit-code contract, P2 status distinguishes its three states, header prerequisites declared, forced KAI_LLVM=1 without llvm-config stops loud, the parity gate cannot silently downgrade a native tree, kaic1 rejects its negative fixtures, kaic1 resolves imports across a multi-module package, two modules declaring one function name mint two C symbols, unbox, perceus and KPerform read the resolved ids, every stage2 module is reachable from main.kai, RC-string prims keep their shared-let binders in Perceus scope, #!/bin/sh scripts parse under dash, the native self-host gate consumes the published kaic2 instead of rebuilding it, the compiler allocates within its ceiling compiling a fixed program, the whole core types and emits, a KAI_LLVM=1 kaic2 that cannot emit native is not left installed, every target that runs bin/kai depends on what builds it, no new hand-rolled ExprKind or Decl walker closed by a catch-all, every builtin has its C and native thunk at its arity"

# tier0 minus the selfhost. The selfhost is two whole compiler generations
# and dominates tier0's wall clock; the remaining gates are seconds. CI runs
# the two as separate jobs so a broken gate reports in a couple of minutes
# instead of waiting behind the selfhost, and the two run concurrently
# rather than in series. Locally `tier0` stays the single pre-commit gate.
# Gates that read only sources and scripts: no compiler is built or run, so
# CI reports them from a job that does not wait for the build.
FAST_GATES := test-arena test-asan-switch-gate test-runtime-global-audit test-wiring-audit test-perceus-position-audit test-perceus-read-audit test-timeout-shim test-demos-deadline test-p2-status test-header-deps test-llvm-force-guard test-parity-preserve-native test-namespace-matrix test-namespace-classes test-corrective-ratchet test-km-new-files test-posix-shell test-selfhost-gate-no-rebuild test-stage2-graph test-symid-survives test-decl-symid-survives test-symid-names-static test-respelling-confined test-light-partition test-native-probe test-bin-kai-prereq test-walker-catchall-audit test-diag-channel-audit test-errno-audit test-record-layout test-canonical-aliases test-release-platforms test-kaic-boot test-prebuilt-kaic2 test-runtime-decls test-ci-toolchain test-gates-fire test-lost-status test-mutate-known-equivalent

# The tier0 gates that need a built kaic2, cheapest first so a break reports
# before the slow demos and cache gates.
KAIC2_GATES_SYMID := test-symid-pipeline test-selfhost-warnings
KAIC2_GATES_DEMOS := demos-no-regression test-demos-behaviour
KAIC2_GATES_REST := test-fmt-tree test-compiler-lint-ratchet test-symid-names-compiled test-builtin-table test-kai-builtins test-symtab test-resolve-sym test-stage1-rejections test-stage1-imports test-stage1-homonyms test-stage1-shadow-capture test-frozen-stages test-kai-namespace test-native-namespace test-module-name-ident test-rboxed-prim-scope test-evidence-frame test-tls-hoist-gate test-stdlib-naming test-core-full test-core-cache-tid
KAIC2_GATES_SUBJECT := test-compile-alloc test-nest-alloc test-block-reuse test-heap-limit test-rc-budget
KAIC2_GATES := $(KAIC2_GATES_REST) $(KAIC2_GATES_SUBJECT) $(KAIC2_GATES_SYMID) $(KAIC2_GATES_DEMOS)

# stage2/runtime/runtime_llvm_decls.h is generated from stage0/runtime_llvm.c;
# a user's build never runs the generator, so the committed header must match.
test-runtime-decls:
	@python3 tools/gen-runtime-decls.py --check

.PHONY: test-gates-fire test-lost-status test-mutate-known-equivalent test-demos-behaviour

# The gates themselves: each case shows one the defect it exists to catch,
# and it must fail. Hermetic, no compiler.
test-gates-fire:
	@python3 tests/gates_fire.py

# Under `set -e`, a status read on the line after the command is never read.
test-lost-status:
	@python3 tools/audit-lost-status.py

# `kai mutate` matches a suppression by line; one whose line moved hides
# whatever mutant took its place.
test-mutate-known-equivalent:
	@sh tests/mutate_known_equivalent.sh

# The `test` blocks of the demos, and how the ones that read a file fail.
test-demos-behaviour: kaic2
	@sh tests/demos_behaviour.sh

test-ci-toolchain:
	@./tests/ci_install_toolchain.sh

fast-gates: $(FAST_GATES)
	@echo "fast-gates OK — every tier0 gate that needs no compiler"

kaic2-gates: $(KAIC2_GATES)
	@echo "kaic2-gates OK — every tier0 gate that needs a built kaic2, except the selfhost"

# The same gates in four groups, which CI spreads over its runners; the
# subject group measures the compiler itself and runs on the two-hop build.
kaic2-gates-symid: $(KAIC2_GATES_SYMID)
kaic2-gates-demos: $(KAIC2_GATES_DEMOS)
kaic2-gates-rest: $(KAIC2_GATES_REST)
kaic2-gates-subject: $(KAIC2_GATES_SUBJECT)

tier0-gates: fast-gates kaic2-gates
	@echo "tier0-gates OK — every tier0 gate except the selfhost"

# A ceiling on the cells the compiler allocates compiling a fixed
# generated program: the shape it guards is a pass accumulating into a
# list inside a walk over the program, which emits correct C and only
# costs more doing it. SKIPs without a built kaic2.
test-compile-alloc:
	@./tools/compile-alloc-gate.sh

# Ceilings on the cells the typer allocates checking list literals and
# lambdas nested as deep as the parser allows: re-applying the substitution
# to a whole type at each level makes them superlinear in the depth.
test-nest-alloc:
	@./tools/nest-alloc-gate.sh

# Freeing a variant structure larger than any pool cap and building it again
# must reuse the freed blocks: slab memory never goes back to libc, so a
# block the free list drops is stranded for the rest of the run.
test-block-reuse:
	@./tools/block-reuse-gate.sh

# A build compiles only the core functions the program reaches; this
# keeps the rest typed and emitted on every commit.
test-core-full:
	@./tools/core-full-gate.sh

# The native half of the namespace gate lives in stage2 (it needs $(TARGET));
# SKIPs without libLLVM, so a C-only tier0 run stays green.
test-native-namespace:
	@$(MAKE) -C stage2 test-native-namespace

# kaic1 must reject every `examples/negative/stage1_rejections/*.kai`
# with the diagnostic its `.kaic1.err.expected` pins. Bootstrap-only
# (kaic1, no kaic2), ~0.1s.
test-stage1-rejections: kaic1
	@./tools/test-stage1-rejections.sh

# kaic1 resolves `import` and compiles a package whose modules place a
# lambda at the same (line, column). Bootstrap-only (kaic1, no kaic2).
test-stage1-imports: kaic1
	@./tools/test-stage1-imports.sh

# Two modules declaring one function name: keyed on the declaring module
# the two mint distinct C symbols, so the package links and each caller
# reaches its own. Bootstrap-only (kaic1, no kaic2).
test-stage1-homonyms: kaic1
	@./tools/test-stage1-homonyms.sh

# A lambda reading a local named like a global captures the local.
# Bootstrap-only (kaic1, no kaic2).
test-stage1-shadow-capture: kaic1
	@./tools/test-stage1-shadow-capture.sh

# Regression programs for the frozen bootstrap compilers: kaic0 and kaic1 must
# each build and run them, or reject them with the pinned diagnostic.
.PHONY: test-frozen-stages
test-frozen-stages: kaic0 kaic1
	@./tools/test-frozen-stages.sh

# The import graph decides stage 2's compilation order, so an unreachable
# module is silently absent from the compiler rather than a build error.
test-stage2-graph:
	@./tools/test-stage2-graph.sh

# Every builtin the registry derives from builtin_table has a thunk in
# both runtimes at its arity; `--self-test` proves the check can fail.
.PHONY: test-builtin-table
test-builtin-table: kaic2
	@./tools/builtin-table-gate.sh --self-test

# Every builtin a core module declares with `extern "kai"` is in the
# reviewed manifest and matches its C and native entry; `--self-test`
# proves both checks can fail.
.PHONY: test-kai-builtins
test-kai-builtins: kaic2
	@./tools/kai-builtins-gate.sh --self-test

# Core pruning must not change behaviour: every program compiles and runs
# with the core pruned and against the whole core (KAI_CORE_PRUNE=off), and
# the two must agree. `test-prune-differential` runs a fixed subset of the
# generated demand-route pairs; `prune-differential-combos` sweeps every pair
# and `prune-differential` adds every example. The prune-differential.yml
# workflow runs both sweeps nightly.
.PHONY: prune-differential prune-differential-combos
test-prune-differential: kaic2 bin/kai
	@./tools/prune-differential.sh --backend c combos-subset

prune-differential-combos: kaic2 bin/kai
	@./tools/prune-differential.sh combos

prune-differential: prune-differential-combos kaic2 bin/kai
	@./tools/prune-differential.sh corpus

test-symtab: kaic2
	@./stage2/kaic2 --symtab-selftest

# The resolver's use table must be filled by the real walk, not merely
# be constructible: the gate fails if a call to a declaration records as
# a local, which is what a table nothing consults looks like.
test-resolve-sym: kaic2
	@./stage2/kaic2 --resolve-sym-selftest

test-symid-survives:
	@./tools/symid-survives-gate.sh

# Unbox and Perceus run above the erasure and `KPerform` carries the
# effect it performs: a dump of the ids each one reads, decoded against
# the symbol table, is the only thing that fails when one is dropped.
test-symid-pipeline: kaic2
	@./tools/symid-pipeline-gate.sh

# The same property for the declaration forms: a pass that rewrites a
# body must carry the identity the resolver stamped, not restamp the slot
# empty. Dropping it is invisible to every tier — the name still resolves
# to something — which is why it takes a gate rather than a fixture.
test-decl-symid-survives:
	@./tools/decl-symid-survives-gate.sh

# A program the typer accepts reads no field it left untyped: such a read
# is looked up by name at run time. Swept over every fixture, demo and
# stdlib module.
test-field-types: kaic2
	@./tools/field-types-gate.sh

# After the resolver a declaration, a type, an effect or a local is its
# id: no type holds a name beside it, a written name's characters leave
# only in listed functions, a reference by text is built only before the
# resolver, and no `==` compares a value holding a written name.
test-symid-names-static:
	@./tools/symid-names-gate.sh --static

# The compiler's own sources compile without a warning (an unused import fails here, not at release).
test-selfhost-warnings: kaic2
	@$(MAKE) -C stage2 test-selfhost-warnings

test-symid-names-compiled: kaic2
	@./tools/symid-names-gate.sh --compiled

# A contested declaration's emitted name is spelled by one function, from
# its id: a second file minting a home spelling is a second rule, and the
# pieces of a program that meet on the name stop meeting.
test-respelling-confined:
	@./tools/respelling-confined-gate.sh

# A prim whose forwarder returns an RC-managed String (llvm_backend_tag,
# RBoxed in stage 1's rprelude) must keep its shared-let binder in Perceus
# scope: every consuming read carries a dup. Misclassified as a raw handle,
# the binder is Perceus-exempt, the first consuming use frees the value and
# a later read dangles — silently, as an empty string. Asserts the emitted
# C of BOTH emitters (kaic1 and self-hosted kaic2), positive and negative:
# the dup-wrapped comparator read must exist, the raw one must not.
test-rboxed-prim-scope: kaic1 kaic2
	@set -e; \
	tmp=$$(mktemp -d); trap "rm -rf $$tmp" EXIT; \
	./stage1/kaic1 examples/perceus/rboxed_prim_shared_let_1648.kai > $$tmp/s1.c; \
	grep -q 'kai_op_ne_v(kai_internal_dup(kai_ntag)' $$tmp/s1.c \
	  || { echo "rboxed-prim FAIL kaic1: comparator read of the llvm_backend_tag binder lost its dup"; exit 1; }; \
	if grep -q 'kai_op_ne_v(kai_ntag,' $$tmp/s1.c; then \
	  echo "rboxed-prim FAIL kaic1: raw (Perceus-exempt) llvm_backend_tag binder in a consuming slot"; exit 1; \
	fi; \
	$(KAIC2) --path stdlib examples/perceus/rboxed_prim_shared_let_1648.kai > $$tmp/s2.c; \
	grep -qE '^    KU\(r_ntag_[0-9]+\);$$' $$tmp/s2.c \
	  || { echo "rboxed-prim FAIL kaic2: comparator read of the llvm_backend_tag binder lost its dup"; exit 1; }; \
	if awk '/kaix_ne\(r_ntag_[0-9]+,/ && prev !~ /KU\(r_ntag_/ { bad = 1 } { prev = $$0 } END { exit !bad }' $$tmp/s2.c; then \
	  echo "rboxed-prim FAIL kaic2: raw llvm_backend_tag binder in a consuming slot"; exit 1; \
	fi; \
	echo "rboxed-prim OK — llvm_backend_tag shared let stays in Perceus scope (both emitters)"

# C-emission namespace gate. User identifiers ride their own namespaces
# (module-prefixed fns, `r_`/`t` locals), so every `kai_*` token in
# kaic2-emitted C must be a name the runtime itself contains. A binder that leaks into `kai_*`
# with a runtime helper's name breaks the selfhost cc build; this catches
# the rest of the class — any leak, colliding or not — over the compiler's
# own thousands of binders. The reverse check keeps future runtime helpers
# out of the user namespaces, so no waived case can silently reopen.
# String literals are stripped first: the compiler's own strings name the
# kai_* symbols it emits, which would read as false leaks. The same sweep
# runs over a fixture whose user fn is spelled like a runtime helper.
test-kai-namespace: kaic2
	@set -e; \
	tmp=$$(mktemp -d); trap "rm -rf $$tmp" EXIT; \
	( cd stage2 && ./kaic2 $(EDITION_FLAG) main.kai ) > $$tmp/self.c; \
	perl -pe 's/"(?:[^"\\]|\\.)*"//g' $$tmp/self.c \
	  | tr -c 'A-Za-z0-9_' '\n' | grep -E '^kai_' | sort -u > $$tmp/emitted.txt; \
	cat stage2/runtime.h stage2/runtime/*.h stage2/llvm/*.h stage0/runtime_llvm.c | tr -c 'A-Za-z0-9_' '\n' | grep -E '^kai_' | sort -u > $$tmp/runtime.txt; \
	leaks=$$(comm -23 $$tmp/emitted.txt $$tmp/runtime.txt); \
	[ -z "$$leaks" ] || { echo "test-kai-namespace FAIL: user-derived identifiers emitted into the runtime kai_ namespace:"; echo "$$leaks"; exit 1; }; \
	rev=$$(cat stage2/runtime.h stage2/runtime/*.h stage2/llvm/*.h | tr -c 'A-Za-z0-9_' '\n' | grep -E '^(kaiu_|kaiv_).' | sort -u); \
	[ -z "$$rev" ] || { echo "test-kai-namespace FAIL: runtime.h names symbols inside the user namespaces:"; echo "$$rev"; exit 1; }; \
	fx=examples/namespace-collisions/adv_name_internal_prefix; \
	( cd stage2 && ./kaic2 $(EDITION_FLAG) ../$$fx/main.kai ) > $$tmp/adv.c; \
	perl -pe 's/"(?:[^"\\]|\\.)*"//g' $$tmp/adv.c \
	  | tr -c 'A-Za-z0-9_' '\n' | grep -E '^kai_' | sort -u > $$tmp/adv-emitted.txt; \
	leaks=$$(comm -23 $$tmp/adv-emitted.txt $$tmp/runtime.txt); \
	[ -z "$$leaks" ] || { echo "test-kai-namespace FAIL: a user fn named after a runtime helper reached the kai_ namespace:"; echo "$$leaks"; exit 1; }; \
	grep -q 'kaiu_ha__kai_internal_drop' $$tmp/adv.c \
	  || { echo "test-kai-namespace FAIL: $$fx did not emit ha.kai_internal_drop as kaiu_ha__kai_internal_drop"; exit 1; }; \
	echo "test-kai-namespace OK — emitted kai_* stays inside runtime.h; runtime stays out of kaiu_/kaiv_; user names shaped like runtime helpers stay in kaiu_"

# A root file whose basename is not a C identifier still mints valid symbols.
# Both backends, since the name reaches C emission and KIR lowering alike.
test-module-name-ident: kaic2
	@./tools/test-module-name-ident.sh

# A header-only edit must rebuild every artifact that embeds it, and must not
# rebuild the ones that do not. Both directions are invisible to CI, which
# always builds from scratch. Static query of the make database — no recipe
# runs, no kaic2 dependency, ~0.1s.
test-header-deps:
	@bash tools/test-header-deps.sh

# A target that runs bin/kai but depends only on kaic2 passes wherever an
# earlier build left bin/kai behind and fails on a clean runner. Pure text.
test-bin-kai-prereq:
	@./tools/audit-bin-kai-prereq.py --self-test
	@./tools/audit-bin-kai-prereq.py

# Every #!/bin/sh script must parse under dash, not just macOS's
# bash-in-POSIX-mode sh — CI runs these under dash and a bashism dies
# at parse time there while local sh -n stays silent. Seconds, no
# kaic2 dependency.
test-posix-shell:
	@./tools/test-posix-shell.sh

# Forcing KAI_LLVM=1 with an unresolvable llvm-config must stop at parse
# time with the actionable error, never hand -DKAI_LLVM to cc without the
# LLVM include dirs. Make-level, no kaic2 dependency, ~0.1s.
test-llvm-force-guard:
	@out=$$($(MAKE) -s -C stage2 KAI_LLVM=1 LLVM_CONFIG=/nonexistent/llvm-config kaic2 2>&1); rc=$$?; \
	[ $$rc -ne 0 ] || { echo "llvm-force-guard FAIL — forced KAI_LLVM=1 without llvm-config did not stop"; exit 1; }; \
	echo "$$out" | grep -q "was not found" || { echo "llvm-force-guard FAIL — stop lacked the actionable error:"; echo "$$out"; exit 1; }; \
	echo "llvm-force-guard OK — forced KAI_LLVM=1 without llvm-config stops with the actionable error"

# `tier1-backend-parity`'s rebuild must never LOWER the tree's backend
# capability: a keg-only llvm-config (the mac default) makes stage2's
# auto-detect answer C-only, and the harness then SKIPs with exit 0 over a
# native backend the same invocation just relinked away. Hermetic sandbox,
# seconds, no kaic2 dependency.
test-parity-preserve-native:
	@bash tools/test-parity-preserve-native.sh

# The native self-host gate must run the kaic2 build-native published, not
# rebuild it: the extra `cc -O2` pass shared a runner with a multi-GB
# self-compile. Hermetic, no kaic2 dependency, milliseconds.
test-selfhost-gate-no-rebuild:
	@bash tools/test-selfhost-gate-no-rebuild.sh

# Exit-code contract of the bounded-run shim every M:N gate classifies hangs
# with: deadline -> 124, child that survived SIGTERM -> 137. Seconds, no
# kaic2 dependency, and it covers both backing implementations (coreutils on
# Linux, perl on macOS).
test-timeout-shim:
	@bash tools/test-timeout-shim.sh

# The demo harness must report a hung demo by name and keep going.
.PHONY: test-demos-deadline
test-demos-deadline:
	@sh tools/test-demos-deadline.sh

# `gen-runtime-bc.sh --status` must tell "no clang 18 here" apart from
# "clang 18 is here, the bitcode was never generated": the second is one
# command from active, and reporting it as a plain opt-out is what let a
# ~2x slower native compiler pass for a codegen defect. Hermetic, seconds,
# no kaic2 dependency.
test-p2-status:
	@bash tools/test-p2-status.sh

# A KAI_LLVM=1 link keeps kaic2 only if it emits a native object. Hermetic,
# fake compilers, no kaic2 dependency, milliseconds.
test-native-probe:
	@bash tools/test-native-probe.sh

# KAI_EVIDENCE_FRAME_ONLY gate. A user effect's named instance must resolve
# through its capability slot, never the by-name walk (retained only for
# fiber-local + Ffi builtins). Binary grep-oracle over the emitted C.
test-evidence-frame: kaic2
	@bash tools/evidence-frame-gate.sh

# Perceus arena gate. Plain + ASAN build of the C-level bump-arena fixture.
# Fast (~1s), no kaic2 dependency, so it runs in tier0 and again under
# tier1-asan.
test-arena:
	@echo "== test-arena: bump-arena runtime gate (plain + ASAN) =="
	@bash tools/run-arena-c-fixture.sh

# KAI_MAX_HEAP host-safety gate. A bounded-growth fixture aborts clean under a
# low cap and completes under a high/unset cap. Host-safe: every run is wrapped
# in `timeout` inside the stage2 target.
test-heap-limit: kaic2
	@$(MAKE) -C stage2 test-heap-limit

# The whole compiler links modularly (shared RC free-list pools), answers
# --version and compiles a program byte-identically; a regression of the
# shared-pool guard trips it at link time (multi-GB .bss). Costly (a full
# modular self-compile), so it rides tier1-shard-4, not the light pool.
test-modular-selfhost: kaic2
	@$(MAKE) -C stage2 test-modular-selfhost

# Sep-comp gate for the relaxed read-path borrow: the C-modular compiler
# compiles a `#[derive(Show)]`-over-unit fixture (the inspect-then-escape
# shape) byte-identically to single-TU. It runs the binary
# test-modular-selfhost builds, so it rides the same shard.
test-perceus-1131-modular-escape: kaic2
	@$(MAKE) -C stage2 test-perceus-1131-modular-escape

# M:N scheduler ThreadSanitizer + determinism gate. Builds the cross-thread
# concurrency fixture with -fsanitize=thread and runs it at KAI_THREADS=4: zero
# data races AND N=1==N=4 output. TSAN is slow, so this rides a dedicated CI job
# (tier1-tsan in tier1.yml), never TEST_LIGHT.
test-mn-tsan: kaic2
	@bash tools/run-mn-tsan.sh

# M:N determinism-only gate (no TSAN, fast). The multi-actor bench and the
# cross-thread copy stress print the same total at N=1 and N=4; a
# scheduling-order divergence trips it. Cheap enough for tier1.
test-mn-determinism: kaic2
	@bash tools/run-mn-determinism.sh

# Deadlock-banner determinism: the wedged-scheduler report is claimed by one
# worker, so a deadlocking fixture prints exactly one banner and exits 1 on
# every run. Repetition IS the gate — a race passes a single run by luck.
test-mn-deadlock-banner: kaic2
	@bash tools/run-mn-deadlock-banner.sh

# M:N corpus determinism: the whole fixture corpus at N=1 vs N>1, both
# backends. Deliberately NOT in `tier1` — it is the heaviest gate in the
# repo and owns its own CI jobs (.github/workflows/tier1-mn-corpus.yml,
# called from tier1-native.yml), where it shards across runners. This target is the local entry point;
# scope it with MN_CORPUS_DIRS while iterating. A C-only kaic2 drops the
# native arm with a loud line rather than silently halving the coverage.
test-mn-corpus: kaic2
	@bash tools/run-mn-corpus-determinism.sh

# No-starvation gate: a sleeper on the reactor timer wheel wakes on time while
# CPU hogs occupy the other scheduler threads. Fails if the reactor poll is
# pinned to a scheduler thread instead of running on its own. Timing-based, so
# it rides the dedicated concurrency job (tier1-tsan in tier1.yml), not the fast
# tier1 path.
test-mn-reactor-bench: kaic2
	@bash tools/run-mn-reactor-bench.sh

# Idle-worker CPU gate: a program whose fibers all sleep must leave the M:N
# workers blocked, not polling. Measures the process's CPU time against a
# fraction of its wall-clock; an output-only check cannot see a busy idle
# loop. Timing-based, so it rides tier1-tsan beside the reactor bench.
test-mn-idle-cpu: kaic2
	@bash tools/run-mn-idle-cpu.sh

# M:N throughput comparison against the BEAM. Prints the kaikai
# KAI_THREADS=1..16 scaling curve beside Elixir's, for the same multi-actor
# workload. REPORTED, NEVER A GATE: wall-clock on a developer box is noisy, and
# a perf regression should be visible without blocking merges on host noise.
# Skips the BEAM columns when elixirc is absent.
bench-mn-throughput: kaic2
	@bash benchmarks/mn-throughput/run.sh

# Tier 1: pre-PR gate. ~2-4 min. Run before opening / merging a PR.
# PR description should include the trailing line of this output (or
# a CI link) — without it, the merge does not happen.
tier1: test test-check-threads rc-leak-gate test-partition-linearity test-derive-linearity test-binserialize-linearity demos-no-regression test-fmt test-fmt-package test-fmt-paths test-migrate-paths test-fmt-width test-fmt-selfhost test-fmt-help-scope test-fmt-property test-field-types test-migrate test-bench test-check test-typecheck test-check-parity test-library-mode test-lsp test-diagnostics-collected test-native-diag-path test-watch-survives-error test-negative test-stdlib-modules test-stdlib-values test-core-text test-http-redirects test-independence-oracle test-packages test-editions test-modular-selfhost test-perceus-1131-modular-escape test-private-type-shadow-audit test-private-record-shadow-audit test-runtime-global-audit test-mn-determinism test-info test-doc-blocks test-doc test-upgrade-resolver test-cli-flags test-kai-cli test-kai-cli-rebuilds
	@echo "tier1 OK — full make test + demos baseline + fmt fixtures + fmt self-hosting ratchet (issue #786) + bench smoke + check smoke + library-mode probes + diagnostics-collected fixtures + negative-space fixtures + stdlib modules compile clean + independence oracle (#962 soundness gate) + package-mode harness (issue #569) + whole-compiler c-modular link (issue #1012) + private-type shadow audit + private-record shadow audit + M:N determinism (N=1==N=4) + kai info smoke + kai doc smoke + Perceus RC leak ledger"

# CI sharding (docs/ci-time-analysis.md §7). The tier1 work is split across
# SEPARATE runners (each with its own memory bus — in-job `-j` is
# bandwidth-capped), in parallel on a shared pre-built kaic2; the aggregator job
# (`tier1`, the Required check) gates on them. `tier1-unsharded` holds the
# `tier1` prerequisites no shard names, and some phases are split across shards.
#
# Every shard carries one light slice. The slices are planned by measured
# cost (tools/tier1-light-plan.sh), and each shard's fixed work below is its
# `base` in tools/tier1-light-costs.txt, so the planner packs the light pool
# around it. Each shard prints `tier1-shard-wall <shard> <seconds>` when it
# finishes; tools/tier1-light-costs-refresh.sh reads the bases back from
# those lines, so moving a phase between shards needs one refresh.
#
#  shard 1 — the 4 GB self-compiles + stateful caches (memory-bound).
#  shard 2 — the C axes of the namespace-collision corpus.
#  shard 4 — the whole-compiler modular self-host with the modular-escape gate.
#  shard 7 — the CLI/tooling tail and the two C-modular axes of the namespace-collision corpus.
#  shard 10 — the self-compile cache identity gate.
#  shards 3, 5, 6, 8, 9 and 11 — the light slice alone.
#
# The phases that are long and do not share a runner well run apart, one
# `tier1-part-<name>` target per runner (TIER1_PARTS): the fmt
# meaning-preservation corpus in three parts, the kai CLI scripts in three
# groups, the Perceus RC leak ledger in two halves, the fmt fixtures with
# packages and editions, and the linearity gates with the rebuild scripts.
# The eight parts of the field-types gate ride the shorter ones. The demos
# baseline is a tier0 gate, so no shard repeats it; `tier1-unsharded` carries
# it for the daily run.
#
# The modular self-host (shard 4) and the cache identity gate (shard 10) only
# detect regressions in the sources they compile, so CI passes
# TIER1_SELFHOSTS=0 on PRs that touch no compiler source. The light slices on
# those shards run either way. The plan reads the flag (shards 4 and 10 carry
# less fixed work without their self-compiles), so CI passes the same value to
# every shard: shards that saw different values would compute different slices.
#
# Adding a phase to `tier1` means adding it to a shard or to a part. `test-doc-blocks` is the
# exception: it runs in its own tier1.yml job so doc-only PRs run it too. The
# light slices union to TEST_LIGHT_TARGETS, asserted by `test-light-partition`
# in tier0.
TIER1_LIGHT_SLICES := 11
TIER1_SELFHOSTS ?= 1
# A fixture's C build is almost all clang optimising the runtime and the
# core it includes, and a test needs its program to run, not to run fast.
# The daily run sets -O2, so the emitted C still meets the optimiser.
TIER1_LIGHT_OPT ?= -O0
# The same holds for every fixture a gate builds through bin/kai: its C
# compile defaults to this level (KAI_C_OPT) unless the caller already set one.
tier0 tier1 tier1-shard-% tier1-part-%: export KAI_C_OPT ?= 0
tier1-light-slice = $(MAKE) -C stage2 test-light-shard SHARD=$(1) SHARDS=$(TIER1_LIGHT_SLICES) TIER1_SELFHOSTS=$(TIER1_SELFHOSTS) LIGHT_OPT=$(TIER1_LIGHT_OPT)
tier1-shard-start = @date +%s > stage2/build/tier1-shard.start
tier1-shard-wall = @echo "tier1-shard-wall $(1) $$(( $$(date +%s) - $$(cat stage2/build/tier1-shard.start) )) selfhosts=$(TIER1_SELFHOSTS)"
TIER1_CLI_TAIL := test-bench test-check test-typecheck test-check-parity test-library-mode test-lsp test-diagnostics-collected test-native-diag-path test-watch-survives-error test-negative test-stdlib-modules test-private-type-shadow-audit test-private-record-shadow-audit test-doc test-upgrade-resolver test-cli-flags

test-core-cache-tid: kaic2
	$(MAKE) -C stage2 test-core-cache-tid

test-light-partition:
	$(MAKE) -C stage2 test-light-partition SHARDS=$(TIER1_LIGHT_SLICES)

tier1-shard-1: kaic2
	$(tier1-shard-start)
	$(MAKE) -C stage2 test-costly-parallel
	$(MAKE) kaic2-gates-subject
	$(MAKE) -C stage2 test-user-cache
	$(MAKE) -C stage2 test-core-cache
	$(call tier1-light-slice,1)
	$(call tier1-shard-wall,1)
	@echo "tier1-shard-1 OK — costly self-compiles + caches + the gates that measure the compiler + light slice 1/$(TIER1_LIGHT_SLICES)"

# The matrix gate runs right after the C-only namespace-collision axes so it
# reads their ratchet status (tests/namespace_matrix.sh refuses green over a
# red axis). The C-modular axes run on shard 7; each fails its own target
# when red, and the matrix gate reads only the statuses on its runner.
tier1-shard-2: kaic2
	$(tier1-shard-start)
	$(call tier1-light-slice,2)
	$(MAKE) -C stage2 test-namespace-collisions-c-axes-1 LIGHT_OPT=$(TIER1_LIGHT_OPT)
	$(MAKE) -C stage2 test-namespace-collisions-c-axes-2 LIGHT_OPT=$(TIER1_LIGHT_OPT)
	$(MAKE) test-namespace-matrix
	$(call tier1-shard-wall,2)
	@echo "tier1-shard-2 OK — light slice 2/$(TIER1_LIGHT_SLICES) + namespace-collision corpus (C axes) under ratchet"

tier1-shard-3: kaic2
	$(tier1-shard-start)
	$(call tier1-light-slice,3)
	$(call tier1-shard-wall,3)
	@echo "tier1-shard-3 OK — light slice 3/$(TIER1_LIGHT_SLICES)"

# Both checks of the modular compiler are goals of one make: it is built once
# per invocation.
tier1-shard-4: kaic2
	$(tier1-shard-start)
ifneq ($(TIER1_SELFHOSTS),0)
	$(MAKE) -C stage2 test-modular-selfhost test-perceus-1131-modular-escape
endif
	$(call tier1-light-slice,4)
	$(call tier1-shard-wall,4)
	@echo "tier1-shard-4 OK — whole-compiler c-modular link + modular-escape gate (TIER1_SELFHOSTS=$(TIER1_SELFHOSTS)) + light slice 4/$(TIER1_LIGHT_SLICES)"

tier1-shard-5: kaic2
	$(tier1-shard-start)
	$(call tier1-light-slice,5)
	$(call tier1-shard-wall,5)
	@echo "tier1-shard-5 OK — light slice 5/$(TIER1_LIGHT_SLICES)"

tier1-shard-6: kaic2
	$(tier1-shard-start)
	$(call tier1-light-slice,6)
	$(call tier1-shard-wall,6)
	@echo "tier1-shard-6 OK — light slice 6/$(TIER1_LIGHT_SLICES)"

tier1-shard-7: kaic2
	$(tier1-shard-start)
	$(MAKE) $(TIER1_CLI_TAIL)
	$(MAKE) -C stage2 test-namespace-collisions-modular-axes LIGHT_OPT=$(TIER1_LIGHT_OPT)
	$(call tier1-light-slice,7)
	$(call tier1-shard-wall,7)
	@echo "tier1-shard-7 OK — CLI/tooling tail + light slice 7/$(TIER1_LIGHT_SLICES)"

tier1-shard-8: kaic2
	$(tier1-shard-start)
	$(call tier1-light-slice,8)
	$(call tier1-shard-wall,8)
	@echo "tier1-shard-8 OK — light slice 8/$(TIER1_LIGHT_SLICES)"

tier1-shard-9: kaic2
	$(tier1-shard-start)
	$(call tier1-light-slice,9)
	$(call tier1-shard-wall,9)
	@echo "tier1-shard-9 OK — light slice 9/$(TIER1_LIGHT_SLICES)"

tier1-shard-10: kaic2
	$(tier1-shard-start)
ifneq ($(TIER1_SELFHOSTS),0)
	$(MAKE) -C stage2 test-selfcompile-cache-identity
endif
	$(call tier1-light-slice,10)
	$(call tier1-shard-wall,10)
	@echo "tier1-shard-10 OK — self-compile cache identity (TIER1_SELFHOSTS=$(TIER1_SELFHOSTS)) + light slice 10/$(TIER1_LIGHT_SLICES)"

tier1-shard-11: kaic2
	$(tier1-shard-start)
	$(call tier1-light-slice,11)
	$(call tier1-shard-wall,11)
	@echo "tier1-shard-11 OK — light slice 11/$(TIER1_LIGHT_SLICES)"

TIER1_PARTS := fmt-property-1 fmt-property-2 fmt-property-3 check-threads kai-cli-1 kai-cli-2 kai-cli-3 rc-leak-1 rc-leak-2 fmt-suite linearity
tier1-field-types = $(foreach i,$(1),$(MAKE) test-field-types FIELD_TYPES_SHARD=$(i)/8 &&) true

tier1-fmt-property = $(MAKE) test-fmt-property FMT_PROPERTY_SHARD=$(1)/3

# A PR runs the fmt-property and check-threads parts only when it changes
# their own files (the `changes` job of tier1.yml); the scheduled runs of main
# always do. Nothing else may ride them.
tier1-part-fmt-property-1: kaic2
	$(call tier1-fmt-property,1)

tier1-part-fmt-property-2: kaic2
	$(call tier1-fmt-property,2)

tier1-part-fmt-property-3: kaic2
	$(call tier1-fmt-property,3)

tier1-part-check-threads: kaic2
	$(MAKE) test-check-threads

test-check-threads: kaic2
	$(MAKE) -C stage2 test-check-threads-emit
	$(MAKE) -C stage2 test-check-threads-units

tier1-part-kai-cli-1: kaic2
	$(MAKE) test-kai-cli-part-1

tier1-part-kai-cli-2: kaic2
	$(MAKE) test-kai-cli-part-2
	$(call tier1-field-types,5 6)

tier1-part-kai-cli-3: kaic2
	$(MAKE) test-kai-cli-part-3
	@tests/run_memo.sh
	@tests/c_opt.sh

tier1-part-rc-leak-1: kaic2
	KAI_LEAK_SHARD=1/2 $(MAKE) rc-leak-gate
	$(call tier1-field-types,1 2)

tier1-part-rc-leak-2: kaic2
	KAI_LEAK_SHARD=2/2 $(MAKE) rc-leak-gate
	$(call tier1-field-types,3 4)

tier1-part-fmt-suite: kaic2
	$(MAKE) test-fmt test-fmt-package test-fmt-paths test-migrate-paths test-fmt-width test-fmt-selfhost test-fmt-help-scope test-independence-oracle test-packages test-editions test-info

tier1-part-linearity: kaic2
	$(MAKE) test-partition-linearity test-derive-linearity test-binserialize-linearity test-stdlib-values test-core-text test-http-redirects
	@tests/native_cache_edits.sh
	$(call tier1-field-types,7 8)

.PHONY: $(addprefix tier1-part-,$(TIER1_PARTS)) test-check-threads

# `kai info` smoke (shell + awk + python3 for JSON validation). Guards against
# deleted .md, broken cmd_info dispatcher, JSON-escape regressions in the awk
# converter.
test-info: kaic2
	@tools/test-info.sh

# Every fenced kaikai block in the current docs (README, docs/, docs/info/)
# builds, parses or is rejected as its fence tag says. CI runs it on every
# PR, doc-only ones included, as its own job.
test-doc-blocks: kaic2 bin/kai
	@tools/test-doc-blocks.sh

# `kai doc` smoke (pure shell + awk + python3 for JSON validation).
# Guards the human reader over the stdlib #[doc(...)] attributes and
# the `kai --help` heredoc against unescaped backticks. Needs kaic2
# (the extractor) and bin/kai.
test-doc: kaic2
	@tools/test-doc.sh

# `kai upgrade` / install.sh tag resolver, and `kai upgrade` end to end
# through bin/kai. Guards tag-based version discovery, rate-limit handling,
# and the minified-JSON greedy-sed trap against regression.
test-upgrade-resolver: bin/kai
	@tools/test-upgrade-resolver.sh
	@tests/install_upgrade.sh

# Driver flag hygiene: unknown flags fail fast in every subcommand
# instead of becoming a source path or being silently ignored; also
# pins `kai check`'s C-only --backend contract. Needs kaic2 for the
# one positive `kai check --backend=c` case.
test-cli-flags: kaic2
	@tools/test-cli-flags.sh

# The kai CLI scripts that rebuild one program many times over, apart so CI
# runs them on another shard.
test-kai-cli-rebuilds: kaic2
	@tests/native_cache_edits.sh
	@tests/run_memo.sh
	@tests/c_opt.sh

# The kai binary (tools/kai): `kai env`, dispatch of an unknown verb to a
# `kai-<verb>` plugin on PATH, and prefix resolution in the installed layout.
KAI_CLI_SCRIPTS_1 := tools/test-kai-cli.sh tests/kai_test_jobs.sh tests/kai_test_only.sh
KAI_CLI_SCRIPTS_2 := tests/guard_memo.sh tests/guard_interfaces.sh tests/test_only_root.sh tests/own_blocks.sh tests/test_deps.sh tests/own_lint.sh tests/bin_memo.sh tests/cache_trim.sh tests/debug_map.sh tests/cache_limit.sh tests/kaic2_death.sh tests/cache_fuzz.sh
KAI_CLI_SCRIPTS_3 := tests/header_digest.sh tests/sha_nested.sh tests/src_entry.sh tests/build_memo.sh tests/ffi_header.sh tests/native_includes.sh tests/path_specs.sh tests/no_llvm_probe.sh tests/gen_runtime_bc_homebrew.sh tests/extern_unused.sh tests/panic_trace.sh tests/kai_cli_args.sh tests/kai_cli_writes.sh tests/kai_cli_stale.sh

test-kai-cli: kaic2
	@set -e; for s in $(KAI_CLI_SCRIPTS_1) $(KAI_CLI_SCRIPTS_2) $(KAI_CLI_SCRIPTS_3); do $$s; done

# One group of the kai CLI scripts, so CI runs each on its own runner.
test-kai-cli-part-%: kaic2
	@set -e; for s in $(KAI_CLI_SCRIPTS_$*); do $$s; done

# Operand evaluation order under gcc on x86_64, which evaluates call
# arguments right to left. The script refuses any other host.
test-eval-order-gcc: kaic2
	@tools/test-eval-order-gcc.sh

# `[[gnu::musttail]]` under gcc >= 15: fixtures plus the compiler's own
# modular C. The script refuses a gcc older than 15.
test-musttail-gcc: kaic2
	@tools/test-musttail-gcc.sh

# Release platform tokens (pure shell, no compiler). The release matrix
# names the tarball; install.sh and `kai upgrade` rebuild that name from
# uname to fetch it. A one-character disagreement ships a release whose
# every download 404s, so the correspondence is asserted, not assumed.
test-release-platforms:
	@tools/test-release-platforms.sh

# KAIC_BOOT resolution and the stage2.c identity record (pure shell, no
# compiler, no network: stub boots and a file:// release). The boot must run
# only when make builds: a recipe line naming $$(MAKE) runs even under -n/-q.
# The link of a boot's C rides along: its object cache, with the real cc.
test-kaic-boot:
	@tools/test-kaic-boot.sh
	@tools/test-kaic-link.sh
	@out=$$($(MAKE) -n -C stage2 kaic2 KAIC_BOOT=/nonexistent/kaic2 2>&1); \
	case "$$out" in *"kaic-boot: "*) echo "test-kaic-boot: FAIL: make -n ran the boot:"; echo "$$out"; exit 1 ;; esac; \
	echo "test-kaic-boot: ok — make -n prints the boot, never runs it"
	@hop() { $(MAKE) -n -C stage2 CC=shipcc KAIC_BOOT=/nonexistent/kaic2 "$$@" 2>&1; }; \
	hop boot-hop HOP_C=a.c HOP_BIN=a | grep -q "^CC='shipcc' .* a\.c a " \
	  || { echo "test-kaic-boot: FAIL: a hop is not compiled by CC when HOP_CC is unset"; exit 1; }; \
	hop boot-hop HOP_C=a.c HOP_BIN=a HOP_CC=hopcc HOP_OPT=-O7 | grep -q "^CC='hopcc' .* a\.c a .* -O7 " \
	  || { echo "test-kaic-boot: FAIL: HOP_CC and HOP_OPT do not reach the hop"; exit 1; }; \
	hop kaic2 HOP_CC=hopcc HOP_OPT=-O7 | grep "kaic-link.sh build/stage2.c kaic2 " | grep "^CC='shipcc' " | grep -qv -e -O7 \
	  || { echo "test-kaic-boot: FAIL: HOP_CC or HOP_OPT reaches the shipped kaic2"; exit 1; }; \
	echo "test-kaic-boot: ok — HOP_CC and HOP_OPT shape the hops, never kaic2"

# prebuilt-kaic2.sh from worktrees of a normal and of a bare repository (stub
# boot and build: no compiler, no network).
.PHONY: test-prebuilt-kaic2
test-prebuilt-kaic2:
	@tools/test-prebuilt-kaic2.sh

# Every non-`pub type` sum declaration in stdlib/ can be redeclared by a user
# program without leaking the prelude's variants into the user's scope. Record
# names are left to the record audit below.
test-private-type-shadow-audit: kaic2
	@./tools/audit-prelude-private-types.sh

# Record-side companion: every non-`pub type X = { ... }` record in stdlib/ can
# be redeclared with a distinct field set; a failure means the typer leaked the
# prelude's field set into the user's scope.
test-private-record-shadow-audit: kaic2
	@./tools/audit-prelude-private-records.sh

# Canonical-name audit: fails when an audited stdlib module has a
# `<prefix>_<op>` pub fn with no canonical `<module>.<op>` sibling.
test-canonical-aliases:
	@out=$$(./tools/audit-canonical-aliases.sh 2>&1) || { printf '%s\n' "$$out"; exit 1; }; \
	printf '%s\n' "$$out" | tail -6

# M:N scheduler §1 — static classification gate for the runtime's mutable
# file-scope globals. Every global in stage2/runtime.h, stage0/runtime_llvm.c,
# and stage0/runtime.h must appear in tools/baselines/runtime-globals/ with its
# partition class (tls / immutable / immortal / shared-locked / reactor-owned /
# scratch). A new unclassified global fails the build, keeping the TLS
# partition total by construction. `--self-test` proves the gate can fail.
# Pure shell, no compiler — runs fast, gates a source property.
test-runtime-global-audit:
	@./tools/runtime-global-audit.sh --self-test

# Structural coverage guard: every test-* target and fixture directory
# must be reachable from a tier — a defined-but-never-run gate reads as
# coverage while its corpus rots. The golden audit also demands that every
# golden is read by a harness and every CI path filter matches a file.
# Pure text, no compiler.
test-wiring-audit:
	@./tools/audit-test-wiring.sh
	@python3 tools/audit-golden-wiring.py

# Ownership walkers descend through expr_positions.kai instead of
# enumerating ExprKind by hand; the baseline is the ratcheted list of
# walkers not yet migrated. Pure text, no compiler.
test-perceus-position-audit:
	@./tools/perceus-position-audit.sh

# One read table per declaration, built by perceus_reads.kai: its entry
# shape stays private to that file and its callers are pinned in the
# baseline. Pure text, no compiler; `--self-test` proves it can fail.
test-perceus-read-audit:
	@./tools/perceus-read-audit.sh --self-test

# Every diagnostic the compiler prints goes through the one structured channel;
# the sites that print by hand are pinned in tools/baselines/diag-channel.
# Pure text, no compiler.
test-diag-channel-audit:
	@./tools/diag-channel-audit.sh

test-errno-audit:
	@./tools/errno-audit.sh --self-test
	@./tools/errno-audit.sh

test-record-layout:
	@./tools/test-record-layout.sh

test-stdlib-naming: kaic2
	@./tools/stdlib-naming-gate.sh

# A new hand-rolled ExprKind or Decl walker closed by a catch-all fails:
# walkers go through xp_positions or the decl_map mappers. Existing sites
# are pinned in the baseline.
# Pure text, no compiler; `--self-test` proves it can fail.
test-walker-catchall-audit:
	@./tools/walker-catchall-audit.sh --self-test

test-asan-switch-gate:
	@./tools/asan-switch-gate.sh --self-test
	@./tools/asan-switch-gate.sh

# The other half of the KAI_HOT_ONLY soundness argument. gen-runtime-bc.sh
# proves no function IN the hot bitcode reaches swapcontext; this proves no
# thread-local address is materialised by a function the optimiser can fold
# into an emitted kaikai frame, whose activation does span a park and can
# resume on another OS thread. `--owner` checks the runtime owner at its own
# optimisation level: no function that materialises a thread-local can switch
# context, and the scheduler's thread-local is read by kai_worker_here alone.
# `--self-test` is hermetic — hand-written IR, no compiler — so both
# discriminators are gated on hosts where the hot bitcode is opted out too.
#
# The generator runs in the middle deliberately. It is a no-op when the .bc is
# fresh and a clean exit when there is no matching clang, but when the gate
# rejects what it built it DROPS the .bc — which would otherwise leave the third
# step with nothing to inspect and the failure invisible. Here it propagates.
test-tls-hoist-gate:
	@./tools/tls-hoist-gate.sh --self-test
	@./tools/gen-runtime-bc.sh
	@./tools/tls-hoist-gate.sh
	@./tools/tls-hoist-gate.sh --owner

# `kai fmt` fixture suite. Verifies that every fixture in
# examples/fmt/ formats to its `.expected.kai` and is idempotent,
# plus that every formattable example under examples/minimal/ /
# quickstart/ / phase4/ round-trips through the formatter without
# breaking re-parse. Cheap enough to gate every Tier 1 run.
test-fmt: kaic2
	@./tests/fmt_fixtures.sh

# `kai fmt` package mode. The other fmt gates drive one file at a
# time, so none of them sees `kai fmt .`: that the enumerator's
# dropped entries do not become the run's exit status, and that
# --check reports file NAMES rather than reformatted source.
test-fmt-package: kaic2
	@./tests/fmt_package.sh

test-fmt-paths: kaic2
	@./tests/fmt_paths.sh

test-migrate-paths: kaic2
	@./tests/migrate_paths.sh

# `kai fmt` line-width gate. The golden suite pins bytes and the
# property harness pins meaning; neither can see whether the writer
# keeps lines inside the budget. This measures two numbers over
# examples/fmt/width/ — over-budget lines the writer could have broken,
# and lines it removed from hand-wrapped source — and requires both at
# zero, pinned in tools/fmt-width-baseline.txt. One fmt per fixture.
test-fmt-width: kaic2
	@./tests/fmt_width.sh

# The formatter's quality ledger: the width numbers above alongside
# `km score` per formatter module. A REPORT, not a gate — run it before
# and after a change; the PR carries the delta.
test-fmt-ledger: kaic2
	@./tests/fmt_ledger.sh

# `kai migrate` edition-migration fixtures. Asserts the rewrite matches the
# golden, is idempotent, re-parses, and reports un-migratable changes as
# `manual:` (see examples/migrate/).
test-migrate: kaic2
	@./tests/migrate_fixtures.sh

# `kai fmt` self-hosting ratchet. For every source under stdlib/ +
# stage2/compiler/, asserts `kai fmt` exits 0 (no refusal) and is
# byte-identically idempotent (fmt(fmt) == fmt). The skip-list inside the
# script must stay empty in steady state.
test-fmt-selfhost: kaic2
	@./tests/fmt_selfhost.sh

# Keeps `kai fmt --help` honest: asserts every construct the help
# claims to format actually formats, and that the help does not
# re-acquire the stale "refused with an explicit error" promise.
test-fmt-help-scope: kaic2
	@./tests/fmt_help_scope.sh
# `kai fmt` meaning-preservation gate. The fixture suite covers shapes somebody
# wrote down, the selfhost ratchet those in stdlib/ + stage2/compiler/; neither
# checks that fmt PRESERVES MEANING. For every corpus file the script asserts
# exit 0, re-parsable output, an unchanged AST modulo position, idempotency and
# no identifier added or lost. examples/ exercises surface the selfhost corpus
# never uses. The exception lists inside the script must stay empty.
#
# The script fans out over $(nproc) workers (FMT_PROPERTY_JOBS to override).
#
# Shard placement: too slow to share one shard with the other fmt gates, so
# shards 3, 6 and 8 run a third each. Never under a `TIER1_SELFHOSTS` guard: on
# a PR that changes no compiler source that work is skipped, and the corpus can
# still regress from a stdlib or fixture change.
test-fmt-property: kaic2
	@./tests/fmt_property.sh

# Every tracked .kai under stdlib, stage2/compiler, tools/kai, examples and
# demos is what `kai fmt` prints, except the sources in tests/fmt_tree_exempt.txt.
test-fmt-tree: kaic2
	@./tests/fmt_tree.sh

# Coverage of the namespace collision corpus is a checked property, not
# a judgement call: every cell of the matrix names a fixture that exists
# or carries a written reason, every fixture on disk is claimed by a
# row, and every row's `axes` column — the list the stage2 corpus
# targets read their fixtures from — names a harness with its golden on
# disk. Needs no compiler, so it runs standalone.
test-namespace-matrix:
	@./tests/namespace_matrix.sh

# How much of the matrix passes right now. A REPORT, not a gate: the
# corpus is written against the model, so most cells fail until the
# implementation reaches them. Exits 0 whatever the count — a step that
# closes a class should move this number, and a step that breaks a
# passing cell shows up here. `VERBOSE=1` lists the failing cells;
# `native` measures the other backend.
test-namespace-matrix-status: bin/kai
	@./tests/namespace_matrix_status.sh

# Structural debt: km score on the compiler and on the files the name
# resolution refactor threads through, plus how many corrective scope
# passes survive. Run before and after a lane; the PR reports the delta.
test-km-ledger:
	@./tests/km_ledger.sh

# The design->matrix class contract: every name class docs/namespaces-design.md
# enumerates has rows in the matrix, with the mapping visible in the gate.
test-namespace-classes:
	@./tests/namespace_matrix_classes.sh

# Corrective scope passes may only disappear (baseline in
# tools/corrective-pass-baseline.txt); a new one fails the build.
test-corrective-ratchet:
	@./tools/corrective-pass-ratchet.sh

# `kai lint` findings over the compiler only go down (tools/baselines/compiler-lint/).
# A new lint rule lands with `tools/compiler-lint-ratchet.sh --update`.
test-compiler-lint-ratchet: bin/kai
	@./tools/compiler-lint-ratchet.sh

# Every NEW compiler/stdlib file on the branch meets the differential
# quality floor. Binds where `km` exists; CI skips with a note.
test-km-new-files:
	@./tools/km-new-files-gate.sh

# Smoke for `kai bench`. Builds + runs the `examples/stdlib/bench_basic.kai` and
# `examples/stdlib/bench_median_mad.kai` fixtures and verifies the median + MAD
# output format. Numeric values vary per run so we grep for the pattern rather
# than diffing against a golden file. Also exercises the --iters CLI flag and
# the KAI_BENCH_ITERS / KAI_BENCH_WARMUP env vars.
# Failure modes:
#   - kai bench exits non-zero (compile / runtime error)
#   - any expected bench result line is missing or malformed
#   - the trailing `<N> benches` summary line is missing
#   - --iters override fails to change the iteration count
test-bench: kaic2
	@./bin/kai bench examples/stdlib/bench_basic.kai > /tmp/kaikai-bench-basic.out 2>&1; \
	rc=$$?; \
	if [ $$rc -ne 0 ]; then \
	  echo "test-bench FAIL — kai bench exited $$rc"; \
	  cat /tmp/kaikai-bench-basic.out; exit 1; \
	fi; \
	matched=$$(grep -E ': 1000 iter / median [0-9]+ ns / MAD [0-9]+ ns / mean [0-9]+ ns / range \[[0-9]+, [0-9]+\]$$' /tmp/kaikai-bench-basic.out | wc -l | tr -d ' '); \
	if [ "$$matched" != "3" ]; then \
	  echo "test-bench FAIL — expected 3 bench result lines in new format, got $$matched"; \
	  cat /tmp/kaikai-bench-basic.out; exit 1; \
	fi; \
	if ! grep -qE '^3 benches$$' /tmp/kaikai-bench-basic.out; then \
	  echo "test-bench FAIL — missing '3 benches' summary line"; \
	  cat /tmp/kaikai-bench-basic.out; exit 1; \
	fi; \
	./bin/kai bench --iters 200 examples/stdlib/bench_median_mad.kai > /tmp/kaikai-bench-mm.out 2>&1; \
	rc=$$?; \
	if [ $$rc -ne 0 ]; then \
	  echo "test-bench FAIL — kai bench --iters 200 exited $$rc"; \
	  cat /tmp/kaikai-bench-mm.out; exit 1; \
	fi; \
	matched_mm=$$(grep -E ': 200 iter / median [0-9]+ ns / MAD [0-9]+ ns / mean [0-9]+ ns / range \[[0-9]+, [0-9]+\]$$' /tmp/kaikai-bench-mm.out | wc -l | tr -d ' '); \
	if [ "$$matched_mm" != "2" ]; then \
	  echo "test-bench FAIL — expected 2 bench result lines @ 200 iter (--iters override), got $$matched_mm"; \
	  cat /tmp/kaikai-bench-mm.out; exit 1; \
	fi; \
	KAI_BENCH_ITERS=128 KAI_BENCH_WARMUP=4 ./bin/kai bench examples/stdlib/bench_median_mad.kai > /tmp/kaikai-bench-env.out 2>&1; \
	rc=$$?; \
	if [ $$rc -ne 0 ]; then \
	  echo "test-bench FAIL — KAI_BENCH_ITERS=128 kai bench exited $$rc"; \
	  cat /tmp/kaikai-bench-env.out; exit 1; \
	fi; \
	matched_env=$$(grep -E ': 128 iter / median [0-9]+ ns / MAD [0-9]+ ns / mean [0-9]+ ns / range \[[0-9]+, [0-9]+\]$$' /tmp/kaikai-bench-env.out | wc -l | tr -d ' '); \
	if [ "$$matched_env" != "2" ]; then \
	  echo "test-bench FAIL — expected 2 bench result lines @ 128 iter (env override), got $$matched_env"; \
	  cat /tmp/kaikai-bench-env.out; exit 1; \
	fi; \
	echo "test-bench OK — basic ($$matched), --iters ($$matched_mm), env ($$matched_env) bench formats verified"

# Smoke for `kai check`. Builds + runs the `examples/stdlib/check_basic.kai`
# fixture and verifies the output format. The fixture is constructed so every
# property holds for every value the generators can produce; if a
# counterexample appears it indicates a real regression in the runtime, the
# emitter, or the generator range, not just an unlucky seed.
# Failure modes:
#   - kai check exits non-zero (compile / runtime / counterexample)
#   - any of the five check result lines is missing or malformed
#   - the trailing `5/5 checks passed` summary is missing
test-check: kaic2
	@./bin/kai check examples/stdlib/check_basic.kai > /tmp/kaikai-check-basic.out 2>&1; \
	rc=$$?; \
	if [ $$rc -ne 0 ]; then \
	  echo "test-check FAIL — kai check exited $$rc"; \
	  cat /tmp/kaikai-check-basic.out; exit 1; \
	fi; \
	matched=$$(grep -E ': 100 iter, OK$$' /tmp/kaikai-check-basic.out | wc -l | tr -d ' '); \
	if [ "$$matched" != "5" ]; then \
	  echo "test-check FAIL — expected 5 OK lines, got $$matched"; \
	  cat /tmp/kaikai-check-basic.out; exit 1; \
	fi; \
	if ! grep -qE '^5/5 checks passed$$' /tmp/kaikai-check-basic.out; then \
	  echo "test-check FAIL — missing '5/5 checks passed' summary"; \
	  cat /tmp/kaikai-check-basic.out; exit 1; \
	fi; \
	KAI_CHECK_SHRINK_ITERS=abc ./bin/kai check examples/stdlib/check_shrinking.kai > /tmp/kaikai-check-shrinking.out 2>&1; \
	if ! grep -q ', shrunk to ' /tmp/kaikai-check-shrinking.out; then \
	  echo "test-check FAIL — a KAI_CHECK_SHRINK_ITERS that is no number turned shrinking off"; \
	  cat /tmp/kaikai-check-shrinking.out; exit 1; \
	fi; \
	./bin/kai check examples/stdlib/check_shrinking.kai > /tmp/kaikai-check-shrinking.out 2>&1; \
	rc=$$?; \
	if [ $$rc -eq 0 ]; then \
	  echo "test-check FAIL — shrinking fixture must exit non-zero (every block fails by design)"; \
	  cat /tmp/kaikai-check-shrinking.out; exit 1; \
	fi; \
	if ! grep -qE '^0/3 checks passed$$' /tmp/kaikai-check-shrinking.out; then \
	  echo "test-check FAIL — shrinking fixture missing '0/3 checks passed' summary"; \
	  cat /tmp/kaikai-check-shrinking.out; exit 1; \
	fi; \
	shrunk=$$(grep -E ', shrunk to ' /tmp/kaikai-check-shrinking.out | wc -l | tr -d ' '); \
	if [ "$$shrunk" -lt 2 ]; then \
	  echo "test-check FAIL — expected >=2 'shrunk to' lines (Int + List), got $$shrunk"; \
	  cat /tmp/kaikai-check-shrinking.out; exit 1; \
	fi; \
	echo "test-check OK — $$matched property blocks passed; shrinking produced $$shrunk minimised counterexamples"

# `kai typecheck` verb smoke. Front-end only: a clean program exits 0 with
# silent streams, a broken one exits non-zero with the same diagnostic a build
# prints (the corpus-wide identity gate is test-check-parity), and the JSON
# report mounts ride the verb. The --holes-json step reuses the clean fixture:
# its convention-pipe dispatch pins that the hole driver sees the build's
# front-end.
test-typecheck: kaic2
	@./bin/kai typecheck examples/typecheck/clean.kai > /tmp/kaikai-typecheck.out 2> /tmp/kaikai-typecheck.err; \
	rc=$$?; \
	if [ $$rc -ne 0 ] || [ -s /tmp/kaikai-typecheck.out ] || [ -s /tmp/kaikai-typecheck.err ]; then \
	  echo "test-typecheck FAIL — clean fixture: rc=$$rc (want 0, silent streams)"; \
	  cat /tmp/kaikai-typecheck.out /tmp/kaikai-typecheck.err; exit 1; \
	fi; \
	neg=examples/negative/type_invariants/arith_string.kai; \
	./bin/kai typecheck $$neg > /dev/null 2> /tmp/kaikai-typecheck-neg.err; \
	rc=$$?; \
	if [ $$rc -eq 0 ]; then \
	  echo "test-typecheck FAIL — negative fixture accepted (want non-zero exit)"; exit 1; \
	fi; \
	if ! grep -qF "$$(head -1 $${neg%.kai}.err.expected)" /tmp/kaikai-typecheck-neg.err; then \
	  echo "test-typecheck FAIL — negative diagnostic missing the golden first line"; \
	  cat /tmp/kaikai-typecheck-neg.err; exit 1; \
	fi; \
	mono_neg=examples/negative/protocols/bound_imported_fn/main.kai; \
	./bin/kai typecheck $$mono_neg > /dev/null 2> /tmp/kaikai-typecheck-mono.err \
	  && { echo "test-typecheck FAIL — a bound violated at a mono instantiation was accepted"; exit 1; }; \
	grep -qF "$$(head -1 $${mono_neg%.kai}.err.expected)" /tmp/kaikai-typecheck-mono.err \
	  || { echo "test-typecheck FAIL — mono-time diagnostic differs from the build's"; cat /tmp/kaikai-typecheck-mono.err; exit 1; }; \
	./bin/kai typecheck examples/multi-module/bound_impl_other_module/main.kai \
	  || { echo "test-typecheck FAIL — bound satisfied by an impl in another module was rejected"; exit 1; }; \
	./bin/kai typecheck examples/typecheck/clean.kai --diags-json > /tmp/kaikai-typecheck-dj.out 2>&1 \
	  && grep -q '"diagnostics": \[\]' /tmp/kaikai-typecheck-dj.out \
	  || { echo "test-typecheck FAIL — --diags-json mount broken"; cat /tmp/kaikai-typecheck-dj.out; exit 1; }; \
	./bin/kai typecheck examples/typecheck/clean.kai --holes-json > /tmp/kaikai-typecheck-hj.out 2>&1 \
	  && grep -q '^\[\]$$' /tmp/kaikai-typecheck-hj.out \
	  || { echo "test-typecheck FAIL — --holes-json mount broken"; cat /tmp/kaikai-typecheck-hj.out; exit 1; }; \
	eff=examples/typecheck/effects_file.kai; \
	./bin/kai typecheck $$eff --effects-json > /tmp/kaikai-typecheck-ej.out 2>&1 \
	  && python3 scripts/effects_json_files.py /tmp/kaikai-typecheck-ej.out $$eff > /tmp/kaikai-typecheck-ej.got \
	  && diff $${eff%.kai}.out.expected /tmp/kaikai-typecheck-ej.got \
	  || { echo "test-typecheck FAIL — --effects-json records must name their file"; head -c 2000 /tmp/kaikai-typecheck-ej.out; exit 1; }; \
	echo "test-typecheck OK — clean exit 0, negative rejected with build-identical diagnostic, JSON mounts live"

# Check-vs-build diagnostic identity: every compile-time negative fixture must
# be rejected by `kaic2 --check` with the same exit code and byte-identical
# stderr as a full build.
test-check-parity: kaic2
	@./tools/test-check-parity.sh

# `--library-mode` regression. Each fixture under examples/library_mode/ embeds
# `# @probe <kind> L:C` markers; kaic2 emits a single JSON object per file with
# the resolved type / def / enclosing-node answer for each probe. A diff against
# `.out.expected` pins the JSON byte-for-byte so regressions in the typer
# (positions drift, ty_to_string format changes, lower passes lose source spans)
# fail this gate before they reach the LSP downstream.
test-library-mode: kaic2
	@set -e; \
	root=$$(pwd); \
	cd "$$root"; \
	for fx in type_at_basic def_at_basic \
	          def_at_local_basic def_at_local_shadow \
	          def_at_param_basic def_at_param_shadow \
	          def_at_pattern_list def_at_pattern_variant \
	          def_at_pattern_record def_at_pattern_shadow \
	          def_at_pattern_as def_at_closure_capture \
	          def_at_nested_let def_at_match_arm \
	          def_at_lambda_param symbols_root_only symbols_protocol \
	          symbols_axiom sig_at_nested_forms; do \
	  src="examples/library_mode/$$fx.kai"; \
	  exp="examples/library_mode/$$fx.out.expected"; \
	  out=$$(mktemp); \
	  "$$root/stage2/kaic2" $(EDITION_FLAG) --library-mode "$$src" > "$$out" 2>/dev/null \
	    || { echo "library-mode $$fx FAIL (kaic2 exit)"; rm -f "$$out"; exit 1; }; \
	  diff -q "$$exp" "$$out" > /dev/null \
	    || { echo "library-mode $$fx DIFF"; diff "$$exp" "$$out"; rm -f "$$out"; exit 1; }; \
	  rm -f "$$out"; \
	  echo "library-mode $$fx OK"; \
	done; \
	src="examples/library_mode/def_at_imports.kai"; \
	exp="examples/library_mode/def_at_imports.out.expected"; \
	out=$$(mktemp); \
	"$$root/stage2/kaic2" $(EDITION_FLAG) --path examples/library_mode --library-mode "$$src" > "$$out" 2>/dev/null \
	  || { echo "library-mode def_at_imports FAIL (kaic2 exit)"; rm -f "$$out"; exit 1; }; \
	sed "s|$$root/||g" "$$out" > "$$out.rel" && mv "$$out.rel" "$$out"; \
	diff -q "$$exp" "$$out" > /dev/null \
	  || { echo "library-mode def_at_imports DIFF"; diff "$$exp" "$$out"; rm -f "$$out"; exit 1; }; \
	rm -f "$$out"; \
	echo "library-mode def_at_imports OK"

# LSP smoke gate. Builds tools/kai-lsp (a kaikai package) against the
# freshly built kaic2, then drives it through the scripted JSON-RPC
# sessions in examples/lsp/ (hover, completion, goto-def, diagnostics
# push, document symbols, signature help, hole diagnostics). Needs
# python3 (stdlib only, no pip). The drivers' exit-2 "binary missing"
# escape cannot fire here — the recipe builds the binary first — so
# every non-zero exit is a failure.
test-lsp: kaic2
	@set -e; \
	root=$$(pwd); \
	( cd tools/kai-lsp && "$$root/bin/kai" build . --backend=c > /dev/null ); \
	for drv in examples/lsp/*.lsp.py; do \
	  out=$$(mktemp); \
	  python3 "$$drv" > "$$out" 2>&1 \
	    || { echo "lsp $$drv FAIL"; cat "$$out"; rm -f "$$out"; exit 1; }; \
	  rm -f "$$out"; \
	  echo "lsp $$(basename $$drv .lsp.py) OK"; \
	done

# The native paths compile a copy of the entry file, so a diagnostic
# attributed to the entry must still name the user's source and not the
# copy — and a failed native compile must report it once, not
# once per fallback.
test-native-diag-path: kaic2
	@./tests/native_diag_path.sh

# A compile error prints Build FAILED and leaves `kai watch` waiting for
# the next save, rather than ending the session with it.
test-watch-survives-error: kaic2
	@./tests/watch_survives_error.sh

# `--diags-json` goldens. Each examples/library_mode/diags_*.kai is a
# deliberately broken source whose JSON document is diffed against its
# .diags.expected, pinning the shape and wording LSP consumers read.
test-diagnostics-collected: kaic2
	@set -e; \
	root=$$(pwd); \
	cd "$$root"; \
	for fx in diags_t1_type_mismatch diags_t2_non_exhaustive \
	          diags_t3_unbound_name diags_t4_wrong_arity \
	          diags_t5_missing_effect diags_multiple_errors \
	          diags_mono_bound diags_t3_pipe_cut \
	          diags_pattern_missing_module; do \
	  src="examples/library_mode/$$fx.kai"; \
	  exp="examples/library_mode/$$fx.diags.expected"; \
	  out=$$(mktemp); \
	  "$$root/stage2/kaic2" $(EDITION_FLAG) --diags-json "$$src" > "$$out" 2>/dev/null \
	    || { echo "diags-collected $$fx FAIL (kaic2 exit)"; rm -f "$$out"; exit 1; }; \
	  diff -q "$$exp" "$$out" > /dev/null \
	    || { echo "diags-collected $$fx DIFF"; diff "$$exp" "$$out"; rm -f "$$out"; exit 1; }; \
	  rm -f "$$out"; \
	  echo "diags-collected $$fx OK"; \
	done

# Negative-space test suite. Every fixture under examples/negative/** must be
# rejected by kaic2 (non-zero exit) AND must surface the expected diagnostic
# substring stored in the sibling `.err.expected` golden: positive tests alone
# cannot show that a contract is enforced.
test-negative: kaic2
	@./tools/test-negative.sh

# Validate every stdlib module compiles cleanly when loaded.
# stdlib is normally pulled into user programs via core auto-load or
# `import`, both of which route the file through `expand_imports`.
# The same-module name-collision validators (`validate_fn_name_collisions_decls`
# et al.) now run inside `load_prelude` and `resolve_module` (per-
# module, before the decls join the global stream), so a duplicate
# `fn foo` (or `type T`, `effect E`, `const N`, `axiom A`) inside a
# stdlib file is caught at load time — wherever the module is loaded
# from.
#
# This target exercises that gate. For every `stdlib/**/*.kai` we
# build a one-line trampoline `import <mod>` `fn main() = 0` and
# compile it; the act of importing forces kaic2 to parse and
# validate the module. Any failure (validator rejection, parse
# error, type error) is reported per-module and the target exits
# non-zero. Belongs in tier1 so stdlib drift cannot land via PR
# without surfacing.
test-stdlib-modules: kaic2
	@./tools/test-stdlib-modules.sh

.PHONY: test-stdlib-values test-core-text test-http-redirects
KAI_TEST_DRIVER ?= $(CURDIR)/bin/kai
KAI_TEST_BACKEND ?= c

test-http-redirects: bin/kai
	KAI_TEST_DRIVER="$(KAI_TEST_DRIVER)" KAI_TEST_BACKEND="$(KAI_TEST_BACKEND)" python3 tests/http_redirects.py
	KAI_STDLIB="$(CURDIR)/stdlib" "$(KAI_TEST_DRIVER)" test --backend=$(KAI_TEST_BACKEND) stdlib/net/http.kai

# The `test` blocks of every tests/stdlib/*_test.kai, built as one binary.
# TIER1_LIGHT_OPT sets the C level, so the daily run optimises these too.
test-stdlib-values: export KAI_C_OPT = $(patsubst -O%,%,$(TIER1_LIGHT_OPT))
test-stdlib-values: bin/kai
	KAI_STDLIB="$(CURDIR)/stdlib" "$(KAI_TEST_DRIVER)" test --backend=$(KAI_TEST_BACKEND) tests/stdlib

test-core-text: bin/kai
	KAI_TEST_DRIVER="$(KAI_TEST_DRIVER)" KAI_TEST_BACKEND="$(KAI_TEST_BACKEND)" tools/test-core-modules.sh
	KAI_STDLIB="$(CURDIR)/stdlib" "$(KAI_TEST_DRIVER)" check --backend=c tests/stdlib/core_text_properties_test.kai

# Differential independence oracle: proves core's typecheck is byte-identical
# with and without an adversarial user file — the soundness gate behind reusing
# a typechecked stdlib TyEnv. RED if a user `protocol` or root fn shifts (or
# breaks) core's typed AST. Belongs in tier1: a contaminated core typecheck is
# silent incorrectness, so it must not land via PR.
test-independence-oracle: kaic2
	@$(MAKE) -C stage2 test-independence-oracle

# Package-mode harness. The compiler's self-host never exercises
# kaikai-as-a-package — stdlib lives flat under `stdlib/`, not behind manifests
# — so this covers the package-manager surface (manifest discovery, kai-pkg
# paths, transitive imports, cross-package effects, auto-install) and the
# driver-level checks.
test-packages: kaic2
	@tools/test-packages.sh
	@tests/kai_pkg.sh

# Edition-selection surface: per-edition behaviour, repo-EDITION
# fallback, unknown-edition diagnostic.
test-editions: kaic2
	@tools/test-editions.sh

# ASAN+UBSan memory-safety gate. Rebuilds the demos/ probe set with
# `-fsanitize=address,undefined` and runs each binary; fails on any
# sanitizer diagnostic or if the demos baseline regresses under
# instrumentation. Apple clang lacks LSAN support, so leak detection
# stays disabled (`detect_leaks=0`) for portability with the Linux
# runner; if a leak ratchet ever becomes useful, gate it separately
# on Linux.
#
# CI runs the three shards as parallel jobs (the tier1-asan job in
# tier1.yml) on the shared kaic2 build, so the split point balances the
# legs around the demos block. Each shard's legs run under `make -j`:
# every leg writes its own build/ files, and the core cache is warmed
# before the fan-out. Locally `make tier1-asan` runs the shards in
# sequence.
TIER1_ASAN_JOBS ?= 4
TIER1_ASAN_LEGS_A := \
	test-mn-sigaltstack-asan \
	test-segment-runtime-asan \
	test-segment-handles-asan \
	test-segment-switch-asan \
	test-namespace-collisions-asan \
	test-trace-asan \
	test-runtime-shadow-asan \
	test-signal-trap-asan \
	test-log-asan \
	test-trap-exit-cancel-asan \
	test-cancelled-waits-asan \
	test-monitor-ref-asan \
	test-process-basic-asan \
	test-perceus-issue82-asan \
	test-ffi-extern-c-asan \
	test-perceus-issue118-asan \
	test-perceus-issue298-asan \
	test-perceus-issue350-asan \
	test-perceus-trmc-spread-asan
TIER1_ASAN_LEGS_B := \
	test-perceus-asan \
	test-cancel-clause-ubsan \
	test-perceus-issue703-asan \
	test-issue-779-asan \
	test-exit-report-asan \
	test-root-reaps-children-asan \
	test-perceus-enum-slot-asan \
	test-perceus-int-cache-asan \
	test-int-field-inline-asan \
	test-perceus-nested-reuse-asan \
	test-match-pbind-catchall-asan \
	test-http-client-asan \
	test-stdlib-crypto-asan \
	test-stdlib-regex-predicate-asan \
	test-env-mutate-asan \
	test-securerandom-asan \
	test-perceus-1151-vec-push-growth-asan \
	test-perceus-1153-modcall-linear-asan \
	test-perceus-1150-vec-surface-asan \
	test-perceus-1180-range-lazy-asan \
	test-seq-asan \
	test-perceus-1295-borrow-slot-nested-arg-asan \
	test-perceus-1303-single-use-branch-leak-asan \
	test-perceus-1315-borrowed-match-release-asan \
	test-perceus-1328-selftail-borrowed-local-asan \
	test-issue-1331-op-arg-release-asan \
	test-perceus-1355-closure-temp-release-asan \
	test-perceus-1324-char-binder-goto-asan \
	test-perceus-1395-char-param-raw-asan \
	test-issue-1394-byte-box-asan \
	test-perceus-1410-byte-raw-ops-asan \
	test-perceus-1457-fixed-raw-ops-asan \
	test-perceus-1637-int-wrap-ops-asan \
	test-perceus-1464-fixed-raw-ops-asan \
	test-issue-1331-borrowed-op-arg-asan \
	test-perceus-1758-cond-exit-drop-asan \
	test-perceus-1765-binop-base-tail-asan \
	test-perceus-1768-move-gate-positions-asan \
	test-perceus-1770-arm-birth-leak-asan
TIER1_ASAN_LEGS_C := \
	test-perceus-1784-variant-rebuild-asan \
	test-perceus-1786-record-rebuild-asan \
	test-perceus-1791-arm-use-scope-asan \
	test-perceus-1302-tcrec-goto-drops-asan \
	test-perceus-1635-goto-move-collision-asan \
	test-perceus-1801-capability-param-asan \
	test-perceus-1803-op-arg-free-asan \
	test-perceus-1902-block-let-move-asan \
	test-perceus-2032-bang-operand-use-asan \
	test-perceus-owned-scope-unused-param-asan \
	test-perceus-block-let-unused-alias-asan \
	test-perceus-closure-capture-tail-asan \
	test-perceus-borrow-homonym-asan \
	test-perceus-closure-capture-selftail-asan \
	test-perceus-switch-scrutinee-selftail-asan \
	test-perceus-arm-branch-read-asan \
	test-perceus-read-identity-asan \
	test-perceus-trmc-step-ledger-asan \
	test-perceus-borrow-own-asan \
	test-perceus-spread-consumes-asan \
	test-perceus-reuse-nested-rebuild-asan \
	test-perceus-reuse-untaken-slot-asan \
	test-perceus-branch-param-selftail-asan \
	test-perceus-trmc-raw-operand-drop-asan \
	test-perceus-pipe-borrowed-slot-alignment-asan \
	test-trmc-slot-forms-asan \
	test-string-inline-asan \
	test-kai-builtins-asan

tier1-asan: tier1-asan-a tier1-asan-b tier1-asan-c

tier1-asan-a: kaic2 test-arena
	@ASAN_OPTIONS="abort_on_error=0:halt_on_error=1:detect_leaks=0" \
	 UBSAN_OPTIONS="halt_on_error=1:print_stacktrace=1" \
	 $(MAKE) -C demos -j$(TIER1_ASAN_JOBS) verify \
	    CFLAGS="-std=c99 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -Wno-unused-function -Wno-unused-variable" \
	    > /tmp/kaikai-tier1-asan.log 2>&1; \
	hits=$$(grep -lE 'AddressSanitizer|UndefinedBehaviorSanitizer|runtime error:' demos/build/*.err 2>/dev/null | wc -l | tr -d ' '); \
	if [ "$$hits" != "0" ]; then \
	  echo "tier1-asan FAIL — sanitizer diagnostics in $$hits demo(s):"; \
	  grep -lE 'AddressSanitizer|UndefinedBehaviorSanitizer|runtime error:' demos/build/*.err; \
	  echo "see /tmp/kaikai-tier1-asan.log for full kaic2 / cc output"; \
	  exit 1; \
	fi; \
	expected=$${BASELINE:-$$(cat demos/baseline.txt 2>/dev/null || echo 0)}; \
	got=$$(cat demos/build/*.status 2>/dev/null | grep -cE '^(OK|PASS)'); \
	if [ "$$got" -lt "$$expected" ]; then \
	  echo "tier1-asan FAIL — demos baseline regressed under ASAN: $$got < $$expected"; \
	  echo "see /tmp/kaikai-tier1-asan.log for per-demo status"; \
	  exit 1; \
	fi; \
	echo "tier1-asan OK — $$got/$$expected demos pass under ASAN+UBSan, no sanitizer diagnostics"
	@$(MAKE) -C stage2 core-cache-warm
	@$(MAKE) -C stage2 -j$(TIER1_ASAN_JOBS) $(TIER1_ASAN_LEGS_A)
	@echo "tier1-asan-a OK — $(words $(TIER1_ASAN_LEGS_A)) fixture legs pass under ASAN+UBSan"

tier1-asan-b: kaic2
	@$(MAKE) -C stage2 core-cache-warm
	@$(MAKE) -C stage2 -j$(TIER1_ASAN_JOBS) $(TIER1_ASAN_LEGS_B)
	@echo "tier1-asan-b OK — $(words $(TIER1_ASAN_LEGS_B)) fixture legs pass under ASAN+UBSan"

tier1-asan-c: kaic2
	@$(MAKE) -C stage2 core-cache-warm
	@$(MAKE) -C stage2 -j$(TIER1_ASAN_JOBS) $(TIER1_ASAN_LEGS_C)
	@echo "tier1-asan-c OK — $(words $(TIER1_ASAN_LEGS_C)) fixture legs pass under ASAN+UBSan"

# Backend-parity: build every entry-point fixture under the documented
# example dirs + demos with the native backend AND the C-direct oracle,
# run, diff stdout + exit code. This is the same gate the tier1-native
# CI workflow runs (with NATIVE_PARITY_RATCHET=1 to forbid new gaps); the
# llvm-text backend it once also covered was removed. Local convenience
# target — not invoked from `tier1` because the cost (~15-30 min) does
# not belong on every PR locally. SKIPs when kaic2 lacks libLLVM (build
# it with `make -C stage2 KAI_LLVM=1`).
#
# The rebuild is NOT a declared prerequisite. `stage2/Makefile` auto-detects
# KAI_LLVM from llvm-config on PATH, and a keg-only LLVM (Homebrew's default)
# is off PATH — so a plain prerequisite relinks an existing native kaic2 as
# C-only, and the harness then SKIPs (exit 0) on the very capability the
# rebuild just removed. Probing first keeps the C-only SKIP intact while
# making a silent downgrade impossible.
tier1-backend-parity: bin/kai
	@bash tools/parity-preserve-native.sh
	@TARGET_BACKEND=native ORACLE_BACKEND=c NATIVE_PARITY_RATCHET=1 tools/test-backend-parity.sh

# Tier 2: daily / nightly — the slowest tier. Runs once a day on `main` HEAD,
# not per-PR. If it fails, `main` stays unbroken (Tier 0/1 gated every
# commit) but a diagnostic opens a lane the next morning.
#
# `tier1-asan` and `tier1-backend-parity` are deliberately NOT here: both run
# path-gated on PRs. `selfhost` is here rather than on the PR path: the native
# half of the byte-identity gate already runs per-PR in tier1-native, and the
# C half costs two whole compiler generations.
#
# CI splits `daily` across parallel jobs (.github/workflows/daily.yml): the
# tier1 shards, `tier1-unsharded`, `daily-tail`, and `edit-cost`, the only one
# with a native kaic2. A phase added here or to `tier1` needs an owner among them.
daily: tier1 daily-tail test-edit-cost
	@echo "daily OK — tier1 + C selfhost + stress fixtures + coverage probe + BinSerialize budget + large-package test cost + edit cost + copy policies"

# The whole corpus with no copies of generic functions, the default and every copy.
.PHONY: copy-policies-full
copy-policies-full: kaic2
	@$(MAKE) -C stage2 copy-policies-full

.PHONY: unit-edits-full
unit-edits-full: kaic2
	@$(MAKE) -C stage2 unit-edits-full

daily-tail: selfhost stress-fixtures coverage-probe test-binserialize-budget test-pkg-cost copy-policies-full unit-edits-full
	@echo "daily-tail OK — C selfhost + stress fixtures + coverage probe + BinSerialize budget + large-package test cost + copy policies"

# The `tier1` prerequisites that no tier1-shard-N runs.
tier1-unsharded: demos-no-regression test-stage0 test-stage1 test-demos test-multi-module test-import-stdlib test-import-prelude-dedup test-import-qualified-record test-migrate test-mn-determinism test-runtime-global-audit rc-leak-gate
	@echo "tier1-unsharded OK — demos baseline + stage0/stage1 tests + phase4 demos + multi-module/import probes + migrate + M:N determinism + runtime-global audit + Perceus RC leak ledger"

# Stress fixtures: patterns the per-feature suite does not exercise —
# scrutinee-reuse RC (interp_recursive_walk) and polymorphic flow-through
# (m4c_flow_through). Hard gates: a failure here fails the daily.
stress-fixtures: kaic2
	@set -e; \
	for f in examples/effects/interp_recursive_walk.kai \
	         examples/effects/m4c_flow_through.kai; do \
	  name=$$(basename $$f .kai); \
	  stage2/kaic2 $(EDITION_FLAG) $$f > /tmp/stress-$$name.c 2> /tmp/stress-$$name.err \
	    || { echo "stress FAIL $$name (kaic2 errored)"; cat /tmp/stress-$$name.err; exit 1; }; \
	  cc -std=c99 -I stage2 -I stage0 /tmp/stress-$$name.c -o /tmp/stress-$$name -lm 2>> /tmp/stress-$$name.err \
	    || { echo "stress FAIL $$name (cc errored)"; cat /tmp/stress-$$name.err; exit 1; }; \
	  /tmp/stress-$$name > /tmp/stress-$$name.out 2>&1 \
	    && echo "stress OK $$name" \
	    || { echo "stress FAIL $$name (binary exit non-zero)"; cat /tmp/stress-$$name.out; exit 1; }; \
	done

# Cold native builds under CPU load with the default pool: a defect in the
# per-unit emit shows as an occasional failure, never in a quiet single build.
stress-units-pool: bin/kai
	@sh examples/cache/stress_units_cold_pool.sh

# Coverage probe: every section of the runtime / language docs has a
# fixture; if not, alarm. Implemented as a shell script so it can run
# in CI without depending on the kaikai compiler itself.
coverage-probe:
	@./tools/coverage-probe.sh

# BinSerialize perf gate. Wall-time ceiling over 100 decodes of a 500-node /
# ~40 KB payload. Tier 2 (not Tier 1) because perf telemetry belongs at daily
# cadence, not per-PR. Ceiling and rationale live in
# tools/binserialize-budget.txt. Guards against an O(N) shape on the decode path
# that the round-trip correctness tests would not catch.
test-binserialize-budget: kaic2
	@tools/binserialize-budget-gate.sh

# LLVM static prep lives in its own file so a root Makefile edit never
# names a new prebuilt libLLVM asset — see the header there.
include mk/llvm.mk
