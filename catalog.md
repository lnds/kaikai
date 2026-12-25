# Slop catalog

## T1-cant-fail: Test that cannot fail
A test or fixture whose verdict does not depend on the behaviour it names. It asserts literals, recomputes the logic, tests a private copy or a mock, or accepts either outcome.
Signs:
- A kaikai test asserts true, x == x, or two literals, or discards the result of the call
- The expected value is built in the test with the same expression or helper as production, so both sides move together
- The fixture defines its own copy of a compiler or stdlib function and exercises the copy, with no import of the real one
- A match or if in the test where both Ok and Err arms pass, or assertions looping over a possibly empty list
- A shell fixture compares a file with itself, diffs two outputs of the same binary and flags, or prints PASS on every path
- A negative fixture passes on any nonzero exit, so a crash or an unrelated parse error counts as the expected rejection
- A hand-built input invents a field or format the real producer never emits
Not slop when: Compile-only or does-not-crash fixtures whose stated contract is that the program compiles, links or terminates. Differential tests against an independently derived oracle, such as backend A against backend B or old stage against new stage. Unreachable markers in branches that must not be taken.
Evidence: Read the test and its runner and show that no plausible change to the named behaviour turns it red. Where cheap, confirm by mutating the behaviour in a scratch copy. Show what does fail it (for example only a compile error) and whether another test already covers that.

## T2-weak-oracle: Oracle weaker than the claim
The test runs the right code but checks much less than its name, header or directory promises, although the exact result is computable.
Signs:
- Only the exit status is checked for a program whose output is deterministic
- A diagnostic fixture greps for a generic word such as error, not the specific message, code or location
- The only assertion is presence, non-empty, length greater than zero or Some(_)
- A fixture named for an optimisation, lowering or diagnostic never inspects the emitted C, IR or message that would prove it happened
- The asserted condition already holds before the action under test
- A missing .expected file silently means that output is not compared
Not slop when: Nondeterministic output (addresses, timing, scheduling order), property invariants, a presence check that is exactly the contract, or a weak check next to a strong one.
Evidence: Quote the claim (name or header) and the actual check, and describe a concrete wrong behaviour that would still pass. Treat these as tests to strengthen, not lines to delete.

## T3-frozen-output: Expected output copied from the code without judgement
Goldens, pinned constants or expected values that record whatever the implementation currently does, including its bugs, or that restate production construction.
Signs:
- A .expected file contains a surprising value: internal names, unresolved type variables, negative counts, empty output for valid input, or a compiler panic
- A large dump of emitted C or IR compared byte for byte where only one line matters
- A test asserts a table or constant equals the same literal as in the source
- Source and expected files change together in history and the expectation loosens or is regenerated wholesale
Not slop when: Reviewed, human-readable goldens (diagnostics, formatter output), self-host fixpoint comparisons, and pins of external contracts such as ABI values, wire or cache formats and public names.
Evidence: Compare the expected value with the documented or intended behaviour (spec, docs, fixture header). Check history for how the golden was produced. A wrong golden is reported as a candidate real bug, not as removable lines.

## T4-redundant-test: Redundant or out-of-scope test
Several tests or fixtures covering one path with cosmetic differences, or tests that only exercise what the type checker or language already guarantees.
Signs:
- Fixtures differing only in identifiers or literals that hit the same compiler branch
- A reproducer fully contained in a larger fixture run by the same gate with the same flags
- Construct a record and assert each field reads back
- The same fixture directory executed by two Make targets with identical flags and backend
Not slop when: Boundary values, distinct past regressions that reach different branches, the same program run on another backend, optimisation level or sanitizer, and minimal reproducers that localise a failure.
Evidence: Name the surviving test that fails under the same breakage, and show both go through the same code path and runner configuration. Fixtures that merely look alike are not enough.

## H1-masked-gate: Gate that reports success on failure
A shell, Make or CI check whose failure status is lost or replaced, so it passes without having verified anything.
Signs:
- '|| true', '|| :', '|| echo' or a leading '-' on a recipe line that decides pass or fail
- A check piped into tee, tail, head or sed with no pipefail or PIPESTATUS, or a trailing echo after ';'
- 'producer | grep -q' under pipefail where not found means pass
- A loop or ';' chain in a recipe that returns only the last status
- '${rc:-0}' or a status variable initialised to success and not set on every path
- continue-on-error or allow_failure on a gating step with no later aggregation
- A glob matching zero files makes the loop succeed vacuously
Not slop when: Best-effort cleanup, grep -c where zero matches is valid and exit 2 is still handled, a status that is saved and re-raised, or an explicitly advisory step.
Evidence: Trace the exit status from the checked command to the job result. Preferably run it in a scratch copy with a missing input or forced failure and show it exits 0. These are real bugs.

