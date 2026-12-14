# Process spawn under allocation pressure

How long `process.start` holds its fiber while other fibers allocate.

## What it measures

`workers` fibers allocate and drop short lists until a deadline. One more
fiber starts `/usr/bin/true` every `interval_ms`, waits for it, and times
the `process.start` call alone. The program prints the mean and maximum of
those times and the allocation rounds the workers finished meanwhile, so a
spawn that stalls the allocating threads shows up in both columns.

A runtime that starts children with `fork(2)` runs the allocator's fork
handlers on every spawn: they take every malloc zone lock, so the
allocating workers and the other spawners queue behind each fork.
`posix_spawn` runs no fork handlers.

## Running

```sh
./bin/kai build benchmarks/process-spawn/process_spawn.kai -o /tmp/process_spawn
/usr/bin/time /tmp/process_spawn 14 200 5    # workers, spawns, interval_ms
```

Take the median of several runs, and compare worker counts below and above
the number of cores. `sample <pid> 2` (macOS) or `perf record -g` (Linux)
on a longer run shows where the spawning thread waits.
