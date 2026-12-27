# Benchmarks

One directory per question, each with its README. CI builds every program here
that has a `main` with the pull request's compiler and with the release `BASE`
names, and stops the change when one costs more: see `tools/bench-ab.py` in
`docs/build-system.md`.

A new benchmark needs nothing but its `.kai` file. Write it in what the base
release compiles, with a fixed amount of work: under half a second, since it is
also run by valgrind. `<program>.bench` beside it gives its arguments, a limit
of its own or the reason it is not measured.
