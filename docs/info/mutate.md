# mutate

Break the code on purpose and ask whether anything notices.

## Description

A green test run proves the tests passed. It does not prove the tests
would have failed had the code been wrong — and that is the property
anyone actually wants from a suite. `kai mutate` measures it directly:
it rewrites one construct at a time, runs the suite against each
broken version, and reports the ones nobody caught.

A mutant the suite rejects is **killed**: something noticed. A mutant
that survives is a **hole**, reported with its file, line, operator and
diff. Survivors are the output; there is no score, because a percentage
is a number nobody acts on while a survivor is a fixture waiting to be
written.

```text
kai mutate                                  # the package's own modules, `kai test`
kai mutate --limit 20 --operator arm        # a first look, cheapest operator first
kai mutate --module src/parse.kai           # one module
kai mutate --oracle './run-tests.sh'        # any command that exits 0 when healthy
kai mutate --list                           # the sites, without running anything
```

## The oracle is a parameter

`kai mutate` never assumes the suite is `test` blocks. It takes a
command and judges it purely by exit code: **0 means healthy**, anything
else means the mutant was caught.

The default is `kai test`, which is what an ordinary package wants. A
codebase whose real suite is a fixture corpus, a golden comparison or a
shell script points `--oracle` at that instead:

```text
kai mutate --module src/rc.kai --oracle 'make && ./run-corpus.sh'
```

This is not an escape hatch bolted on afterwards — it is what lets the
tool work on a codebase with zero `test` blocks, which is a common and
legitimate shape. kaikai's own compiler is one: it has no `test` blocks
at all, and its suite is `examples/` compiling and matching goldens.

## Mutations come from the AST

A text-level mutation is noise: rewriting a string literal changes a
message, rewriting a comment changes nothing, and neither says anything
about the suite. Every operator here works on the parsed program, so it
only ever breaks a real construct.

The mutant itself is the original source with **one token span
replaced** — not a re-printed AST. A mutant's diff against its parent
is the mutation and nothing else, which is what makes a survivor
readable at a glance.

A mutant that does not parse is never handed to the oracle. That would
spend a full build to learn nothing, so the rewritten source is
reparsed first and the site is reported as unresolvable instead.

## Operators

| operator | example | what its survival means |
|---|---|---|
| `arm` | drop a `match` arm | a case stopped being handled and nothing noticed |
| `compare` | `>=` → `>` | the boundary of a gate is untested |
| `connect` | `and` → `or` | a gate that never fires, or always does |
| `negate` | `if c` → `if not (c)` | an inverted guard changes no observed output |
| `literal` | `0` → `1` | a seed or base case is unexercised |
| `call` | `f(x)` → `x` | a step could do nothing and no test would care |
| `return` | a function's result → a neutral value of its type | a function's result is never looked at |

`arm` comes first because it is the highest-value operator on most
codebases and by far the highest on a compiler, which is mostly `match`.
A dropped arm is the shape of an encoder that emits a tag its decoder
never learned to read: silent, because a miss is indistinguishable from
a cold start, and invisible to any green run.

The last arm of a `match` is never dropped: that would make it
non-exhaustive and turn the mutant into a compile error that says
nothing about the suite.

## Reading the output

```text
killed    src/parse.kai:88   arm
SURVIVED  src/parse.kai:141  compare

survivors — the suite did not notice these:

src/parse.kai   141  22  compare
    141c141
    <   if depth >= limit { fail() }
    ---
    >   if depth > limit { fail() }

37 mutants in 41s: 31 killed, 5 did not compile, 1 survived
```

The exit status is 1 when a mutant survived, with or without `--json`.

Compile-failures are counted separately. They are kills — the mutant
was caught — but the least interesting kind, since a type error catches
them rather than a test. Folding them into the total would inflate the
figure with the cases that took the least effort to detect.

## Cost

Every mutant re-runs the oracle, so the tool costs one suite run per
mutant. That is cheap on an ordinary package and expensive on one whose
oracle rebuilds a compiler.

Three things keep it usable:

