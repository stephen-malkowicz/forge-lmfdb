# LF first-zero range counts

`lf_range.c` adds two optional paths to Forge without changing the LF image format or the existing `lf_count`. Both count rows with a stored binary64 first zero in the half-open interval [lo, hi). Missing values, NaN bounds, reversed and empty intervals yield no matches. Duplicate values retain their multiplicity. These comparisons preserve the precision of the stored doubles. They cannot recover decimal digits lost at ingest. Use the usual IEEE floating-point environment, including gradual underflow, with fast math disabled.

- `lf_count_fast` dispatches at runtime on x86 GCC or Clang to four unrolled 512-bit loads, ordered compare masks and scalar population counts when AVX-512F and POPCNT are available. It uses whole vectors followed by a scalar tail, and delegates unsupported CPUs and short inputs to `lf_count`. Compile for a baseline ISA when moving executables between CPUs.
- `lf_index_build` makes a private anonymous mapping of eight bytes per present value, rounded to pages. It sorts in place with a three-way partition, insertion sort for short runs and a depth cap with libc sort fallback. It then marks the mapping read-only. `lf_index_count` interleaves two binary searches, taking logarithmic time. The index is a volatile snapshot and survives closing the LF image in the same process. Rebuild for a new image and call `lf_index_close` after the final reader. Its extra allocation and sort pay off with repeated queries. Cache a single answer directly when an identical interval repeats on an unchanged snapshot.

Compile from the repository root, linking the new object with the normal library. The example below also runs the independent checks and benchmarks a verified local image.

```bash
make libforgelf.a
gcc -O3 -std=c17 -Isrc -c fast/lf_range.c -o lf_range.o
ar rcs libforgerange.a lf_range.o
bash fast/check_range.sh "$image" >range.jsonl
LF_ONE_VECTOR=1 bash fast/check_range.sh "$image" >one-vector.jsonl
```

Use `-Ifast -Isrc` when including `lf_range.h` and link `libforgerange.a libforgelf.a -lcrypto -lm` in that order. The image argument is optional for tests. With it, the script runs a single-thread native benchmark. `-fopenmp-simd` enables the original scan's vectorization without starting a worker pool.

```c
LFIndex idx = {0};
if (lf_index_build(&idx, &view) == 0) {
    size_t row_count = lf_index_count(&idx, 3.0, 8.0);
    /* Further intervals on this snapshot can reuse idx. */
    (void)row_count;
    if (lf_index_close(&idx)) perror("lf_index_close");
} else {
    perror("lf_index_build");
}
```

## Validation and timing

Each run compares the two new functions and baseline to a scalar oracle in 607,776 deterministic tests per build. The tests use random binary64 bit patterns, subnormals, signed zeros, NaNs, infinities, duplicate and adjacent values, sorted and adversarial inputs. Lengths 0 through 257 end immediately before an inaccessible page to catch tail overreads. The script exercises ASan and UBSan, a compile-time fallback and an optimized native build. Leak checks default to disabled for the sandbox.

The benchmark reports median nanoseconds per batch over seven samples, rotating the order of the four methods. Small scan and warm-index batches are repeated to amortize timer calls. Each fresh batch actually builds, queries and unmaps its own index. Indices built for other benchmark paths can warm the allocator. Query generation, image open, verification and differential comparisons are outside these timers. Fixed queries repeat [3, 8). Varying endpoints come from a deterministic grid in [0, 10]. The synthetic test image from `tests/scale.c` contains 10,000 rows with nine distinct present values. The second workload uses a generated high-cardinality binary64 column of equal length. Both have 1,000 missing rows and require 72,000 index payload bytes.

Observed median batch times in microseconds with varying intervals on this shared Linux sandbox, GCC 14.2, `-O3 -march=native`, one thread. The original uses the existing SIMD pragma. The fresh index column includes sorting and release.

| Data | Queries | Original | AVX-512 | Reused index | Fresh index |
|---|---:|---:|---:|---:|---:|
| Nine values | 1 | 1.22 | 1.09 | 0.023 | 91.91 |
| Nine values | 64 | 78.98 | 74.37 | 1.79 | 86.83 |
| Nine values | 256 | 311.37 | 297.04 | 6.90 | 85.98 |
| Nine values | 4,096 | 5,082.81 | 4,748.01 | 176.20 | 297.46 |
| Random | 256 | 425.09 | 341.16 | 14.34 | 850.69 |
| Random | 1,024 | 1,178.84 | 1,176.99 | 114.85 | 892.30 |
| Random | 4,096 | 6,274.02 | 5,113.54 | 757.79 | 1,657.23 |

The fresh index first beat both scan paths at 256 sampled queries for the duplicate-heavy image and 1,024 for the random column. Changing cardinality changes the build cost enough to avoid a universal cutoff. At 4,096 varying queries, four-vector scanning saved about 7% versus the existing image scan. The separate one-vector run was within 1% of its own image baseline. Host timing drift across those runs was large, so these measurements alone do not justify replacing the default path. The optional index changes the cost per query much more substantially.

`range_results.ndjson` includes both runs. The metadata line for each data set gives its vector setting. `ref_ns`, `fast_ns`, `reuse_ns` and `fresh_ns` correspond to the four columns above. The test image SHA-256 was `adab97bfb48adff58d4d546755cee81ee8aff08c94926110d7e4311c738c7c55`.
