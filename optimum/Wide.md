# Exact prefix support without a full sort

[wide.c](wide.c) counts all ordered label pairs sharing at least each prefix length. The fast path handles 1–64 significant bits, including non-byte-aligned columns. Inputs still use the [original format](../reuse/README.md). Equal seeds attached to distinct labels remain distinct observations. The caller must authenticate the labels and witnesses. A support histogram alone says nothing about their joint circuit price or the infinite crossing.

## Build and run

Use a 64-bit Linux host and GCC. From this directory,

```sh
cc -std=c17 -O3 -march=native -I../lanes/crossing \
    wide_main.c wide.c ../reuse/prefix.c -o wide
./wide 64 1000000 "$column" >support.csv 2>run.ndjson
sh check_wide.sh
BENCH=1 sh check_wide.sh >rerun.ndjson
```

Set `column` to a verified immutable regular file of unsigned big-endian keys. Never truncate or edit it during a call. The CLI uses the same mmap reader, zero-padding checks, CSV and Q44 comparisons as the existing prefix executable. It supports `sorted` and `reference`. Widths above 64 and the reference mode use the original implementation. No floating-point threshold is introduced.

Link [wide.h](wide.h), [wide.c](wide.c) and [prefix.c](../reuse/prefix.c) for C calls. Use `wide_counts` for an isolated query. Use `wide_batch` to retain a private arena across repeated calls, especially when wall time is sensitive to page allocation.

```c
WideScratch scratch = {0};
PStats stats;
uint64_t counts[65];
for (size_t i = 0; i < jobs; ++i) {
    if (wide_batch(column[i], bytes[i], 64, counts, 0, &stats, &scratch))
        break; /* propagate the failure */
    consume(counts);
}
wide_drop(&scratch);
```

Keep each arena private to one worker. Never copy a live owner. Require disjoint immutable input, writable output, statistics and scratch. Only successful calls have valid output. The direct path reports validation in `scan_ns`, root partitioning or removal of a frequent value in `sort_ns`, and remaining aggregation and single-use teardown in `group_ns`. A terminal histogram with no scatter charges the work to aggregation. `scratch_bytes` is space requested by this call. Batch capacity can exceed it and is visible in `scratch.capacity`. Neither number includes the caller's column or stack. External elapsed time is the relevant end-to-end metric.

## Algorithm and proof

Let $B$ be width, $n$ the served rows, and $h_d$ the number of unordered pairs of **different rows** whose XOR has bit length $d$. Width zero includes equal keys. With no free labels the denominator still uses the full requested pool. The ordered support at prefix length $i$ is

$$
 M_i = n + 2\sum_{d=0}^{B-i}h_d .
$$

For a group agreeing above its next digit, histogram that digit. The bins are aligned consecutive binary intervals. Two neighboring bins of sizes $a,b$ contribute exactly $ab$ pairs sharing the upper part and differing in the lowest bit of this digit. Replace each pair of bins by its sum and repeat one bit higher. Every pair lying in different bins is assigned exactly once, when its two paths first meet. Only pairs lying inside one original bin remain. Partition the native keys and apply the procedure within each nontrivial bin. Sorted data already have the necessary layout. A single repeated value contributes $n(n-1)/2$ to $h_0$. At 12 rows or fewer, direct enumeration costs at most 66 comparisons per leaf. The distinct-count contribution of each leaf counts first occurrences only. Distinct counts add because no two sibling bins share a value.

For skewed input a short sample can nominate one frequent key. Count its frequency $f$ exactly. When $f\ge\lfloor n/2\rfloor$, charge its equal pairs, charge $f$ pairs per remaining row at the actual XOR width, and recurse on only the remaining rows. Missing a frequent key changes cost only. No density estimate enters the support.

With $n\le2^{24}$, offsets and group counts fit in uint32. Products are widened before multiplication and all totals fit in uint64 since $M_0\le2^{48}$. The implementation checks $M_0=n^2$ on return.

## Cost and limits

For a group of size $m>12$ the digit has at most $\lfloor\log_2 m\rfloor-1$ bits, capped at 10. For at most $2^{21}$ input rows the root cap is 8, limiting concurrent write streams. A group with a single occupied digit skips directly to its largest varying bit. At most one unary retry occurs before a split or termination. Each recursive descent consumes at least two bits, except for the final one-bit terminal. Sibling sizes sum to their parent size. Each level costs $O(n)$ work, so the bound is $O(n\lceil B/2\rceil+B)$. On the stated 1–64-bit domain this is linear in rows plus output bins.

