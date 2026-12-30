#!/usr/bin/env python3
"""Each gate here is shown the defect it exists to catch, and must fail.

A gate that cannot fail reads as coverage. A case copies the gate into a
scratch tree, stands stubs in for the compiler, and runs it twice where it can:
over a healthy subject (it must pass) and over a broken one (it must fail, and
say why). No compiler is built or run, so the whole file takes seconds.

Usage: gates_fire.py [<case name>...]
"""
import importlib.util
import os
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CASES = []


def case(fn):
    CASES.append(fn)
    return fn


def read(path):
    with open(os.path.join(ROOT, path), errors="replace") as f:
        return f.read()


class Tree:
    """A scratch copy of a few files of the repo, plus stubs."""

    def __init__(self, root, *paths):
        self.root = root
        for p in paths:
            self.copy(p)

    def path(self, p):
        return os.path.join(self.root, p)

    def copy(self, p):
        src, dst = os.path.join(ROOT, p), self.path(p)
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        shutil.copytree(src, dst) if os.path.isdir(src) else shutil.copy2(src, dst)

    def write(self, p, text, append=False):
        os.makedirs(os.path.dirname(self.path(p)), exist_ok=True)
        with open(self.path(p), "a" if append else "w") as f:
            f.write(text)

    def stub(self, p, body):
        self.write(p, "#!/bin/sh\n" + body)
        os.chmod(self.path(p), 0o755)

    def run(self, *cmd, cwd=".", **env):
        env = {**os.environ, "PATH": self.path("shim") + ":" + os.environ["PATH"], **env}
        for k in ("KAI_LLVM", "MAKEFLAGS", "MAKELEVEL"):
            env.pop(k, None)
        r = subprocess.run(cmd, cwd=self.path(cwd), env=env, capture_output=True, text=True, timeout=120)
        return r.returncode, r.stdout + r.stderr


def passes(result, what):
    rc, out = result
    assert rc == 0, f"{what}: the gate fails (exit {rc}) on a healthy subject:\n{out}"


def fails(result, what, needle):
    rc, out = result
    assert rc != 0, f"{what}: the gate passes over the defect:\n{out}"
    assert needle in out, f"{what}: the gate fails without saying '{needle}':\n{out}"


def recipe(makefile, target):
    """A makefile holding one target of ours, without its prerequisites."""
    m = re.search(rf"(?m)^{re.escape(target)}:.*\n((?:\t.*\n)+)", read(makefile))
    assert m, f"{makefile} defines no {target}"
    return f"{target}:\n{m.group(1)}"


def step_regex(workflow, step_id):
    """The path filter that a workflow's scope step feeds to `grep -E`."""
    body = read(f".github/workflows/{workflow}").split(f"id: {step_id}\n", 1)[1]
    return re.compile(re.search(r"grep -q?E '([^']+)'", body).group(1))


def job(workflow, name):
    return re.search(rf"(?ms)^  {name}:\n(.*?)(?=^  [\w-]+:\n|\Z)", read(f".github/workflows/{workflow}")).group(1)


@case
def canonical_aliases_keeps_the_audit_status(tmp):
    t = Tree(tmp, "tools/audit-canonical-aliases.sh", "stdlib")
    t.write("Makefile", recipe("Makefile", "test-canonical-aliases"))
    passes(t.run("make", "test-canonical-aliases"), "canonical aliases")
    t.write("stdlib/collections/set.kai", "\npub fn set_foo() : Int = 0\n", append=True)
    fails(t.run("make", "test-canonical-aliases"), "a legacy-only alias", "set.foo")


@case
def cost_ab_runs_when_a_compiler_was_not_built(_tmp):
    text = job("tier1.yml", "cost-ab")
    condition = re.search(r"(?m)^    if: (.*)$", text).group(1)
    assert "!cancelled()" in condition, "cost-ab is skipped, and so satisfied, when a job it needs fails"
    first = re.search(r"(?ms)^    steps:\n(.*?)^      - uses:", text).group(1)
    for needed in re.search(r"needs: \[(.*)\]", text).group(1).split(", "):
        assert f"needs.{needed}.result" in first, f"cost-ab does not check that {needed} succeeded"


