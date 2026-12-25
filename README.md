# Audit evidence, commit 32f3b3b0

Everything behind issues 3702 to 3709: each claim, its evidence, the answer of the agent told to refute it, and the verdict of a second judge. The issues carry the summary; this branch holds the detail. It has no code and is never merged.

| Folder | Issue |
|---|---|
| `compiler-bugs` | 3702 |
| `tools-bugs` | 3703 |
| `runtime-stdlib-bugs` | 3704 |
| `gates-and-tests` | 3705 |
| `unreachable-and-unused` | 3706 |
| `comments` | 3707 |
| `repeated-logic` | 3708 |
| `stage0-stage1` | 3709 |

- `DO-NOT-REMOVE.md`: claims a judge rejected, with the reason. Read it before any cleanup.
- `catalog.md`: the types of slop, what proves each one and when the same shape is legitimate.
- `unreachable-and-unused/proven-ranges.json`: ranges deleted together with the compiler still typechecking its own source.

How far to trust it: every file was read in full by one agent, and every claim was answered by another. The first defence accepted 94 %, so a stricter second round judged every claim that removes lines, and reproduced the high and medium bugs. The 79 largest claims have three opinions. Items marked as confirmed once had only the first round. `net` is an estimate. Line numbers are those of the commit above; `git log -L` finds a range that has moved.
