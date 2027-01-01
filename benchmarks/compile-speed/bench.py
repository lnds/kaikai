#!/usr/bin/env python3
"""bench.py --kai <installed prefix>/bin/kai [--work DIR] [--sizes 0,1000,...] [--runs N]

Builds the program generate.py writes with every toolchain and prints a markdown
table. "Scratch" means toolchain and standard library warm, nothing of the
project built. "First leaf edit" is the edit made right after a build from
scratch, which pays whatever that build left unread; "leaf edit" is the later ones
of one module. Every binary is run and all toolchains must print the same.
Wall times are of the toolchain alone; on macOS kaikai's instructions retired
come from a second, counted pass, which is not timed."""
import argparse, json, os, re, shutil, statistics, subprocess, sys, tempfile, time

HERE = os.path.dirname(os.path.abspath(__file__))
CASES = ["scratch", "no change", "first leaf edit", "leaf edit", "base edit"]
LANGS = {"kaikai": ".kai", "rust": ".rs", "go": ".go"}

# name: (language, command; {out} is the binary, {cache} the toolchain's cache)
TOOLS = {
    "kai build": ("kaikai", ["{kai}", "build", "main.kai", "-o", "{out}"]),
    "kai build --optimized": ("kaikai", ["{kai}", "build", "--optimized", "main.kai", "-o", "{out}"]),
    "kai build --release": ("kaikai", ["{kai}", "build", "--release", "main.kai", "-o", "{out}"]),
    "go build": ("go", ["go", "build", "-o", "{out}", "."]),
    "cargo build": ("rust", ["cargo", "build", "--offline", "-q"]),
    "cargo build --release": ("rust", ["cargo", "build", "--offline", "-q", "--release"]),
    "rustc": ("rust", ["rustc", "--edition", "2021", "-A", "warnings", "src/main.rs", "-o", "{out}"]),
    "rustc -O": ("rust", ["rustc", "--edition", "2021", "-A", "warnings", "-C", "opt-level=3",
                          "src/main.rs", "-o", "{out}"]),
}
CACHE_VAR = {"kaikai": "XDG_CACHE_HOME", "go": "GOCACHE", "rust": "CARGO_TARGET_DIR"}


def fail(msg):
    sys.exit("bench.py: " + msg)


def counting_kai(kai, work):
    """A copy of the installed layout whose compiler reports instructions retired."""
    prefix = os.path.dirname(os.path.dirname(os.path.abspath(kai)))
    copy = os.path.join(work, "kai-counted")
    shutil.rmtree(copy, ignore_errors=True)
    shutil.copytree(prefix, copy, symlinks=True)
    kaic2 = os.path.join(copy, "libexec", "kaikai", "kaic2")
    os.rename(kaic2, kaic2 + ".real")
    with open(kaic2, "w") as f:
        f.write('#!/bin/sh\n[ -z "$BENCH_ICOUNT" ] && exec "$0.real" "$@"\n'
                'exec /usr/bin/time -l -a -o "$BENCH_ICOUNT" "$0.real" "$@"\n')
    os.chmod(kaic2, 0o755)
    counted = os.path.join(copy, "bin", "kai")
    # The prepared library is keyed by the compiler, which is now the wrapper.
    subprocess.run([counted, "__prepare"], check=True, capture_output=True)
    # kai does not record a file written in the last two seconds as checked.
    time.sleep(3)
    return counted


def instructions(text):
    return sum(int(n) for n in re.findall(r"(\d+)\s+instructions retired", text))