@case
def path_filters_reach_the_split_files(_tmp):
    reached = {
        ("tier1-native.yml", "rcdet"): ("stage2/runtime.h", "stage2/runtime/ctors.h", "stage2/compiler/kir_lower.kai", "stage2/compiler/kir_c_ops.kai"),
        ("tier1-native.yml", "nscol"): ("stage2/compiler/copy_inst.kai", "stage2/compiler/shared_copy.kai", "stage2/compiler/driver_emit.kai", "stage2/runtime/ctors.h", "stage2/compiler/kir_c_ops.kai"),
        ("tier1-native.yml", "wasm"): ("examples/web/hello.kai", "examples/wasi/run/exit_status.kai", "tools/lib/corpus.sh"),
        ("tier1.yml", "wasm"): ("stage2/wasi/switch.wat", "examples/web/web_frames.kai", "tools/kai/cli_wasi.kai", "tools/lib/corpus.sh"),
        ("tier1.yml", "web"): ("stage2/web/kai_host.mjs", "examples/web_js_pkg/main.kai", "tools/kai/cli_wasm.kai"),
    }
    scheduled = {("tier1-native.yml", "wasm"), ("tier1.yml", "wasm"), ("tier1.yml", "web")}
    for (workflow, step), files in reached.items():
        rx = step_regex(workflow, step)
        for f in files:
            assert rx.search(f), f"{workflow} step {step} does not run for {f}"
        assert not rx.search("docs/design.md"), f"{workflow} step {step} runs for any file"
        if (workflow, step) in scheduled:
            for f in ("stage2/runtime.h", "stage2/runtime/ctors.h", "stage2/compiler/kir_lower.kai", "stage2/llvm/llvm_emit.h", "stdlib/core/list.kai"):
                assert not rx.search(f), f"{workflow} step {step} runs on a pull request for {f}"


@case
def deep_corpus_deadline_fits_its_job(_tmp):
    text = job("tier1-mn-corpus.yml", "mn-corpus-shard")
    deep, light = map(int, re.search(r"timeout-minutes: \$\{\{ inputs\.artifact == '' && (\d+) \|\| (\d+) \}\}", text).groups())
    deadlines = [int(d) for d in re.findall(r"deadline=(\d+)", text)]
    assert deadlines[0] < deep * 60 and deadlines[1] < light * 60, f"deadlines {deadlines}s do not fit {deep} and {light} min"


@case
def c_half_of_the_mn_corpus_runs_nightly_and_is_reported(_tmp):
    step = job("tier1-mn-corpus.yml", "mn-corpus-shard")
    deep, called = re.search(r'(?s)if \[ "\$DEEP" = "true" \]; then(.*?)\n +else\n(.*?)\n +fi', step).groups()
    assert 'MN_CORPUS_BACKENDS="c native"' in deep, "the nightly run does not walk both backends"
    assert "MN_CORPUS_BACKENDS=native " in called, "a called run does not walk the native backend alone"
    watched = re.search(r"workflows: \[(.*)\]", read(".github/workflows/main-full-notify.yml")).group(1).split(", ")
    for path in ("tier1.yml", "tier1-native.yml", "tier1-mn-corpus.yml", "rc-native-census.yml"):
        name = re.search(r"(?m)^name: (.*)$", read(f".github/workflows/{path}")).group(1)
        assert name in watched, f"nobody hears a red scheduled run of {name}"


@case
def native_modular_selfhost_builds_natively_or_fails(tmp):
    t = Tree(tmp)
    names = "modular-selfhost-bin-c modular-selfhost-bin-native"
    rule = recipe("stage2/Makefile", names).replace(":\n", ": modular-selfhost-bin-%:\n", 1)
    t.write("stage2/Makefile", f"COMPILER_DEFS := -DKAI_LLVM_BRIDGE\n{rule}")
    t.write("stage2/build/.keep", "")
    link = 'echo : > "$4" && chmod +x "$4"\n'
    macros = 'case "$KAI_BACKEND $CFLAGS" in c*) ;; *-DKAI_*) echo "bitcode macros differ" >&2; exit 1 ;; esac\n'
    t.stub("bin/kai", macros + link)
    for backend in ("c", "native"):
        passes(t.run("make", f"modular-selfhost-bin-{backend}", cwd="stage2"), f"modular selfhost, {backend}")
    # A kai without libLLVM falls back to C unless the backend is asked for by name.
    t.stub("bin/kai", '[ "$KAI_BACKEND" != native ] || { echo "no native backend" >&2; exit 2; }\n' + link)
    fails(t.run("make", "modular-selfhost-bin-native", cwd="stage2"), "a C-only kaic2", "no native backend")


