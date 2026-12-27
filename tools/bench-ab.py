#!/usr/bin/env python3
"""Cost of the programs in benchmarks/: this tree's compiler against a fixed release.

Builds every program with both compilers, on both backends, default and
--release, and compares instructions executed, cells allocated, the most cells
alive at once, peak memory and the size of the binary. CPU time is reported and
decides nothing.

  tools/bench-ab.py [options] [<base-kai>] <branch-kai>
  tools/bench-ab.py --list
  tools/bench-ab.py --check-base-move <from> <to>

Options:
  --only TEXT     Measure only the programs whose path contains TEXT (repeatable).
  --backend NAME  Measure only this backend, c or native.
  --jobs N        Programs built and measured at once (default: one per CPU).
  --markdown FILE Also append the table to FILE.

benchmarks/BASE names the release: the version on its first line, below it why
that one. Without <base-kai> it is fetched, once, by tools/kaic-boot.sh. Moving
it is a change of its own: --check-base-move fails when the commits of <to> that
<from> lacks move it along with the compiler, the runtime or the standard
library, or keep the old reason.

Every benchmarks/**/*.kai with a `main` is measured; nothing has to be listed.
A <program>.bench beside one holds what is particular to it, one per line:

  args: <arguments>                        what it is run with
  skip: <reason>                           not measured
  limit: <metric> <percent> <reason>       its own limit
  # comment

A metric fails when it is up by more than its limit in percent and by more than
its floor, an absolute amount that is noise or rounding in a small program.
benchmarks/LIMITS holds `limit:` lines for all programs.

Instructions come from valgrind on Linux, which counts the same number on every
run whatever the machine does, and from `time -l` on macOS, which does not:
there the floor is higher. Peak memory counts the pages of the binary and libc
the kernel happened to map, so its floor hides a small program's heap: the cells
alive, which the runtime counts, stand for it there. Exit 1 when a limit is passed.
"""
import argparse
import concurrent.futures
import glob
import os
import re
import shlex
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BENCH = os.path.join(ROOT, "benchmarks")
MACOS = sys.platform == "darwin"
BACKENDS = ("c", "native")
MODES = ("default", "release")
ROUNDS = 5

METRICS = ("instructions", "allocations", "live", "memory", "size")
LIMITS = {"instructions": 1.0, "allocations": 1.0, "live": 1.0, "memory": 3.0, "size": 2.0}
FLOORS = {
    "instructions": 3_000_000 if MACOS else 5_000,
    "allocations": 100,
    "live": 100,
    "memory": 512 * 1024,
    "size": 16_384 if MACOS else 4_096,
}
LIMIT_LINE = re.compile(rf"limit: ({'|'.join(METRICS)}) (\d+(?:\.\d+)?) \S.*")
MEASURED_SOURCE = re.compile(r"^(stage[012]/|stdlib/|tools/kai/)")


def die(message):
    sys.exit(f"bench-ab: {message}")


def read(path):
    with open(path) as f:
        return f.read()


def facts(path):
    """The args, skip reason and limits of a .bench or LIMITS file."""
    out = {"args": [], "skip": None, "limits": {}}
    lines = read(path).splitlines() if os.path.exists(path) else []
    for line in lines:
        limit = LIMIT_LINE.fullmatch(line)
        key, _, value = line.partition(": ")
        if limit:
            out["limits"][limit[1]] = float(limit[2])
        elif key == "args" and value:
            out["args"] = shlex.split(value)
        elif key == "skip" and value:
            out["skip"] = value
        elif line and not line.startswith("#"):
            die(f"{os.path.relpath(path, ROOT)}: cannot read `{line}`; a limit is `limit: <{'|'.join(METRICS)}> <percent> <reason>`")
    return out


def program(stem, shared):
    p = facts(stem + ".bench")
    return {**p, "path": stem + ".kai", "name": os.path.relpath(stem, BENCH), "limits": {**LIMITS, **shared, **p["limits"]}}


def programs():
    """Every program of benchmarks/ with its facts."""
    shared = facts(os.path.join(BENCH, "LIMITS"))["limits"]
    stems = lambda ext: {f[: -len(ext)] for f in glob.glob(f"{BENCH}/**/*{ext}", recursive=True)}
    sources = stems(".kai")
    for orphan in stems(".bench") - sources:
        die(f"{os.path.relpath(orphan, ROOT)}.bench describes no program")
    return [program(s, shared) for s in sorted(sources) if re.search(r"(?m)^fn main\(", read(s + ".kai"))]


def git(*args):
    return subprocess.run(["git", "-C", ROOT, *args], check=True, capture_output=True, text=True).stdout