## H2-unrun-or-rerun: Check that never runs, exempts too much, or runs twice
Tests, targets and scripts that look like gates but no runner invokes, skip or known-failure lists that hide more than intended, and the same CI work executed twice.
Signs:
- A fixture directory or file not matched by any glob, list or target
- A Make target or gate script called by no CI job, hook or other target
- A skip, xfail, allowlist or baseline with wildcards, no reason, or entries that now pass or name missing files
- The same suite reached through two targets or two workflow triggers on the same configuration
Not slop when: Manual developer or release tools that are documented as such, exact skip entries with a reason tied to a platform, and reruns on a different OS, toolchain, backend, sanitizer or exact release commit.
Evidence: Expand the Makefile includes, variables and globs, the workflow files and the scripts to show the reachability (or double reachability) of each file. Check docs and contributor instructions for manual use before calling it dead.

## W1-passthrough: Wrapper that adds nothing
A function, module, script or target that only forwards to another with the same arguments, result and errors.
Signs:
- The body is one call with the same parameters in the same order
- A single caller and a body as long as the inlined call
- A shell script or Make target that only invokes another
- A C static inline that renames another runtime function
Not slop when: Public stdlib or runtime ABI, names referenced by codegen or generated C, FFI, effect or capability boundaries, a function passed as a value, a stable target used by CI or users, or a name that documents a non-obvious step.
Evidence: List all callers, including string references in emitters, Makefiles, scripts, CI, docs and external programs. Show that no default, type narrowing, evaluation order or effect row differs from the callee.

## A1-speculative: Abstraction for a need that does not exist
Indirection, parameters or generality built for hypothetical variation: one-implementation protocols, one-entry dispatch tables, parameters with a single value.
Signs:
- A protocol, effect or record of functions with exactly one implementation or handler
- A parameter that every call site passes with the same value, or an argument that is threaded through and never read
- A sum type with a variant never constructed
- A dedup framework with more lines than the copies it replaced, with flags each used by one caller
Not slop when: Extension points that users implement, effects that exist to make side effects visible or testable, stdlib generality for external callers, and variation already required by a second backend or target.
Evidence: Count implementations, constructors and distinct argument values across the whole tree, including tests and generated code, and estimate the line count after inlining.

## K1-unset-knob: Option, env var or flag nobody sets or nobody reads
A Make variable, environment variable, CLI flag, macro or feature switch that never takes a non-default value, or is accepted and then ignored.
Signs:
- An #ifdef macro never defined by any build line
- A Make or shell variable with a default that nothing overrides
- A parsed compiler flag whose value is never consulted
- A switch constantly on, leaving an unreachable old branch
Not slop when: Documented user-facing flags and build settings (CC, CFLAGS, PREFIX), debugging and tracing switches used by hand, kill switches, and intentional gcc or clang compatibility no-ops documented as such.
Evidence: Search every definition and use across source, Makefiles, scripts, CI, docs, install recipes and packaging. An accepted but ignored user flag is reported as a bug.

## L1-legacy: Compatibility nobody needs
Old names, shapes, paths or formats kept alive next to their replacement although no released or external consumer depends on them.
Signs:
- Words such as legacy, compat, deprecated, old, fallback, transition, _v1 or remove in
- A one-line alias or re-export after a rename or module move
- A reader that tries a new key, flag or path and then the former one
- A test that only checks the old spelling still resolves
- A version guard or bootstrap shim for a toolchain below the declared minimum, or a removal promised for an already shipped version
Not slop when: Anything released that users, forks or installed programs rely on (stdlib names, CLI flags, manifest and lockfile formats), and shims the bootstrap seed compiler still needs to build the current source.
Evidence: Check tags, releases, changelog and deprecation notices to see whether the old form ever shipped, and check the minimum bootstrap compiler. Grep all producers of the old form, including fixtures.

## D1-impossible: Handling for cases that cannot happen
Guards, match arms, checks and fallbacks whose triggering state is ruled out by types, invariants or every caller.
Signs:
- A catch-all '_' arm after all constructors are already covered, or one that hides missing constructors behind a default
- NULL or range checks in a static C helper whose callers have already dereferenced or bounded the value
- The same check repeated at each compiler layer after an earlier pass established it
- A guard for a tool or feature the build already requires
Not slop when: Public runtime ABI, results of malloc and OS calls, input from user programs or files, arms required for exhaustiveness, and deliberate assertions that abort loudly.
Evidence: Enumerate all call sites, including function pointers, generated C and FFI, or cite the type or earlier pass that excludes the case. A '_' arm that swallows real constructors is a latent bug rather than dead code.