@case
def doc_blocks_failure_is_filed_after_a_timeout(_tmp):
    text = job("doc-blocks-main.yml", "file-failure")
    assert "needs: doc-blocks" in text and "needs.doc-blocks.result != 'success'" in text


@case
def evidence_frame_sees_the_walk(tmp):
    t = Tree(tmp, "tools/evidence-frame-gate.sh", "EDITION")
    push = 'kaix_evidence_push_with_jmp_l(&n, KAI_EFF("as#Cell__two_instances_through_call"));'
    walk = '{ const char *eff_ = KAI_EFF("Cell__two_instances_through_call"); void *n = kaix_evidence_require(kaix_evidence_lookup_node_l(eff_), eff_); }'
    gate = ("sh", "tools/evidence-frame-gate.sh")
    t.stub("stage2/kaic2", f"echo '{push}'\n")
    passes(t.run(*gate), "evidence frame")
    t.stub("stage2/kaic2", f"echo '{push}'\necho '{walk}'\n")
    fails(t.run(*gate), "a by-name walk", "by-name walk")
    t.stub("stage2/kaic2", f"echo '{push}'\necho 'kaix_evidence_lookup_node_by_id((KaiHandlerId) 1);'\n")
    fails(t.run(*gate), "a by-id lookup", "by-id lookup")
    t.stub("stage2/kaic2", "echo 'int main(void) { return 0; }'\n")
    fails(t.run(*gate), "a renamed label", "never names")


@case
def codegen_quality_measures_or_fails(tmp):
    t = Tree(tmp, "tools/native-cgen-quality-gate.sh")
    t.stub("bin/kai", "exit 0\n")
    arm = os.uname().machine in ("arm64", "aarch64")
    spill, plain = ("ldr x0, [sp]", "add x0, x1, x2") if arm else ("mov 8(%rsp),%rax", "add %rax,%rbx")

    def listing(name, spills):
        head = f"_{name}:" if os.uname().sysname == "Darwin" else f"0000000000001000 <{name}>:"
        body = "\n".join(f"    {spill if i % 10 < spills else plain}" for i in range(200))
        for tool in ("otool", "objdump"):
            t.stub(f"shim/{tool}", f"cat <<'EOF'\n{head}\n{body}\nEOF\n")
        return t.run("sh", "tools/native-cgen-quality-gate.sh", t.path("bin/kai"), t.path("work"))

    passes(listing("kaiu_rb_tree__insert_loop", 1), "codegen quality")
    fails(listing("kaiu_rb_tree__insert_loop", 6), "a spilling loop", "spill ratio")
    fails(listing("renamed_loop", 1), "a missing symbol", "could not isolate")


PARITY = ("tools/test-backend-parity.sh", "tools/lib", "tools/kaic2-native-capable.sh", "tools/fixture-meta.sh")
# `kai build --backend/KAI_BACKEND <src> -o <bin>`: the binary exits with the status its backend's file names.
PARITY_KAI = """here="$(cd "$(dirname "$0")/.." && pwd)"
backend="$KAI_BACKEND"; out=""
while [ $# -gt 0 ]; do case "$1" in -o) out="$2"; shift ;; esac; shift; done
if [ "$backend" = c ] && [ -f "$here/c-broken" ]; then
  [ -f "$here/c-built" ] && exit 1
  : > "$here/c-built"
fi
printf '#!/bin/sh\\necho same\\nexit %s\\n' "$(cat "$here/exit-$backend")" > "$out"
chmod +x "$out"
"""