def check_base_move(old, new):
    old = git("merge-base", old, new).strip()
    changed = git("diff", "--name-only", old, new).splitlines()
    if "benchmarks/BASE" not in changed:
        return
    measured = [f for f in changed if MEASURED_SOURCE.match(f)]
    if measured:
        die(f"benchmarks/BASE moves in a change of its own; this one also touches {', '.join(measured[:5])}")
    if not git("ls-tree", old, "benchmarks/BASE"):
        return
    before, after = (git("show", f"{ref}:benchmarks/BASE").split("\n", 1)[1].strip() for ref in (old, new))
    if not after or after == before:
        die("benchmarks/BASE moves without saying why: write the reason below the version")


def environment(**extra):
    env = {k: v for k, v in os.environ.items() if not k.startswith("KAI_")}
    return {**env, "KAI_THREADS": "1", **extra}


def run(cmd, what, status=None, **env):
    """Run a program to its end; a signal, or a status other than `status`, is an error."""
    r = subprocess.run(cmd, env=environment(**env), stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True, errors="replace")
    if r.returncode < 0 or (status is not None and r.returncode != status):
        die(f"{what} ended with status {r.returncode}, expected {'an exit' if status is None else status}:\n{r.stderr[-2000:]}")
    return r


def number(pattern, text, what):
    m = re.search(pattern, text)
    if not m:
        die(f"{what} gave no measurement:\n{text[-2000:]}")
    return float(m.group(1).replace(",", ""))


def usage_of(cmd, what, status):
    """Peak memory in bytes, CPU milliseconds and the stderr of one run."""
    timed = ["/usr/bin/time", "-l" if MACOS else "-v", *cmd]
    text = run(timed, what, status).stderr
    if MACOS:
        rss = number(r"(\d+)\s+maximum resident", text, what)
        cpu = number(r"([\d.]+) user", text, what) + number(r"([\d.]+) sys", text, what)
    else:
        rss = 1024 * number(r"Maximum resident set size \(kbytes\): (\d+)", text, what)
        cpu = number(r"User time \(seconds\): ([\d.]+)", text, what) + number(r"System time \(seconds\): ([\d.]+)", text, what)
    return rss, cpu * 1000, text


def measure(binary, args, what):
    cmd = [binary, *args]
    traced = run(cmd, what, KAI_TRACE_RC="1")
    status = traced.returncode
    runs = [usage_of(cmd, what, status) for _ in range(ROUNDS)]
    if MACOS:
        instructions = min(number(r"(\d+)\s+instructions retired", text, what) for _, _, text in runs)
    else:
        counted = ["valgrind", "--tool=cachegrind", "--cache-sim=no", "--cachegrind-out-file=/dev/null", *cmd]
        instructions = number(r"I +refs: +([\d,]+)", run(counted, what, status).stderr, what)
    return {
        "status": status,
        "instructions": instructions,
        "allocations": number(r"alloc_total=(\d+)", traced.stderr, what),
        "live": number(r"live_peak=(\d+)", traced.stderr, what),
        # The kernel counts fewer pages in a stray run, never more.
        "memory": max(rss for rss, _, _ in runs),
        "size": os.path.getsize(binary),
        "time": min(cpu for _, cpu, _ in runs),
    }


def build(side, kai, program, backend, mode, work):
    binary = os.path.join(work, side, f"{program['name'].replace('/', '-')}-{backend}-{mode}")
    cmd = [kai, "build", f"--backend={backend}", *(["--release"] if mode == "release" else []), program["path"], "-o", binary]
    env = environment(KAI_BIN_MEMO="0", XDG_CACHE_HOME=os.path.join(work, side, "cache"))
    r = subprocess.run(cmd, env=env, capture_output=True, text=True, errors="replace")
    if r.returncode != 0:
        hint = "\nA benchmark is written in what the base release compiles." if side == "base" else ""
        die(f"the {side} compiler does not build {program['name']} ({backend}, {mode}):\n{(r.stdout + r.stderr)[-2000:]}{hint}")
    return binary


def compare(program, backend, mode, kais, work):
    sides = {}
    for side, kai in kais.items():
        binary = build(side, kai, program, backend, mode, work)
        sides[side] = measure(binary, program["args"], f"{program['name']} ({side}, {backend}, {mode})")
        os.remove(binary)
    base, branch = sides["base"], sides["branch"]
    if base["status"] != branch["status"]:
        die(f"{program['name']} ({backend}, {mode}) exits {branch['status']}, with the base {base['status']}")
    over = [m for m in METRICS if passes_limit(base[m], branch[m], program["limits"][m], FLOORS[m])]
    return base, branch, over


def passes_limit(base, branch, percent, floor):
    return branch - base > floor and branch > base * (1 + percent / 100)


def percent(base, branch):
    return 0.0 if base == branch else 100 * (branch - base) / base if base else float("inf")


