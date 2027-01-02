#!/usr/bin/env python3
"""bench.py --kai <bin/kai> [--work DIR] [--runs N] [--cases a,b] [--tools ...]

Builds every pair of programs/ with each toolchain, checks that all of them
print the same, times the builds and the binaries and prints three markdown
tables. Wall time is min / median of the runs. Instructions retired come from
one extra run (`/usr/bin/time -l` on macOS, `perf stat` or valgrind on Linux),
and allocations from one more with KAI_TRACE_RC set, so neither adds to the
wall times."""
import argparse, json, os, re, shutil, statistics, subprocess, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
PROGRAMS = os.path.join(HERE, "programs")

# name: (source extension, build command; {out} is the binary)
TOOLS = {
    "kai build": (".kai", ["{kai}", "build", "{src}", "-o", "{out}"]),
    "kai build --release": (".kai", ["{kai}", "build", "--release", "{src}", "-o", "{out}"]),
    "rustc -O": (".rs", ["rustc", "--edition", "2024", "-O", "{src}", "-o", "{out}"]),
    # The flags `cargo build` passes in the dev profile; debug assertions and
    # overflow checks follow from opt-level 0.
    "rustc dev": (".rs", ["rustc", "--edition", "2024", "-C", "debuginfo=2",
                          "-C", "split-debuginfo=unpacked", "-C", "embed-bitcode=no",
                          "-C", "incremental={scratch}/incremental", "{src}", "-o", "{out}"]),
}
DEFAULT, RELEASE, RUST, RUST_DEV = TOOLS

# Files a case reads from its working directory.
INPUTS = {"read_file": ("nums.txt", lambda: "".join("%d,%d\n" % (i, i) for i in range(500000)))}


class Failed(Exception):
    pass


def fail(msg):
    sys.exit("bench.py: " + msg)


def timed(cmd, out, err, env, cwd):
    """(exit code, wall seconds, rusage) of one process and its children."""
    with open(out, "wb") as o, open(err, "wb") as e:
        start = time.perf_counter()
        p = subprocess.Popen(cmd, stdout=o, stderr=e, stdin=subprocess.DEVNULL, env=env, cwd=cwd)
        _, status, usage = os.wait4(p.pid, 0)
        wall = time.perf_counter() - start
    p.returncode = os.waitstatus_to_exitcode(status)
    return p.returncode, wall, usage


def prime(tool, work, env, kai):
    """A kaikai cache as it stands after building hello world with `tool`."""
    home = os.path.join(work, "primed", re.sub(r"\W+", "-", tool))
    shutil.rmtree(home, ignore_errors=True)
    os.makedirs(home)
    hello = os.path.join(home, "hello.kai")
    shutil.copy(os.path.join(PROGRAMS, "startup.kai"), hello)
    cmd = [a.format(kai=kai, src=hello, out=os.path.join(home, "hello")) for a in TOOLS[tool][1]]
    r = subprocess.run(cmd, env=dict(env, XDG_CACHE_HOME=os.path.join(home, "cache")),
                       capture_output=True, text=True, cwd=home)
    if r.returncode:
        sys.exit("bench.py: cannot build hello world: " + r.stdout + r.stderr)
    return os.path.join(home, "cache")


def build(tool, case, work, env, kai, primed, runs):
    """(binary, median wall seconds, median CPU seconds) of compiling the case
    from scratch: nothing of the program itself is cached."""
    ext, cmd = TOOLS[tool]
    name = "%s.%s" % (case, re.sub(r"\W+", "-", tool))
    out = os.path.join(work, "bin", name)
    scratch = os.path.join(work, "build", name)
    src = os.path.join(PROGRAMS, case + ext)
    walls, cpus = [], []
    for _ in range(runs):
        shutil.rmtree(scratch, ignore_errors=True)
        os.makedirs(scratch)
        cache = os.path.join(scratch, "cache")
        if tool in primed:
            shutil.copytree(primed[tool], cache, symlinks=True)
        log = os.path.join(scratch, "log")
        code, wall, usage = timed([a.format(kai=kai, src=src, out=out, scratch=scratch) for a in cmd],
                                  log, log + ".err", dict(env, XDG_CACHE_HOME=cache), scratch)
        if code:
            text = "".join(open(f, errors="replace").read() for f in (log, log + ".err"))
            raise Failed("build failed (%s)\n%s" % (tool, text[-3000:]))
        walls.append(wall)
        cpus.append(usage.ru_utime + usage.ru_stime)
    # A kaikai build can leave a cache trim running behind it.
    shutil.rmtree(scratch, ignore_errors=True)
    return out, statistics.median(walls), statistics.median(cpus)