This order of growth is optimal for mandatory exact support over arbitrary immutable columns. On the all-zero column with $n\ge2$, changing one unseen key to one leaves all observations unchanged but reduces $M_B$ by $2(n-1)$. An exact algorithm must inspect every row on that input and write $B+1$ bins. This gives a worst-case lower bound in the fixed-width word model. It makes no claim of a minimum cycle count or an optimal choice of digit widths.

The standard unsorted path writes $n$ native uint64 keys and reserves another $m_{\max}$ keys for the largest root child if that child exceeds the leaf cutoff. Descendants alternate that spare space with consumed parent storage. The scratch bound is $16n$ bytes. The heavy-key path uses $16(n-f)$ bytes. Already sorted columns need zero mapped scratch. At most 32 recursive frames hold two 1,024-element uint32 arrays each. Budget at least 512 KiB of thread stack in production builds, more for sanitizer instrumentation. A skewed split that evades the sample can approach the full scratch bound. The old index algorithm typically needs about $14n$ mapped bytes and can still be preferable under that memory constraint.

## Reproduction and interpretation

[wide.ndjson](wide.ndjson) contains single-thread calls in this shared Linux guest with nine visible logical CPUs, AMD EPYC 9V74 as reported, GCC 14.2 and native optimization. The baseline is the shipped index-radix auto mode. The two direct modes use a new mapping per query or a retained arena respectively. The harness first checks the baseline, warms all three methods, then rotates execution order. All three see the same read-only-by-contract in-memory column per case. Every call checks all 65 bins and the distinct count against the baseline. Timings include each whole kernel call. Input generation, file I/O, CLI formatting and the final release of a retained arena are excluded. Wall and thread CPU are both logged. These are local warm-input observations.

The harness uses deterministic pseudorandom keys, a repeated predecessor every eighth row, a shared 48-bit prefix, one value in 95% of rows, sorted distinct keys and a constant column. It exercises the full $2^{24}$-row input cap in a single timing trial per method after warmup. The high-water test can require about 500 MB across the input, reference and retained scratch. Run the benchmark as a separate single-process job.

| Rows and workload | Trials | Index ms | Direct ms | Retained ms | Index / retained |
|---|---:|---:|---:|---:|---:|
| 32,768 uniform | 7 | 0.770 | 0.309 | 0.253 | 3.05× |
| 1,000,000 uniform | 7 | 123.257 | 14.540 | 10.603 | 11.62× |
| 1,000,000 repeated predecessor | 7 | 114.952 | 16.795 | 13.411 | 8.57× |
| 1,000,000 shared 48 bits | 7 | 36.927 | 7.904 | 4.721 | 7.82× |
| 1,000,000 skewed | 7 | 26.110 | 2.852 | 2.558 | 10.21× |
| 1,000,000 ordered | 7 | 9.622 | 5.991 | 6.144 | 1.57× |
| 1,000,000 constant | 7 | 8.537 | 0.778 | 0.916 | 9.32× |
| 4,000,000 uniform | 3 | 502.929 | 76.703 | 49.307 | 10.20× |
| 16,777,216 uniform | 1 | 2,289.337 | 667.707 | 292.476 | 7.83× |

Times are median wall milliseconds except the single full-cap observation. Ratios use unrounded times. The ordered and constant paths do not need mapped scratch in either direct mode. Differences between their direct columns reflect timing variation.

At one million uniform rows, the baseline used 14,000,012 bytes of scratch against 8,032,648 direct. The retained path sustained 94.3 million rows per second, equivalent to 754 MB/s of distinct input. The top-level partition alone logically touches at least 32 MB across the input scan, histogram read, scatter read and output write. Descendant work adds more traffic. Actual DRAM bandwidth is unknown because repeated hits can remain in cache. The median retained phase timings were 0.63 ms validation, 3.64 ms top-level partition, 6.41 ms remaining work. Medians from different trials need not add. Subsequent optimization should target the inner histograms and small leaves. At the full row limit retained scratch was 134,352,136 bytes against 234,881,036 and retained throughput was 57.4 million rows per second. Fresh mapping and first touch materially affected that trial.

## Controls

The optimized and ASan/UBSan builds each passed 12,000 independent quadratic histograms and 324 larger differential cases. Other cases include guard pages at all byte strides, a 65-bit fallback, malformed padding and size, misalignment, sorted-only rejection, empty input, duplicates and arena lifecycle. The CLI test compared the complete threshold CSV to the reference sort on an 11-bit column. Leak detection was disabled for the sandbox. The benchmark checked 264 timed histograms plus warmups. All of these checks concern finite arithmetic and software behavior.