class Project:
    def __init__(self, tool, src, work, primed, kai, counted=False):
        self.lang, self.cmd = TOOLS[tool]
        self.kai = kai
        self.counted = counted
        # A fresh directory each time: a build may still be writing to its cache after it returns.
        shutil.rmtree(work, ignore_errors=True)
        os.makedirs(work, exist_ok=True)
        root = tempfile.mkdtemp(dir=work)
        self.dir = os.path.join(root, "proj")
        self.cache = os.path.join(root, "cache")
        self.out = os.path.join(root, "out.bin")
        self.icount = os.path.join(root, "icount")
        self.release = "--release" in self.cmd
        shutil.copytree(os.path.join(src, self.lang), self.dir)
        if primed:
            shutil.copytree(primed, self.cache, symlinks=True)

    def build(self):
        env = dict(os.environ)
        env[CACHE_VAR[self.lang]] = self.cache
        cmd = [a.format(kai=self.kai, out=self.out) for a in self.cmd]
        if self.counted:
            open(self.icount, "w").close()
            env["BENCH_ICOUNT"] = self.icount
            cmd = ["/usr/bin/time", "-l"] + cmd
        start = time.perf_counter()
        before = os.times()
        r = subprocess.run(cmd, cwd=self.dir, env=env, capture_output=True, text=True)
        wall = time.perf_counter() - start
        after = os.times()
        if r.returncode:
            fail("build failed: %s\n%s" % (" ".join(cmd), r.stderr[-3000:]))
        instr = 0
        if self.counted:
            with open(self.icount) as f:
                instr = instructions(r.stderr) + instructions(f.read())
        cpu = (after.children_user - before.children_user
               + after.children_system - before.children_system)
        return {"wall": wall, "cpu": cpu, "instr": instr}

    def run(self):
        binary = self.out
        if self.cmd[0] == "cargo":
            binary = os.path.join(self.cache, "release" if self.release else "debug", "bench")
        return subprocess.run([binary], capture_output=True, text=True, check=True).stdout.strip()

    def edit(self, where, k):
        """One-line edit of a string literal inside a function body."""
        path = os.path.join(self.dir, where)
        with open(path) as f:
            text = f.read()
        text, n = re.subn(r'"edit-\d+"', '"edit-%s"' % ("7" * (k + 1)), text, count=1)
        if not n:
            fail("nothing to edit in " + path)
        with open(path, "w") as f:
            f.write(text)


def edit_targets(src, lang):
    """(leaf module, module everything imports), relative to the project."""
    root = os.path.join(src, lang)
    ext = LANGS[lang]
    mods = []
    for d, _, files in os.walk(root):
        for name in files:
            m = re.fullmatch(r"m(\d+)" + re.escape(ext), name)
            if m:
                mods.append((int(m.group(1)), os.path.relpath(os.path.join(d, name), root)))
    if not mods:
        main = {"kaikai": "main.kai", "rust": "src/main.rs", "go": "main.go"}[lang]
        return main, None
    base = {"kaikai": "base.kai", "rust": "src/base.rs", "go": "base/base.go"}[lang]
    return max(mods)[1], base


def measure(tool, src, work, primed, kai, runs, seen, counted=False):
    def check(project, state):
        got = project.run()
        want = seen.setdefault(state, (got, tool))
        if got != want[0]:
            fail("%s printed %s at %s, %s printed %s" % (tool, got, state, want[1], want[0]))

    lang = TOOLS[tool][0]
    incremental = TOOLS[tool][1][0] != "rustc"  # else every build is the scratch one
    leaf, base = edit_targets(src, lang)
    samples = {c: [] for c in CASES}
    for _ in range(runs):
        p = Project(tool, src, work, primed, kai, counted)
        samples["scratch"].append(p.build())
        check(p, "scratch")
        if incremental:
            # Nobody edits within the seconds a build takes to trust what it just wrote.
            time.sleep(3)
            p.edit(leaf, 0)
            samples["first leaf edit"].append(p.build())
            check(p, "first leaf edit")
    if not incremental:
        return summary(samples)
    samples["no change"] = [p.build() for _ in range(runs)]
    for case, where in (("leaf edit", leaf), ("base edit", base)):
        if where is None:
            continue
        for k in range(1, runs + 1):
            p.edit(where, k)
            samples[case].append(p.build())
            check(p, "%s %d" % (case, k))
    return summary(samples)


def summary(samples):
    return {c: {key: statistics.median(s[key] for s in v) for key in v[0]}
            for c, v in samples.items() if v}