@case
def parity_ratchet_keeps_exit_codes(tmp):
    t = Tree(tmp, *PARITY)
    t.stub("bin/kai", PARITY_KAI)
    t.stub("stage2/kaic2", "echo some-tag\n")
    t.write("examples/x/one.kai", "fn main() = ()\n")
    for f in ("tools/native-parity-baseline.txt", "tools/backend-parity-skips.txt"):
        t.write(f, "# empty\n")
    t.write("exit-c", "0")
    t.write("exit-native", "0")
    gate = ("bash", "tools/test-backend-parity.sh")
    env = {"BACKEND_PARITY_DIRS": "examples/x", "NATIVE_PARITY_RATCHET": "1", "BACKEND_PARITY_JOBS": "1"}
    passes(t.run(*gate, **env), "parity ratchet")
    t.write("exit-native", "1")
    fails(t.run(*gate, **env), "an exit-code regression", "ratchet FAIL")
    t.write("c-broken", "")
    fails(t.run(*gate, **env), "a failure whose oracle stops building", "ratchet FAIL")
    t.stub("bin/kai", "exit 1\n")
    fails(t.run(*gate, **env), "a broken native backend", "FAIL")


# A `kai` whose binaries print a checksum, and whose native build reports `violation`.
PROGEN_KAI = """for a in "$@"; do last=$a; done
printf '#!/bin/sh\\necho checksum=1\\n' > "$last"
chmod +x "$last"
[ -z "$KAI_KIR_VERIFY" ] || [ -e no-report ] || cat violation > "$KAI_KIR_VERIFY"
"""


@case
def progen_diff_reads_the_ownership_check(tmp):
    t = Tree(tmp, "tools/progen-diff.sh", "tools/lib/timeout.sh", "tools/kaic2-native-capable.sh")
    t.stub("bin/kai", PROGEN_KAI)
    t.stub("stage2/kaic2", "echo some-tag\n")
    t.write("tools/progen-diff-skips.txt", "# empty\n")
    t.write("violation", "")
    gate = ("bash", "tools/progen-diff.sh", "1", "1")
    passes(t.run(*gate), "generated programs")
    t.write("violation", "f\tconsume-unowned:drop\tv\n")
    fails(t.run(*gate), "a parameter freed under its owner", "NEW over-release")
    t.write("no-report", "")
    fails(t.run(*gate), "a native build that wrote no report", "NEW over-release")


@case
def native_capability_is_not_health(tmp):
    t = Tree(tmp, "tools/kaic2-native-capable.sh")
    for body, capable in (("echo tag\n", True), ("exit 0\n", False), ("exit 139\n", True)):
        t.stub("stage2/kaic2", body)
        rc, _ = t.run("tools/kaic2-native-capable.sh")
        assert (rc == 0) == capable, f"a kaic2 answering --backend-tag with '{body.strip()}' reads as capable={rc == 0}"


@case
def nohomespell_needs_every_verdict(tmp):
    t = Tree(tmp, "tools/nscol-run.sh")
    t.stub("tests/namespace_matrix_axes.sh", '[ "$1" = c ] && echo one || true\n')
    t.write("examples/namespace-collisions/one/main.kai", "fn main() = ()\n")
    os.makedirs(t.path("stage2/build"))

    def scan(jobs="1", kaic2="true"):
        return t.run("../tools/nscol-run.sh", "nohomespell", "build/log", "--require-all", cwd="stage2",
                     NSCOL_JOBS=jobs, NSCOL_KAIC2=kaic2, NSCOL_CORE_CACHE="", NSCOL_CC="cc", NSCOL_ASAN_CC="cc", NSCOL_LDLIBS="")

    passes(scan(), "nohomespell")
    fails(scan(jobs="bogus"), "lost workers", "no OK verdict for: one")
    t.stub("shim/homespell", "echo 'error: unknown Item__da' >&2\n")
    fails(scan(kaic2="homespell"), "a home-spelled name", "no OK verdict for: one")


@case
def c_probe_reads_the_whole_body(tmp):
    t = Tree(tmp, "tools/c-probe.sh")
    c = "int64_t kaiu_m__loop(void) {{\n    int64_t t0;\n    {}\n    return t0;\n}}\n"
    lacks = ("sh", "tools/c-probe.sh", "lacks", "f.c", "m__loop", r"kaix?_op_add\(")
    t.write("f.c", c.format("t0 = 1;"))
    passes(t.run(*lacks), "c-probe lacks")
    t.write("f.c", c.format("kaix_op_add(a, b);"))
    fails(t.run(*lacks), "a surviving boxed helper", "kaix_op_add")
    t.write("f.c", "int main(void) { return 0; }\n")
    fails(t.run(*lacks), "a function that is gone", "defines no function")