- **A failing oracle stops immediately.** A killed mutant costs the
  first fixture that notices, not the whole corpus — so write the
  oracle to check its most sensitive cases first.
- **`--limit` and `--module` are the first tools, not the last resort.**
  Survivors turn up long before a full sweep finishes; there is no
  reason to wait for one to start acting on them.
- **A compile-failure costs no oracle run at all.** It is detected by
  the build the oracle starts with.

## External drivers

A driver that owns the scheduling, caching and timeouts asks `kai
mutate` only for what the mutants are. Both requests are read-only:
nothing is built, no oracle runs, no file is written.

```text
kai mutate --list --json                             # every site of the package
kai mutate --list --json --module src/planner.kai    # one module's sites
kai mutate --apply 4 --module src/planner.kai        # that module with site 4 applied
```

`--list --json` prints one JSON object per line, one line per site, in
the order `--list` walks the modules; `--operator` narrows it and
`--limit` caps it across modules, as they do the text listing. Each record carries enough to diff, cache and
suppress the site without re-reading the source. For this `greet.kai`:

```kaikai
# Saludo: ñandú, café, 🎉 — multibyte text before every site.
fn label(n: Int) : String = if "ñ" != "é" and n >= 2 { "muchos 🎉" } else { "uno ñ" }

fn main() = print(label(2))
```

```text
$ kai mutate --list --json --module greet.kai --operator compare
{"id": 2, "file": "greet.kai", "line": 2, "col": 51, "operator": "compare", "start": {"line": 2, "col": 51, "byte": 119}, "end": {"line": 2, "col": 53, "byte": 121}, "original": ">=", "replacement": ">", "enclosing": "greet.label/1", "ordinal": 1, "description": "shift a comparison boundary"}
```

- `id` — the site's index within its module, what `--apply` takes.
- `file` — the module as `--module` named it, or the absolute path the
  package walk found.
- `start` / `end` — the half-open span the mutation rewrites; line and
  column 1-based, byte offset 0-based. Columns count bytes, not
  characters: each `é` ahead of a site on its line adds two.
- `original` — the span's source text; `replacement` — what replaces
  it, `""` for a deletion (an `arm` site's span is the whole arm).
- `enclosing` — the declaration the site lives in: `module.fn/arity`,
  `module.CONST`, or `module.(Show for Color).show/1` for an impl
  method, where `module` is the name the file is imported by in its
  package (`a/util.kai` beside the manifest's `entry` is `a.util`), or
  the file's name without `.kai` outside a package.
- `ordinal` — 1-based rank among the sites sharing `enclosing`,
  `operator` and `original`, in source order.

`enclosing` + `operator` + `original` + `ordinal` identify a site
across edits elsewhere in the file, which `<file>:<line>:<operator>`
does not. A site whose span cannot be resolved reports `start`, `end`,
`original` and `replacement` as `null`.

`--apply <id> --module <file>` prints the module's source with
`[start.byte, end.byte)` replaced by `replacement`, and nothing else. The
mutant always parses; it need not type-check — a mutant the compiler
rejects is a kill of the least interesting kind, and building it is the
driver's job. A site the module does not have exits 1.

## Equivalent mutants

Some mutants mean exactly what the original meant. They can never be
killed, and counting them as holes makes the number lie.

`tools/mutate-known-equivalent.txt` suppresses them, keyed
`<file>:<line>:<operator>` with a reason after `#`:

```text
src/rc.kai:412:literal   # the seed is overwritten before any read; 0 and 1 are indistinguishable
```

**An entry without a reason is an error, not a suppression.** A
suppression nobody justified is indistinguishable from a hole somebody
hid, so the run fails rather than silently skipping it.

## Not a gate

`kai mutate` is a diagnostic, run at discretion. It is not wired into
any test tier and should not be: the cost does not fit a per-change
gate, and a mutation score is not a pass/fail signal. If it is ever
gated, the thing to ratchet is the **survivor count for one module** —
never a global percentage.

## See also

`kai info testing` for `test` / `check` blocks, `kai info lint` for
suspect-but-valid code, `kai mutate --help` for the flags.
