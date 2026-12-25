import resource, subprocess, sys
p = subprocess.run(sys.argv[1:], stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
if p.returncode:
    sys.stderr.buffer.write(p.stderr)
    sys.exit(f"cpu.py: {' '.join(sys.argv[1:])} exited {p.returncode}")
r = resource.getrusage(resource.RUSAGE_CHILDREN)
print("%.3f" % (r.ru_utime + r.ru_stime))