SHOWN = {
    "instructions": (1e6, "{:.3f}", "instructions (M)"),
    "allocations": (1, "{:.0f}", "allocations"),
    "live": (1, "{:.0f}", "peak live cells"),
    "memory": (1024, "{:.0f}", "peak memory (KiB)"),
    "size": (1024, "{:.0f}", "size (KiB)"),
    "time": (1, "{:.0f}", "CPU time (ms)"),
}


def cell(metric, base, branch, bad):
    unit, form, _ = SHOWN[metric]
    text = f"{form.format(base[metric] / unit)} → {form.format(branch[metric] / unit)} ({percent(base[metric], branch[metric]):+.2f}%)"
    return f"**{text}**" if bad else text


def table(rows):
    lines = ["| program | build | " + " | ".join(SHOWN[m][2] for m in SHOWN) + " |", "|---|---|" + "---:|" * len(SHOWN)]
    for (program, backend, mode), (base, branch, over) in rows:
        cells = " | ".join(cell(m, base, branch, m in over) for m in SHOWN)
        lines.append(f"| {program['name']} | {backend} {mode} | {cells} |")
    return "\n".join(lines) + "\n"


def base_version():
    version, _, reason = read(os.path.join(BENCH, "BASE")).partition("\n")
    if not re.fullmatch(r"\d+\.\d+\.\d+", version) or not reason.strip():
        die("benchmarks/BASE is a version and, below it, the reason for that one")
    return version


def fetch_base():
    boot = subprocess.run([os.path.join(ROOT, "tools/kaic-boot.sh"), "fetch", base_version()], stdout=subprocess.PIPE, text=True)
    if boot.returncode != 0:
        die(f"release {base_version()} could not be fetched")
    return os.path.join(boot.stdout.strip(), "bin", "kai")


def check_compilers(kais):
    for side, kai in kais.items():
        if not os.access(kai, os.X_OK):
            die(f"not executable: {kai}")
    said = subprocess.run([kais["base"], "--version"], env=environment(), capture_output=True, text=True).stdout
    if base_version() not in said.split("\n")[0].split():
        die(f"the base compiler is `{said.splitlines()[0] if said else '?'}`, benchmarks/BASE names {base_version()}")
    if not MACOS and not shutil.which("valgrind"):
        die("valgrind is needed to count instructions")


def measure_all(cases, kais, jobs):
    """The figures of every case, in order; the first failure stops the rest."""
    work = tempfile.mkdtemp(prefix="bench-ab.")
    pool = concurrent.futures.ThreadPoolExecutor(jobs)
    try:
        for side in kais:
            os.makedirs(os.path.join(work, side))
        running = [pool.submit(compare, *c, kais, work) for c in cases]
        return [(c, r.result()) for c, r in zip(cases, running)]
    finally:
        pool.shutdown(cancel_futures=True)
        shutil.rmtree(work, ignore_errors=True)


def report(rows, markdown):
    text = table(rows)
    print(text)
    if markdown:
        with open(markdown, "a") as f:
            f.write(text)
    failed = [(p, backend, mode, m) for (p, backend, mode), (_, _, over) in rows for m in over]
    for p, backend, mode, m in failed:
        print(f"bench-ab: FAIL {p['name']} ({backend}, {mode}): {m} up by more than {p['limits'][m]:g}%")
    if not failed:
        print(f"bench-ab: PASS — {len(rows)} builds within their limits against {base_version()}")
    return 1 if failed else 0


def arguments():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--only", action="append", default=[])
    ap.add_argument("--backend", choices=BACKENDS)
    ap.add_argument("--jobs", type=int, default=os.cpu_count())
    ap.add_argument("--markdown")
    ap.add_argument("--list", action="store_true")
    ap.add_argument("--check-base-move", nargs=2, metavar=("FROM", "TO"))
    ap.add_argument("compilers", nargs="*")
    a = ap.parse_args()
    if not a.list and not a.check_base_move and len(a.compilers) not in (1, 2):
        ap.error("the compilers are [<base-kai>] <branch-kai>")
    return a


def main():
    a = arguments()
    if a.check_base_move:
        return check_base_move(*a.check_base_move)
    selected = [p for p in programs() if not a.only or any(t in p["name"] for t in a.only)]
    if a.list:
        print("\n".join(f"{p['name']}: skipped, {p['skip']}" if p["skip"] else " ".join([p["name"], *p["args"]]) for p in selected))
        return 0
    base = a.compilers[0] if len(a.compilers) == 2 else fetch_base()
    kais = {"base": os.path.abspath(base), "branch": os.path.abspath(a.compilers[-1])}
    check_compilers(kais)
    backends = [a.backend] if a.backend else BACKENDS
    cases = [(p, backend, mode) for p in selected if not p["skip"] for backend in backends for mode in MODES]
    if not cases:
        die("no program to measure")
    return report(measure_all(cases, kais, a.jobs), a.markdown)


if __name__ == "__main__":
    sys.exit(main())