def run(cmd, work, env):
    """(wall seconds, max RSS bytes, stdout, stderr, CPU seconds) of one run."""
    out = os.path.join(work, "stdout")
    err = os.path.join(work, "stderr")
    code, wall, usage = timed(cmd, out, err, env, work)
    with open(out, "rb") as o, open(err, "rb") as e:
        printed, errors = o.read(), e.read().decode("utf8", "replace")
    if code:
        raise Failed("exit %d: %s\n%s" % (code, " ".join(cmd), errors[-3000:]))
    # ru_maxrss is in bytes on macOS and in KiB elsewhere.
    rss = usage.ru_maxrss * (1 if sys.platform == "darwin" else 1024)
    return wall, rss, printed, errors, usage.ru_utime + usage.ru_stime


def counter():
    """(command prefix, pattern of the count in stderr), or None."""
    if sys.platform == "darwin":
        return ["/usr/bin/time", "-l"], r"(\d+)\s+instructions retired"
    if shutil.which("perf"):
        probe = subprocess.run(["perf", "stat", "-x,", "-e", "instructions:u", "true"],
                               capture_output=True, text=True)
        if re.search(r"^\d+,", probe.stderr, re.M):
            return ["perf", "stat", "-x,", "-e", "instructions:u"], r"(?m)^(\d+),"
    if shutil.which("valgrind"):
        return (["valgrind", "--tool=cachegrind", "--cache-sim=no", "--cachegrind-out-file=/dev/null"],
                r"I\s+refs:\s+([\d,]+)")
    return None


def measure(binary, work, env, runs, count):
    samples = [run([binary], work, env) for _ in range(runs)]
    printed = {s[2] for s in samples}
    if len(printed) > 1:
        raise Failed("output differs between runs: " + binary)
    walls = [s[0] for s in samples]
    result = {"min": min(walls), "median": statistics.median(walls),
              "cpu": statistics.median(s[4] for s in samples),
              "rss": statistics.median(s[1] for s in samples), "out": printed.pop()}
    if count:
        prefix, pattern = count
        found = re.search(pattern, run(prefix + [binary], work, env)[3])
        result["instr"] = int(found.group(1).replace(",", "")) if found else 0
    return result


def allocations(binary, work, env):
    """The runtime's ledger: cells allocated and increfs."""
    report = run([binary], work, dict(env, KAI_TRACE_RC="1"))[3]
    found = {}
    for key in ("alloc_total", "incref_total"):
        m = re.search(r"\b%s=(\d+)" % key, report)
        if m:
            found[key] = int(m.group(1))
    return found


def ms(seconds):
    return "%.0f" % (seconds * 1000)


def ratio(a, b):
    if not a or not b:
        return "-"
    x = a / b
    return "%.1fx" % x if x < 10 else "%.0fx" % x


def short(n):
    if n is None:
        return "-"
    for limit, suffix in ((1e9, "G"), (1e6, "M"), (1e3, "k")):
        if n >= limit:
            return "%.3g %s" % (n / limit, suffix)
    return "%d" % n


# The three columns of the release comparison come first; the dev pair follows.
MAIN = (DEFAULT, RELEASE, RUST)


def get(r, tool, key):
    return r.get(tool, {}).get(key)


def time_row(case, r):
    def cell(t):
        return "%s / %s" % (ms(r[t]["min"]), ms(r[t]["median"])) if "median" in r.get(t, {}) else "-"
    rust = get(r, RUST, "median")
    ratios = [ratio(get(r, t, "median"), rust) for t in (DEFAULT, RELEASE)]
    return "| %s | %s | %s | %s | %s |" % (
        case, " | ".join(map(cell, MAIN)), " | ".join(ratios), cell(RUST_DEV),
        ratio(get(r, DEFAULT, "median"), get(r, RUST_DEV, "median")))


def mib(r, tool):
    rss = get(r, tool, "rss")
    return "%.1f" % (rss / 2**20) if rss else "-"


def cost_row(case, r):
    instr = [short(get(r, t, "instr")) for t in MAIN]
    allocs = get(r, RELEASE, "allocs") or {}
    default = get(r, DEFAULT, "allocs") or {}
    return "| %s | %s | %s | %s | %s | %s / %s | %s | %s | %s | %s / %s |" % (
        case, " | ".join(instr), ratio(get(r, RELEASE, "instr"), get(r, RUST, "instr")),
        short(allocs.get("alloc_total")), short(allocs.get("incref_total")),
        mib(r, RELEASE), mib(r, RUST), short(get(r, RUST_DEV, "instr")),
        ratio(get(r, DEFAULT, "instr"), get(r, RUST_DEV, "instr")),
        short(default.get("alloc_total")), mib(r, DEFAULT), mib(r, RUST_DEV))