@case
def golden_audit_does_not_guess(_tmp):
    spec = importlib.util.spec_from_file_location("golden_wiring", os.path.join(ROOT, "tools/audit-golden-wiring.py"))
    audit = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(audit)
    corpus = audit.Corpus([f for f in audit.tracked() if audit.is_harness(f)])
    unread = ("examples/modules/zzz_none/main.err.expected", "examples/modules/zzz_none/main.out.expected", "examples/effects/zzz_none.err.expected")
    for g in unread:
        assert not audit.golden_consumed(g, corpus, False), f"{g} exists nowhere, yet the audit says a harness reads it"
    assert audit.golden_consumed("examples/modules/pub_enforced_positive/main.out.expected", corpus, False)


@case
def wiring_audit_sees_every_kind_of_orphan(tmp):
    t = Tree(tmp, "tools/audit-test-wiring.sh")
    t.write("tools/test-wiring-allowlist.txt", "")
    t.write("tools/test-packages.sh", "run_positive known known known/main.out.expected\n")
    t.write(".github/workflows/w.yml", "")
    t.write("stage2/test-registry.txt", "test-a light\ntest-gate-native light\n")
    t.write("stage2/gate-variants.txt", "test-gate-native native examples/x.kai\n")
    t.write("Makefile", "")
    t.write("stage2/Makefile", "test-a:\n\t@echo ok\n")
    t.write("examples/packages/known/kai.toml", "")
    gate = ("bash", "tools/audit-test-wiring.sh")
    passes(t.run(*gate), "test wiring")
    t.write("stage2/Makefile", '\ntest-b:\n\t@echo "test-b OK"\n', append=True)
    fails(t.run(*gate), "a target only its own recipe names", "'test-b'")
    t.write("stage2/gate-variants.txt", "test-c-asan asan examples/x.kai\n", append=True)
    fails(t.run(*gate), "a gate row no pool runs", "'test-c-asan'")
    t.write("examples/packages/zzz_none/check.sh", "")
    fails(t.run(*gate), "a package fixture nobody runs", "zzz_none")


@case
def binserialize_budget_needs_a_run(tmp):
    t = Tree(tmp, "tools/binserialize-budget-gate.sh", "tools/binserialize-budget.txt", "tools/bench-binserialize-roundtrip.kai")

    def bench(body):
        t.stub("bin/kai", f"printf '#!/bin/sh\\n{body}\\n' > \"$4\"; chmod +x \"$4\"\n")
        return t.run("sh", "tools/binserialize-budget-gate.sh")

    passes(bench("exit 0"), "binserialize budget")
    fails(bench("exit 1"), "a crashing benchmark", "did not run to completion")


@case
def wasm_bitcode_failure_is_an_error(tmp):
    t = Tree(tmp, "tools/gen-runtime-bc.sh", "tools/runtime-bc-trim.c")
    for f in ("stage0/runtime_llvm.c", "stage2/runtime.h", "stage2/runtime/a.h", "stage2/llvm/a.h", "sysroot/include/wasm32-wasip1/stdio.h"):
        t.write(f, "")
    t.stub("tools/tls-hoist-gate.sh", "exit 0\n")
    t.stub("trim", 'cp "$1" "$2"\n')
    compile_ok = 'while [ $# -gt 0 ]; do [ "$1" = -o ] && : > "$2"; shift; done\n'
    env = {"CLANG18": t.path("clang"), "LLVM_CONFIG": "/nonexistent", "WASI_SYSROOT": t.path("sysroot"),
           "RUNTIME_BC_TRIM": t.path("trim")}
    t.stub("clang", compile_ok)
    passes(t.run("sh", "tools/gen-runtime-bc.sh", "--force", **env), "runtime bitcode")
    t.stub("clang", 'case "$*" in *--target=wasm32*) echo "wasm compile error" >&2; exit 1 ;; esac\n' + compile_ok)
    fails(t.run("sh", "tools/gen-runtime-bc.sh", "--force", **env), "a wasm compile error", "wasm compile error")


@case
def fmt_pairs_must_test_something(tmp):
    t = Tree(tmp, "tests/fmt_fixtures.sh", "EDITION", "tools/lib/timeout.sh")
    t.stub("stage2/kaic2", 'for a; do :; done\ncat "$a"\n')
    t.write("tests/fmt_fixtures_stable.txt", "")
    os.makedirs(t.path("examples/fmt/width"))
    for side in ("input", "expected"):
        t.write(f"examples/fmt/pair.{side}.kai", "fn main() = ()\n")
    fails(t.run("sh", "tests/fmt_fixtures.sh"), "a pair already canonical", "pair — the input is already canonical")


