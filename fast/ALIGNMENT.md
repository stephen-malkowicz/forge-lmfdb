# Eight-gate alignment

The optimized C executable uses the existing `lanes/alignment/state.h` and keeps the CSV and ordered minimum-cost pair files produced by `lanes/alignment/align.c`. It is specialized to the existing eight-gate enumeration and populations. It does not establish an asymptotic coverage bound.

## Build and reproduce

From the repository root on Linux with GCC and Bash, use a fresh private output directory for each run.

```bash
gcc -std=gnu11 -O3 -march=native -Wall -Wextra -Werror -Ilanes/alignment fast/align_fast.c -o align-fast
out=$(mktemp -d)
FORGE_TRACE=1 ./align-fast "$out" >"$out/results.csv" 2>"$out/trace.jsonl"
bash fast/check_align.sh
```

Append `quick` to the executable arguments for four permutations per case at B = 9 through 12. The full sweep uses 256 permutations per case at B = 9 through 16. Changing the number of draws in preceding cases changes the sampled permutations in later cases. Compare a given mode with the same reference mode. Build without `-march=native` when moving a binary between unlike CPUs.

The check script compiles the untouched reference, the optimized native executable and the optimized executable with AddressSanitizer and UndefinedBehaviorSanitizer. It compares every CSV and pair file byte for byte in both modes and also checks the full CSV against the repository fixture. Its deterministic sanitizer fuzz test covers divisors from 2 to 65,535 using boundary cases and 2,097,088 pseudorandom words, plus 4,096 random histograms with repeated cell updates, misses and rollback. Leak detection defaults to disabled for sandbox compatibility.

## Why this helps

- The reference clears about 2.99 GB and scans 1,235,177,209 active matrix cells across 6,168 trials. A stratum includes the exact scalar price, so the same-wire minimum of each pair is invariant under permutation. Initialize those minima once per case. Move counts between cost buckets as each pair improves and roll back each touched cell once. The full run records 7,401,974 touched cells across trials. The original case still uses an ordered dense export.
- A stratum whose members have no possible left or right support cannot gain that role by shuffling. Screen each adjacency list once per case, keeping both valid orientations. The retained lists can contain false positives, so the inner loop checks actual support.
- Shuffle compact 16-bit label identifiers in place of 132-byte records. Precompute stratum boundaries, rejection thresholds and integer reciprocals. Preserve the original rejection sampling and random stream. For input x below 2^64 and divisor k above one, the reciprocal floor(2^64/k) loses less than one unit in the quotient after multiplying by x and shifting right by 64. One conditional subtraction suffices. The 128-bit residue fallback preserves the sentinel for 2^128. No floating-point arithmetic participates in the result.
- The graph uses one bit per possible edge. Any edge first reached by gate seven has endpoints available by gates seven and six respectively. A smaller table stores its exact first gate. Every remaining present edge costs eight. The six direct checks at B = 9 and 12 share one additional complete state traversal, using 128-bit support masks and comparing cumulative pair sets at every gate.
- The implementation stays single-threaded. Random swaps and data-dependent cell updates dominate after the change. Independent worker matrices would increase peak memory and require careful stream ordering. No claim about thread scaling or hand unrolling is implied by these measurements.

## What was measured

Representative traced full runs on the shared Linux sandbox with GCC 14.2, native optimization and one process per run gave these elapsed seconds. The optional `bench_old.awk` instruments a temporary copy of this specific reference source. Its per-permutation timing calls differ from the optimized version's batches of 16, so use these for attribution only. The export phase measures pair-file generation through close. Allocations, cleanup and CSV writes outside the phases can leave a small residual.

| Phase | Reference | Optimized |
|---|---:|---:|
| Graph | 0.242 | 0.123 |
| Populate labels | 0.818 | 0.479 |
| Direct checks | 0.721 | 0.213 |
| Shuffle | 2.880 | 1.439 |
| Pair matrix | 4.140 | 1.452 |
| Pair export | 0.018 | 0.016 |
| Wall | 8.828 | 3.735 |
| Peak resident KiB | 62,976 | 18,372 |
| Minor page faults | 19,044 | 9,328 |
| Major page faults | 0 | 0 |

The mapped buffers are anonymous, private, volatile working memory. These runs do not read a mapped disk database. The graph timer includes allocation, first touches, state traversal, compression, sorting and unmapping. It cannot isolate the syscall cost. Closing a stream checks buffered output errors but does not guarantee durable storage. Keep a run's output in a private staging directory until successful exit, including the final direct audit. Publishing a durable checkpoint separately requires filesystem-specific file and directory synchronization.

Three additional full runs per binary with tracing disabled, ordered reference/optimized then optimized/reference then reference/optimized, took 11.683, 9.669, 12.189 seconds for the reference and 3.237, 3.537, 3.546 seconds for the optimized binary. The ratio of median times was 3.30 on this host. These are shell wall times on a shared sandbox with other jobs active, without CPU pinning or cache resets. Recheck on each deployment.

To recreate the reference phase breakdown from the repository root, run the following commands with the same compiler settings and compare the instrumented output.

```bash
work=$(mktemp -d)
awk -f fast/bench_old.awk lanes/alignment/align.c >"$work/instrumented.c"
gcc -std=gnu11 -O3 -march=native -Ilanes/alignment "$work/instrumented.c" -o "$work/ref"
"$work/ref" "$work" >"$work/reference.csv" 2>"$work/trace.jsonl"
cmp lanes/alignment/layers.csv "$work/reference.csv"
```