def build_row(case, r):
    def cell(t):
        b = get(r, t, "build_wall")
        return "%s / %s" % (ms(b), ms(r[t]["build_cpu"])) if b is not None else "-"

    def edit_run(t, build_key, run_key):
        a, b = get(r, t, build_key), get(r, t, run_key)
        return a + b if a is not None and b is not None else None
    walls = [edit_run(t, "build_wall", "median") for t in (DEFAULT, RUST_DEV)]
    cpus = [edit_run(t, "build_cpu", "cpu") for t in (DEFAULT, RUST_DEV)]
    return "| %s | %s | %s | %s | %s |" % (
        case, " | ".join(map(cell, TOOLS)),
        " | ".join(ms(w) if w is not None else "-" for w in walls),
        ratio(*walls), ratio(*cpus))


def versions(kai, tools):
    def first(cmd):
        return subprocess.run(cmd, capture_output=True, text=True).stdout.split("\n")[0]
    found = []
    if any(TOOLS[t][0] == ".kai" for t in tools):
        found.append(first([kai, "--version"]))
    if RUST in tools or RUST_DEV in tools:
        found.append(first(["rustc", "--version"]))
    return "; ".join(found)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--kai", required=True, help="bin/kai of an installed layout or a built tree")
    ap.add_argument("--work", default="run-speed-work")
    ap.add_argument("--runs", type=int, default=5)
    ap.add_argument("--build-runs", type=int, default=1, help="builds timed per case")
    ap.add_argument("--cases", help="comma-separated; default: every program")
    ap.add_argument("--tools", default=",".join(TOOLS))
    args = ap.parse_args()
    work = os.path.abspath(args.work)
    os.makedirs(os.path.join(work, "bin"), exist_ok=True)
    kai = os.path.abspath(args.kai)
    tools = args.tools.split(",")
    every = sorted(f[:-4] for f in os.listdir(PROGRAMS) if f.endswith(".kai"))
    cases = args.cases.split(",") if args.cases else every
    for name in [c for c in cases if c not in every] + [t for t in tools if t not in TOOLS]:
        fail("unknown case or tool: " + name)
    env = dict(os.environ, XDG_CACHE_HOME=os.path.join(work, "cache"))
    env.pop("KAI_TRACE_RC", None)
    count = counter()
    started = time.perf_counter()

    print("Run speed, %d runs. Load average at start: %.1f, %d cores."
          % (args.runs, os.getloadavg()[0], os.cpu_count()))
    print(versions(kai, tools) + "\n")
    primed = {t: prime(t, work, env, kai) for t in tools if TOOLS[t][0] == ".kai"}
    for case in cases:
        if case in INPUTS:
            name, text = INPUTS[case]
            with open(os.path.join(work, name), "w") as f:
                f.write(text())

    print("Wall ms, min / median. Ratios are of the medians.\n")
    print("| case | %s | default/Rust | release/Rust | %s | default/dev |"
          % (" | ".join(MAIN), RUST_DEV))
    print("|---|" + "--:|" * (len(TOOLS) + 3), flush=True)
    results, failures = {}, []
    for case in cases:
        r = results[case] = {}
        binaries, printed = {}, {}
        for t in tools:
            try:
                binaries[t], wall, cpu = build(t, case, work, env, kai, primed, args.build_runs)
                r[t] = measure(binaries[t], work, env, args.runs, count)
                r[t].update(build_wall=wall, build_cpu=cpu)
                printed[t] = r[t].pop("out")
                if t in (DEFAULT, RELEASE):
                    r[t]["allocs"] = allocations(binaries[t], work, env)
            except Failed as e:
                failures.append("%s: %s" % (case, e))
        if len(set(printed.values())) > 1:
            failures.append("%s: outputs differ: %s" % (
                case, ", ".join("%s %r" % (t, o[:80]) for t, o in printed.items())))
            r.clear()
        print(time_row(case, r), flush=True)
        with open(os.path.join(work, "results.json"), "w") as f:
            json.dump(results, f, indent=1)

    print("\nInstructions retired, and what the kaikai binaries allocate.\n")
    print("| case | %s | release/Rust | allocations | increfs | max RSS MiB, release / Rust "
          "| %s | default/dev | default allocations | max RSS MiB, default / dev |"
          % (" | ".join(MAIN), RUST_DEV))
    print("|---|" + "--:|" * (len(TOOLS) + 7))
    for case in cases:
        print(cost_row(case, results[case]))
    print("\nCompiling one program from scratch, wall / CPU ms, and compile + run of the "
          "default pair.\n")
    print("| case | %s | compile+run, kai build | compile+run, rustc dev | wall ratio | CPU ratio |"
          % " | ".join(TOOLS))
    print("|---|" + "--:|" * (len(TOOLS) + 4))
    for case in cases:
        print(build_row(case, results[case]))
    print("\n%d cases in %.0f s." % (len(cases), time.perf_counter() - started))
    if failures:
        sys.exit("\nbench.py: %d failures\n%s" % (len(failures), "\n".join(failures)))


if __name__ == "__main__":
    main()