@case
def light_plan_rejects_a_foreign_shard(_tmp):
    t = Tree(ROOT)
    plan = ("sh", "tools/tier1-light-plan.sh")
    passes(t.run(*plan, "1", "1", "test-a", "test-b"), "light plan")
    fails(t.run(*plan, "2", "1", "test-a", "test-b"), "shard 2 of 1", "not in 1..1")


@case
def trailer_check_needs_its_commits(_tmp):
    t = Tree(ROOT)
    fails(t.run("sh", "tools/check-attribution-trailers.sh", "deadbeef", "cafebabe", PR_BODY=""), "unknown commits", "cannot list the commits")


@case
def cost_ab_refuses_trees_it_would_ignore(_tmp):
    fails(Tree(ROOT).run("bash", "tools/cost-ab.sh", "--base", "HEAD", "--base-tree", "/nonexistent"), "--base with --base-tree", "do not apply")


def bench_tree(tmp, allocated):
    """A tree whose compilers build a program that reports `allocated` cells."""
    t = Tree(tmp, "tools/bench-ab.py", "benchmarks/BASE")
    t.write("benchmarks/group/work.kai", "fn main() : Int = 0\n")
    t.stub("shim/valgrind", 'echo "I refs: 1,000,000" >&2\n')
    version = read("benchmarks/BASE").split("\n")[0]
    for side, cells in (("base", 100000), ("branch", allocated)):
        t.stub(f"{side}/kai", f"""[ "$1" = --version ] && {{ echo "kaikai {version} - stub"; exit 0; }}
for out; do :; done
printf '#!/bin/sh\\necho alloc_total={cells} live_peak=1 >&2\\n' > "$out"
chmod +x "$out"
""")
    return t


@case
def bench_ab_stops_a_five_percent_loss(tmp):
    bench = ("python3", "tools/bench-ab.py", "base/kai", "branch/kai")
    passes(bench_tree(f"{tmp}/same", 100000).run(*bench), "a program that costs the same")
    worse = bench_tree(f"{tmp}/worse", 105000)
    fails(worse.run(*bench), "a program 5% worse", "allocations up by more than 1%")
    worse.write("benchmarks/group/work.bench", "limit: allocations 6\n")
    fails(worse.run(*bench), "a limit raised without a reason", "cannot read")
    worse.write("benchmarks/group/work.bench", "limit: allocations 6 each cell carries its owner\n")
    passes(worse.run(*bench), "a limit raised with its reason")


@case
def bench_base_moves_alone(tmp):
    t = Tree(tmp, "tools/bench-ab.py", "benchmarks/BASE")

    def commit(name):
        for cmd in (("add", "-A"), ("-c", "user.name=t", "-c", "user.email=t@t", "commit", "-qm", name)):
            passes(t.run("git", *cmd), "git")

    def check():
        return t.run("python3", "tools/bench-ab.py", "--check-base-move", "HEAD^", "HEAD")

    passes(t.run("git", "init", "-q"), "git")
    commit("start")
    t.write("benchmarks/BASE", "99.0.0\nPrograms got faster and the gain is to be kept.\n")
    commit("move")
    passes(check(), "a base moved alone, with its reason")
    t.write("benchmarks/BASE", "99.1.0\nPrograms got faster and the gain is to be kept.\n")
    commit("same reason")
    fails(check(), "a base moved with the old reason", "without saying why")
    t.write("benchmarks/BASE", "99.2.0\nAnother reason.\n")
    t.write("stdlib/core/list.kai", "\n")
    commit("with the stdlib")
    fails(check(), "a base moved along with the stdlib", "a change of its own")


@case
def edit_cost_sees_a_cache_that_costs(tmp):
    def built(name, with_cache):
        t = Tree(f"{tmp}/{name}", "tools/edit-cost.py")
        t.stub("bin/kai", f'if [ "${{KAI_CACHE:-1}}" = 0 ]; then sleep 0.2; else sleep {with_cache}; fi\n')
        return t.run("python3", "-I", "tools/edit-cost.py", "--sizes", "small", "--rounds", "2",
                     "--fail-above", "20", ".")

    passes(built("even", 0.2), "a cache that costs nothing")
    fails(built("slow", 0.4), "a default build slower than KAI_CACHE=0", "over the 20.0% limit")


