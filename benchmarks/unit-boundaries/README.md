# What a boundary costs

One program per place where code written apart can be compiled as one, or not:
a generic body against its instances, a function against its callers in another
module. Each is a loop that does little else, so a call, a box or a reference
count added there shows undiluted.

| Program | Measures |
|---|---|
| `generic_loop.kai` | a generic function in a tight loop, at `Int` and at `Real` |
| `sort_records.kai` | `sort` through a derived `Ord`, and `sort_by` with the caller's comparison |
| `record_key.kai` | a `Map` whose key is a record |
| `module_chain.kai` | a chain of small functions two modules deep |
| `closure_across.kai` | a closure made in one module and called in another, by a generic function and by one that is not |
| `read_only.kai` | a `pub` function of another module that only reads a large structure |

`tools/bench-ab.py --only unit-boundaries bin/kai` compares them with the base
release (`docs/build-system.md`).
