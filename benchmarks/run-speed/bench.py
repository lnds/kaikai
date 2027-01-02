#!/usr/bin/env python3
"""bench.py --kai <bin/kai> [--work DIR] [--runs N] [--cases a,b] [--tools ...]

Builds every pair of programs/ with each toolchain, checks that all of them
print the same, times the binaries and prints two markdown tables. Wall time is
min / median of the runs. Instructions retired come from one extra run
(`/usr/bin/time -l` on macOS, `perf stat` on Linux), and allocations from one
more with KAI_TRACE_RC set, so neither adds to the wall times."""
import argparse, json, os, re, shutil, statistics, subprocess, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
PROGRAMS = os.path.join(HERE, "programs")

# name: (source extension, build command; {out} is the binary)
TOOLS = {
    "kai build": (".kai", ["{kai}", "build", "{src}", "-o", "{out}"]),
    "kai build --release": (".kai", ["{kai}", "build", "--release", "{src}", "-o", "{out}"]),
    "rustc -O": (".rs", ["rustc", "--edition", "2024", "-O", "{src}", "-o", "{out}"]),
}
DEFAULT, RELEASE, RUST = TOOLS


def fail(msg):
    sys.exit("bench.py: " + msg)


def build(tool, case, work, env, kai):
    ext, cmd = TOOLS[tool]
    out = os.path.join(work, "bin", "%s.%s" % (case, re.sub(r"\W+", "-", tool)))
    src = os.path.join(PROGRAMS, case + ext)
    r = subprocess.run([a.format(kai=kai, src=src, out=out) for a in cmd],
                       env=env, capture_output=True, text=True)
    if r.returncode:
        fail("build failed: %s, %s\n%s" % (tool, case, (r.stdout + r.stderr)[-3000:]))
    return out


def run(cmd, work, env):
    """(wall seconds, max RSS bytes, stdout, stderr) of one run."""
    out = os.path.join(work, "stdout")
    err = os.path.join(work, "stderr")
    with open(out, "wb") as o, open(err, "wb") as e:
        start = time.perf_counter()
        p = subprocess.Popen(cmd, stdout=o, stderr=e, stdin=subprocess.DEVNULL, env=env, cwd=work)
        _, status, usage = os.wait4(p.pid, 0)
        wall = time.perf_counter() - start
    p.returncode = os.waitstatus_to_exitcode(status)
    with open(out, "rb") as o, open(err, "rb") as e:
        printed, errors = o.read(), e.read().decode("utf8", "replace")
    if p.returncode:
        fail("exit %d: %s\n%s" % (p.returncode, " ".join(cmd), errors[-3000:]))
    # ru_maxrss is in bytes on macOS and in KiB elsewhere.
    rss = usage.ru_maxrss * (1 if sys.platform == "darwin" else 1024)
    return wall, rss, printed, errors


def counter():
    """(command prefix, pattern of the count in stderr), or None."""
    if sys.platform == "darwin":
        return ["/usr/bin/time", "-l"], r"(\d+)\s+instructions retired"
    if shutil.which("perf"):
        probe = subprocess.run(["perf", "stat", "-x,", "-e", "instructions:u", "true"],
                               capture_output=True, text=True)
        if re.search(r"^\d+,", probe.stderr, re.M):
            return ["perf", "stat", "-x,", "-e", "instructions:u"], r"(?m)^(\d+),"
    return None


def measure(binary, work, env, runs, count):
    samples = [run([binary], work, env) for _ in range(runs)]
    printed = {s[2] for s in samples}
    if len(printed) > 1:
        fail("output differs between runs: " + binary)
    walls = [s[0] for s in samples]
    result = {"min": min(walls), "median": statistics.median(walls),
              "rss": statistics.median(s[1] for s in samples), "out": printed.pop()}
    if count:
        prefix, pattern = count
        found = re.search(pattern, run(prefix + [binary], work, env)[3])
        result["instr"] = int(found.group(1)) if found else 0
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


def time_row(case, r):
    cells = ["%s / %s" % (ms(r[t]["min"]), ms(r[t]["median"])) if t in r else "-" for t in TOOLS]
    rust = r.get(RUST, {}).get("median")
    ratios = [ratio(r.get(t, {}).get("median"), rust) for t in (DEFAULT, RELEASE)]
    return "| %s | %s | %s |" % (case, " | ".join(cells), " | ".join(ratios))


def cost_row(case, r):
    instr = [short(r.get(t, {}).get("instr")) for t in TOOLS]
    rust = r.get(RUST, {})
    rel = r.get(RELEASE, {})
    allocs = rel.get("allocs", {})
    rss = ["%.1f" % (r[t]["rss"] / 2**20) if t in r else "-" for t in (RELEASE, RUST)]
    return "| %s | %s | %s | %s | %s | %s |" % (
        case, " | ".join(instr), ratio(rel.get("instr"), rust.get("instr")),
        short(allocs.get("alloc_total")), short(allocs.get("incref_total")), " / ".join(rss))


def versions(kai, tools):
    def first(cmd):
        return subprocess.run(cmd, capture_output=True, text=True).stdout.split("\n")[0]
    found = []
    if any(TOOLS[t][0] == ".kai" for t in tools):
        found.append(first([kai, "--version"]))
    if RUST in tools:
        found.append(first(["rustc", "--version"]))
    return "; ".join(found)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--kai", required=True, help="bin/kai of an installed layout or a built tree")
    ap.add_argument("--work", default="run-speed-work")
    ap.add_argument("--runs", type=int, default=5)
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
    print("Wall ms, min / median. Ratios are of the medians.\n")
    print("| case | %s | default/Rust | release/Rust |" % " | ".join(TOOLS))
    print("|---|" + "--:|" * (len(TOOLS) + 2), flush=True)
    results = {}
    for case in cases:
        binaries = {t: build(t, case, work, env, kai) for t in tools}
        r = results[case] = {t: measure(b, work, env, args.runs, count)
                             for t, b in binaries.items()}
        want = r[tools[-1]]["out"]
        for t in tools:
            if r[t]["out"] != want:
                fail("%s: %s printed %r, %s printed %r"
                     % (case, t, r[t]["out"][:80], tools[-1], want[:80]))
        if RELEASE in r:
            r[RELEASE]["allocs"] = allocations(binaries[RELEASE], work, env)
        for t in tools:
            del r[t]["out"]
        print(time_row(case, r), flush=True)
        with open(os.path.join(work, "results.json"), "w") as f:
            json.dump(results, f, indent=1)

    print("\nInstructions retired, and what the kaikai release binary allocates.\n")
    print("| case | %s | release/Rust | allocations | increfs | max RSS MiB, release / Rust |"
          % " | ".join(TOOLS))
    print("|---|" + "--:|" * (len(TOOLS) + 4))
    for case in cases:
        print(cost_row(case, results[case]))
    print("\n%d cases in %.0f s." % (len(cases), time.perf_counter() - started))


if __name__ == "__main__":
    main()