@case
def edit_cost_runs_on_a_native_compiler(_tmp):
    tail = re.search(r"(?m)^daily-tail:(.*)$", read("Makefile")).group(1).split()
    assert "test-edit-cost" not in tail, "daily-tail runs on the C-only kaic2, which cannot make a native build"
    runs = [l for l in job("daily.yml", "edit-cost").splitlines() if "run: make" in l]
    assert any("test-edit-cost" in l for l in runs), "the edit-cost job does not run test-edit-cost"
    assert all("KAI_LLVM=1" in l for l in runs), "the edit-cost job may build a C-only kaic2"


@case
def cost_jobs_reach_their_aggregator(_tmp):
    for workflow, aggregator, measured in (("tier1-native.yml", "tier1-native", "bench-ab"), ("daily.yml", "daily", "cost-ab-release"),
                                             ("daily.yml", "daily", "edit-cost")):
        text = job(workflow, aggregator)
        assert measured in re.search(r"needs: \[(.*)\]", text).group(1).split(", "), f"{aggregator} does not wait for {measured}"
        assert f"needs.{measured}.result" in text, f"{aggregator} does not read the result of {measured}"
    rx = step_regex("tier1-native.yml", "bench")
    for f in ("stage2/compiler/emit_c.kai", "stage2/runtime.h", "stage2/runtime/alloc.h", "stage0/runtime_llvm.c", "stdlib/core/list.kai", "benchmarks/BASE"):
        assert rx.search(f), f"bench-ab does not run for {f}"


@case
def global_audit_reads_attributes(tmp):
    t = Tree(tmp, "tools/runtime-global-audit.sh", "tools/lib", "tools/baselines/runtime-globals", "stage0/runtime.h", "stage0/runtime_llvm.c", "stage2/runtime.h", "stage2/runtime", "stage2/llvm")
    passes(t.run("bash", "tools/runtime-global-audit.sh"), "runtime globals")
    t.write("stage2/runtime.h", "\n__attribute__((weak)) int zzz_racy = 0;\n", append=True)
    fails(t.run("bash", "tools/runtime-global-audit.sh"), "a global behind an attribute", "zzz_racy")


@case
def walker_audit_reports_a_failed_scan(tmp):
    t = Tree(tmp, "tools/walker-catchall-audit.sh", "tools/lib", "tools/baselines/walker-catchall")
    for f in ("ast.kai", "ast_decl.kai"):
        t.write(f"stage2/compiler/{f}", read(f"stage2/compiler/{f}").replace("type Decl", "type Renamed"))
    fails(t.run("bash", "tools/walker-catchall-audit.sh"), "a type with no constructors read", "scan errored")


@case
def unit_text_sees_a_whole_program_number(tmp):
    t = Tree(tmp, "tools/unit-text-gate.py")
    unit = "for u in shapes user; do echo //KAIFILE:x::$u.c; echo \"tag = %s;\"; done\n"
    src = 'src=$(dirname "$2")\n'
    fault = "[ \"$1\" = --check ] && { echo \"  --> faulty.kai:%s:1\"; exit 1; }\n"
    t.stub("steady", src + fault % "3" + unit % "12")
    passes(t.run("python3", "tools/unit-text-gate.py", "./steady"), "unit text")
    t.stub("numbered", src + fault % "3" + unit % "$(ls $src | wc -l)")
    fails(t.run("python3", "tools/unit-text-gate.py", "./numbered"), "a number counted over the program", "shapes.c changes")
    t.stub("peeking", src + fault % "$(wc -c < $src/shapes.kai)" + unit % "12")
    fails(t.run("python3", "tools/unit-text-gate.py", "./peeking"), "a report that reads another body", "the report of")
    t.stub("silent", src + '[ "$1" = --check ] && exit 0\n' + unit % "12")
    fails(t.run("python3", "tools/unit-text-gate.py", "./silent"), "a fault that is not reported", "is not reported")