## E1-swallowed: Failure turned into a plausible result
An error path that returns a default, empty value or substitute behaviour, so the caller cannot tell failure from a normal result.
Signs:
- An Err arm returning [], empty string, 0, None or unit
- A placeholder type, name or C expression emitted when lowering or inference fails, instead of a diagnostic
- unwrap_or or a fallback on a fallible read, parse or lookup
- An unchecked write, close, system or malloc result in the C runtime or a shell step
- A second simpler algorithm or weaker guarantee tried after the first one fails
- A broken optional input treated the same as an absent one
Not slop when: Documented defaults for genuinely absent data, error-recovery placeholders after a diagnostic has already been emitted, and best-effort teardown.
Evidence: Show a concrete input or condition that reaches the path and what the user observes (wrong code, silent success, data loss). Reproduce where cheap. Report as a real bug, not as deletable lines.

## X1-duplicate: Same logic written again
Two or more implementations of one operation, whether copied blocks, rewritten helpers or synonym functions, in compiler source, C headers, Makefiles, shell or CI.
Signs:
- Private helpers (list, string, path, AST walk, name mangling) that re-implement a stdlib or shared function
- Verb synonyms on the same noun with matching signatures
- Near-identical Make recipes or gate loops that differ only in directory or flag
- Identical setup blocks across workflow jobs or runtime headers
- Hashed windows of five normalised lines that repeat
Not slop when: Exhaustive match walkers that differ in their arms, per-backend or per-target variants, bootstrap code that cannot import the shared module, independent test oracles, and rules that only coincide today.
Evidence: Cite every copy with line ranges, diff the bodies, and name the canonical version and whether an import cycle allows reuse. Divergences between copies are reported as possible bugs. Count removable lines once, net of the shared helper.

## G1-dead: Dead or superseded code and files
Functions, types, files, targets or fixtures with no live reference, including old implementations left beside their replacement.
Signs:
- A definition whose only occurrence is itself, or a cluster that only calls itself
- Name pairs with V2, new, old, backup or simple where only one is wired in
- A helper file, expected file or script with no matching test or caller
- A C runtime function that no emitter or header references
- Imports or variables never used
Not slop when: Exported stdlib and runtime ABI, symbols named only in emitted C strings, entry points and handlers invoked by name, platform-conditional code, installed tools and documented examples.
Evidence: Search by name and by constructed string (prefix concatenation in the emitter), then check build scripts, CI, docs and install recipes. Follow the chain to helpers that become orphaned after removal.

## C1-restates: Comment that repeats the code
A comment or doc string that adds nothing beyond the next line, identifier or signature.
Signs:
- Imperative step narration over one call whose name says the same
- A constant's comment reworded from its name
- A doc comment made of the function and parameter words
- A fixture header that only restates the file name
Not slop when: It gives a reason, unit, invariant, ownership or reference-count rule, ordering constraint, or heads a genuinely dense block. Stdlib doc comments that feed generated documentation or tooling.
Evidence: Show that deleting it loses no fact. A grep hit is only a candidate, so read the code it sits on and check that nothing (doc generator, lint, test) consumes the comment.

## C2-history: History, plan and tracker narration
Comments or test names that describe how the code came to be: earlier versions, removed code, chat or task context, plan labels, ticket ids, or time-relative wording.
Signs:
- previously, used to, no longer, instead of, moved to, removed, was here
- Phase N, Step N, Track X, lane, PR or issue numbers
- for now, later, currently, today, not yet
- Tombstones for deleted code or underscore renames kept as markers
Not slop when: Compiler phases and protocol steps that are real domain concepts, a present-tense warning against reintroducing a specific bug, a still-true limitation the code enforces, and old or current as runtime values. Repo and user rules on tracker ids take precedence.
Evidence: Check that the sentence does not describe current behaviour. Where part of the comment carries a durable reason, mark it for rewriting and count only the removable lines.

## C3-bloat: Comment bulk: essays, banners and pasted rationale
Comment volume far beyond its information: multi-paragraph blocks over a few lines, decorative dividers, or the same explanation repeated in several places.
Signs:
- A comment block longer than the code it describes
- Runs of =, -, * or box characters around headings
- The same distinctive sentence in several files or fixtures
- Reasoning chains or design debate inline
Not slop when: Subtle memory, concurrency, type-inference or codegen invariants, license headers, an established house convention for sectioning large files, and a short warning at each independent entry point.
Evidence: State which facts must survive and give the condensed line count. For repeats, name the authoritative copy. Never count a whole block as removable if it holds a unique constraint.

## C4-false-comment: Comment or help text that is false or orphaned
A comment, help string or header that contradicts the code, describes a symbol that is elsewhere, or stands in for code that is missing.
Signs:
- A stated default, guarantee, error or flag behaviour with no implementing line
- A doc comment whose first word names a different declaration
- Comment blocks followed by nothing after a file split
- 'rest unchanged' or 'existing code' placeholders
- A Makefile or CI comment claiming a gate checks something it does not
Not slop when: The guarantee is enforced by a caller or another layer (confirm it), module-level notes that intentionally stand alone, and templates or fixtures that elide code on purpose.
Evidence: Quote the claim and the contradicting code with locations, and decide which side is wrong. A wrong implementation is a real bug, and a placeholder requires checking history for lost logic.
