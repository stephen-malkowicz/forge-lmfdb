# Exact finite catalog scoring in C

Build at repository root on Linux with GCC or Clang and GNU C11. The two test scripts also use jq.

```sh
cc -O3 -std=gnu11 -Wall -Wextra -Werror -Ilanes/crossing fast/cover_fast.c -o cover_fast
FORGE_COVER_TRACE=1 ./cover_fast 40 1024 rows.txt >scores.csv 2>score.log
tail -1 score.log | jq .
sh fast/check_coverage.sh
sh fast/bench_coverage.sh >coverage.jsonl
```

Provide an immutable regular file of at most 256 MiB containing at most 16,000,000 lines of `h i j`. Fields are decimal uint32, separated by one space. LF is optional on the final row. IDs range from 0 to N−1. The catalog reports the minimum cost of each ordered pair once, including diagonals. Admission, charging, and whether the IDs correspond to the intended population must be verified upstream. Synthetic benchmark rows carry **no mathematical evidence**. See [the crossing definition](../lanes/crossing/README.md).

## Results in the shared sandbox

GCC 14.2.0, -O3, Linux x86-64, exposed AMD EPYC 9V74, one process and thread per measurement, affinity CPUs 0–8. The harness ran the reference executable first to warm the cache and obtain golden output, then alternated order over five timed trials per executable. The timed reference uses the original parse, sort comparators, reduction logic and scoring with stage boundaries added. Each CSV and best-endpoint line matched the uninstrumented executable byte for byte. Times include stdout redirected to a regular file and flushed to the kernel. They exclude program startup, synthetic data generation, verification, and disk sync. All 40 measurements had zero major faults.

| Synthetic input at B=40 | Distinct pairs | Reference ms | Fast ms (range) | Median ratio | Median peak RSS KiB, ref / fast |
|---|---:|---:|---:|---:|---:|
| 2M random rows, N=1,024 | 850,818 | 717.1 | 145.1 (117–162) | 4.94× | 47,440 / 25,628 |
| 2M random rows, N=4 billion | 1,750,000 | 989.0 | 205.3 (202–225) | 4.82× | 71,180 / 68,380 |
| 2M ordered rows, two per pair, N=4 billion | 1,000,000 | 445.3 | 63.7 (56–68) | 6.99× | 46,860 / 35,228 |
| 50k ordered rows, one per budget, N=4,096 | 50,000 | 119.5 | 40.0 (33–51) | 2.99× | 1,700 / 1,716 |

Ratios divide the two median wall times. The first three inputs had 64 possible costs. Random inputs repeat the preceding pair every eighth row. Shared CPU load varied during the run. Cache-cold storage and other machines require fresh measurement.

**Where time went.** For the first three inputs the reference spent median 483, 479 and 183 ms respectively sorting and collapsing pairs, followed by 123, 280 and 153 ms sorting costs. Fast ingestion including first touches, immediate reduction and input unmapping took 143, 117 and 57 ms. Remaining compaction took 1.5, 85 and 5.1 ms. Histograms took at most 1.2 ms by median. The high-budget-count run spent 38.8 ms in Q44 scoring, formatting, output and cleanup combined. This measurement cannot separate formatting from arithmetic. Across cases, median input mapping plus close took 4–6 microseconds. The mapping call does not read every page. Page faults during scanning are charged to ingestion.

## Implementation and limits

- The scanner validates decimals once. For N² ≤ min(16M, floor(file bytes/8)+64), a four-byte minimum and one presence bit per cell handle even UINT32_MAX as a valid cost. Set bits are visited in ascending order, so the compacted prefix cannot overwrite unread minima.
- For larger spaces, a 12-byte record per run of consecutive equal pairs retains the cheapest entry. Nondecreasing keys skip sorting. Otherwise an in-place most-significant-byte radix partition skips common prefixes and switches to insertion sort for buckets of at most 32 entries. Eight key bytes bound recursion. A linear scan takes the minimum across each equal-key run. This avoids another full record buffer.
- A histogram handles cost spans up to min(2²⁰, 4 × distinct + 256). Wider spans sort the compact array of uint32 minima. The histogram path takes linear time in rows plus the chosen table sizes. A wide cost span can reintroduce comparison sorting.
- For M ≤ 16M the normalized M has an exact Q44 mantissa. The specialized logarithm evaluates the positive series once, using endpoint products and integer shifts for floor and ceiling. The upper endpoint keeps the same one-unit tail allowance. Prices, final interval operations and decimal conversion use [price.h](../lanes/crossing/price.h). Changes to its series must be mirrored in the specialization. No fast-math or floating-point approximations are used.
- Peak virtual input plus sparse scratch can approach 256 MiB + 192,000,000 bytes. During sparse compaction the input has been released and up to 64,000,000 additional cost bytes overlap the records. Mappings are faulted on demand. Allow headroom for runtime, output cache, and other sandbox jobs. Do not truncate or rewrite a live input mapping. Anonymous scratch is transient. To persist output, redirect to a fresh file on persistent storage and check success before publishing. Crash-safe publication additionally requires file sync, atomic rename on the same filesystem and directory sync.
- With `FORGE_COVER_TRACE=1`, the final stderr line of a successful run is JSON with monotonic stage durations, dimensions, backend, user/system CPU deltas, process peak RSS, page faults and context switch deltas. Default stderr keeps the original best-endpoint line. Preserve the exit status when collecting traces.

## Verification

`check_coverage.sh` passed both optimized and ASan/UBSan builds. Each compared 50,000 parser cases, 6,000 generated catalogs and 100,000 exact Q44 term intervals against the original routines. Additional CLI tests exercise blank files, ordered reversal, maximal cost, repeated rows, invalid fields, dense and sparse paths, a thousand output layers and trace decoding. Differential checks establish agreement with the reference on tested inputs. They cannot detect errors shared by both implementations.