@case
def copy_policies_see_a_program_that_changes(tmp):
    t = Tree(tmp, "tools/copy-policies.py", "EDITION")
    t.write("stage0/runtime_llvm.c", "int unused;\n")
    t.write("stage2/keep", "")
    t.write("examples/copies/one.kai", "fn main() : Unit = ()\n")
    t.write("examples/copies/one.out.expected", "1\n")
    # The unit is named by its text, as the compiler names one by its content.
    program = (
        'copies=$2; while [ "$1" != --native-obj-dir ]; do shift; done\n'
        'unit="$2/{0}.c"\n'
        'printf \'#include <stdio.h>\\nint main(void) {{ puts("%s"); return 0; }}\\n\' "{0}" > "$unit"\n'
        'echo "$unit"\n'
    )
    t.stub("steady", program.format("1"))
    passes(t.run("python3", "tools/copy-policies.py", "./steady"), "copy policies")
    t.stub("changing", program.format("$copies"))
    fails(t.run("python3", "tools/copy-policies.py", "./changing"), "a program its copies change", "one.kai: --copies")
    t.stub("partial", '[ "$2" = none ] && exit 1\n' + program.format("1"))
    fails(t.run("python3", "tools/copy-policies.py", "./partial"), "a program that needs its copies", "not with --copies none")


@case
def closure_shapes_need_a_parity_summary(tmp):
    t = Tree(tmp, "tools/closure-shape-gen.sh")
    t.stub("tools/test-backend-parity.sh", "echo 'test-backend-parity FAIL — bin/kai not found'\nexit 1\n")
    fails(t.run("bash", "tools/closure-shape-gen.sh"), "a parity harness that died", "never reached its summary")


@case
def matrix_reports_an_unknown_axis_and_goes_on(tmp):
    t = Tree(tmp, "tests/namespace_matrix.sh")
    corpus = "examples/namespace-collisions"
    row = "k\t{}\tp\tshallow: one\t{}\t{}\n"
    t.write("tests/namespace_matrix.tsv", row.format("a", "fa", "nope") + row.format("b", "missing", "c"))
    t.write(f"{corpus}/fa/main.kai", "")
    fails(t.run("bash", "tests/namespace_matrix.sh"), "an unknown axis", "claims 'missing'")


@case
def matrix_status_reads_forbidden_lines(tmp):
    t = Tree(tmp, "tests/namespace_matrix_status.sh")
    d = "examples/namespace-collisions/fa"
    t.write("tests/namespace_matrix.tsv", "k\ta\tp\t-\tfa\tdiag\n")
    t.write(f"{d}/DIAG.expected", "needle\n")
    t.stub("bin/kai", "echo 'needle and leak' >&2\nexit 1\n")
    _, out = t.run("bash", "tests/namespace_matrix_status.sh")
    assert "1/1 cells" in out, out
    t.write(f"{d}/DIAG.forbidden", "leak\n")
    _, out = t.run("bash", "tests/namespace_matrix_status.sh")
    assert "0/1 cells" in out, f"a forbidden line counts as passing:\n{out}"


@case
def web_host_runs_through_a_symlink(tmp):
    if not shutil.which("node"):
        return "node not on PATH"
    t = Tree(tmp, "stage2/web/kai_host.mjs")
    os.symlink(t.path("stage2/web"), t.path("link"))
    for p in ("stage2/web/kai_host.mjs", "link/kai_host.mjs"):
        rc, out = t.run("node", p)
        assert rc == 2 and "usage:" in out, f"node {p} without arguments exits {rc}:\n{out}"


def main():
    wanted = set(sys.argv[1:])
    bad = 0
    for fn in CASES:
        if wanted and fn.__name__ not in wanted:
            continue
        with tempfile.TemporaryDirectory(prefix="gates-fire.") as tmp:
            try:
                skipped = fn(tmp)
            except Exception as e:  # a case that cannot even read its subject has found a change to it
                bad += 1
                print(f"  FAIL {fn.__name__}\n    {type(e).__name__}: " + str(e).replace("\n", "\n    "))
                continue
        print(f"  skip {fn.__name__} ({skipped})" if skipped else f"  ok   {fn.__name__}")
    if bad:
        sys.exit(f"gates_fire: FAIL ({bad} of {len(CASES)} cases)")
    print(f"gates_fire: OK ({len(CASES)} cases)")


if __name__ == "__main__":
    main()