def prime(lang, work, kai):
    """A cache that has built hello world and nothing else."""
    if lang == "rust":
        return None
    root = os.path.join(work, "prime-" + lang)
    subprocess.run([sys.executable, os.path.join(HERE, "generate.py"), root, "0"], check=True)
    env = dict(os.environ)
    cache = os.path.join(root, "cache")
    env[CACHE_VAR[lang]] = cache
    if lang == "go":
        with open(os.path.join(root, "go", "std.go"), "w") as f:
            f.write('package main\n\nimport (\n\t_ "strconv"\n\t_ "strings"\n)\n')
    for name, (tool_lang, cmd) in TOOLS.items():
        if tool_lang == lang:
            run = [a.format(kai=kai, out=os.path.join(root, "out")) for a in cmd]
            subprocess.run(run, cwd=os.path.join(root, lang), env=env, check=True)
            if lang == "kaikai":
                # kai learns what a link needs from the second one of a cache. The first
                # use of an installation's objects changes their state once, and kai
                # does not record a file changed in the last two seconds as checked.
                time.sleep(3)
                with open(os.path.join(root, lang, "main.kai"), "a") as f:
                    f.write('\nfn primed_%d() : Int = 0\n' % len(name))
                subprocess.run(run, cwd=os.path.join(root, lang), env=env, check=True)
    return cache


def line_count(src, lang):
    total = 0
    for d, _, files in os.walk(os.path.join(src, lang)):
        for name in files:
            if name.endswith(LANGS[lang]):
                with open(os.path.join(d, name)) as f:
                    total += sum(1 for _ in f)
    return total


def cell(results, case, lang):
    r = results.get(case)
    if not r:
        return "-"
    wall = "%.2f s" % r["wall"] if r["wall"] >= 1 else "%.0f ms" % (r["wall"] * 1000)
    if lang == "kaikai" and r["instr"]:
        wall += " (%.2f G)" % (r["instr"] / 1e9)
    return wall


def versions(kai):
    def first(cmd):
        return subprocess.run(cmd, capture_output=True, text=True).stdout.split("\n")[0]
    return "; ".join([first([kai, "--version"]), first(["rustc", "--version"]),
                      first(["cargo", "--version"]), first(["go", "version"])])


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--kai", required=True, help="bin/kai of an installed layout")
    ap.add_argument("--work", default="compile-speed-work")
    ap.add_argument("--sizes", default="0,1000,10000,100000,200000",
                    help="kaikai line targets; 0 is hello world")
    ap.add_argument("--runs", type=int, default=3)
    ap.add_argument("--tools", default=",".join(TOOLS))
    args = ap.parse_args()
    work = os.path.abspath(args.work)
    os.makedirs(work, exist_ok=True)
    kai = os.path.abspath(args.kai)
    tools = args.tools.split(",")
    primed = {lang: prime(lang, work, kai) for lang in {TOOLS[t][0] for t in tools}}
    counted_kai = None
    if sys.platform == "darwin" and "kaikai" in primed:
        counted_work = os.path.join(work, "counted")
        os.makedirs(counted_work, exist_ok=True)
        counted_kai = counting_kai(kai, counted_work)
        counted_primed = prime("kaikai", counted_work, counted_kai)

    print("Compile speed, median of %d. Load average at start: %.1f, %d cores."
          % (args.runs, os.getloadavg()[0], os.cpu_count()))
    print(versions(kai) + "\n")
    print("| program | lines (kaikai / Rust / Go) | toolchain | " + " | ".join(CASES) + " |")
    print("|---|---|---|" + "---|" * len(CASES), flush=True)
    raw = {}
    for size in [int(s) for s in args.sizes.split(",")]:
        src = os.path.join(work, "src-%d" % size)
        shutil.rmtree(src, ignore_errors=True)
        subprocess.run([sys.executable, os.path.join(HERE, "generate.py"), src, str(size)],
                       check=True)
        label = "%dk" % (size // 1000) if size else "hello"
        lines = " / ".join(str(line_count(src, lang)) for lang in LANGS)
        seen = {}
        for tool in tools:
            lang = TOOLS[tool][0]
            results = measure(tool, src, os.path.join(work, "run"), primed[lang], kai,
                              args.runs, seen)
            if lang == "kaikai" and counted_kai:
                count = measure(tool, src, os.path.join(work, "run"), counted_primed, counted_kai,
                                1, {}, counted=True)
                for case in results:
                    results[case]["instr"] = count[case]["instr"]
            raw["%s/%s" % (label, tool)] = results
            print("| %s | %s | %s | %s |" % (label, lines, tool,
                  " | ".join(cell(results, c, lang) for c in CASES)), flush=True)
            with open(os.path.join(work, "results.json"), "w") as f:
                json.dump(raw, f, indent=1)


if __name__ == "__main__":
    main()
