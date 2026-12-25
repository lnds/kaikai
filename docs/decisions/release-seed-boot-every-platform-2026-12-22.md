# Every release platform keeps booting from the seed

**Date:** 2026-12-22
**Status:** accepted by the merge of this record

## The question

Each release platform takes the same two hops from the bootstrap seed (seed →
`kaic2-a` → `stage2.c`) and reaches the same `stage2.c`. Should one platform
take them, and the others start from something shorter?

**No.** It shortens a release by about three minutes at most, less than two
releases of the same job differ by, and it removes the only run of the seed
route on macOS. The release scripts and workflow do not change.

## What the hops cost

Seconds on the release runners. Only linux-aarch64 has been timed since the
hops moved to the pinned clang and the fixed point became a comparison (#3661,
#3662, #3663); that column is one run, the `tarball` job of #3679. The other
two are the last releases before those changes, v0.210.0 / v0.210.1.

| Step | linux-aarch64, after | linux-x86_64, before | darwin-arm64, before |
|---|---|---|---|
| compile the seed | 34 | 319 / 171 | 15 / 26 |
| the seed emits `stage2-a.c` | 243 | 220 / 145 | 220 / 236 |
| compile `kaic2-a` | 34 | 221 / 141 | 61 / 81 |
| `kaic2-a` emits `stage2.c` | 242 | 240 / 164 | 203 / 198 |

The four steps took 1000 s on linux-x86_64 in one release and 621 s in the next.

## Options considered

### 1. The others boot from the previous release's tarball — rejected

Only the two-hop form is possible. With one hop, `stage2.c` is the previous
release's codegen: the shipped compiler would not be built by its own, and
`cmp stage2.c kaic2b.c` would fail in every release that changes the emitted C.

With two hops, the first two rows become one emit by an optimised compiler. That
takes 45 to 61 s on darwin-arm64 (four `tier1-macos-mn` runs) and 60 s on
linux-x86_64 (one `tier1-native` run); on linux-aarch64 the finished `kaic2`
emits its own source in 58 s. A platform saves about 220 s on linux-aarch64
and 175 to 220 s on darwin-arm64.

A release lasts as long as its slowest platform, and the platform that keeps the
seed saves nothing. The projection in #3665 puts the slowest at about 1420 s
and darwin-arm64 at about 1215 s, so the most a release can gain is about 205 s,
with darwin-arm64 keeping the seed.

### 2. One job emits `stage2.c` and the platforms compile it — rejected

The platforms wait for a job that takes the same hops. It saves runner minutes,
not release time.

## What the seed boot buys

- **The macOS route is proven.** The daily seed job runs on x86_64 Linux and
  `linux-aarch64.yml` on aarch64 Linux. No other job boots from the seed on
  macOS, so without the release a break there would show up in a rescue.
- **Three independent derivations.** Each platform reaches `stage2.c` from the
  seed with its own `cc`, and the `seed` job finds the three equal. With one
  derivation, the other two platforms would rest on a released binary or on
  another machine's output.
- **A tarball's proof is complete in its own job.** Nothing published depends
  on a comparison made in another one.

The alternatives are not unsound. `stage2.c == kaic2b.c` on each platform and
equal seeds across platforms would still tie every shipped `kaic2` to the C the
seed boot reached, provided publishing waited for that comparison.

`Publish GitHub Release` therefore keeps needing `build` alone. Waiting for the
`seed` job would also let a refused tag push hold back tarballs that are already
proven.

## When to look again

- The next release's measured times on linux-x86_64 or darwin-arm64 put the two
  replaceable steps well above the 277 s they take on linux-aarch64.
- The final `cc -O2` of `kaic2` stops being the largest step of the build. It
  takes 671 s on linux-aarch64, runtime bitcode included; the four hop steps
  together take 553 s.

Adopting option 1 then means: darwin-arm64 keeps the seed, the others boot from
the release with two hops, and `Publish GitHub Release` waits for the
cross-platform comparison.
