# Validation and performance

Run date 23 December 2026. The tests are offline and deterministic except for timing, system scheduling and temporary paths. A successful test run is evidence for the exercised inputs. It cannot establish correctness on every page or prove a statement about an infinite family.

## Reproduce

```sh
make sanitize
make native
make -s bench
objdump -d --disassemble=lf_count src/scan.o
```

The two rebuilds run the regression and fuzz suites. Both passed on the development host. The sanitizer build uses ASan and UBSan with leak detection disabled. The native build uses GCC 14.2, -O3, -march=native and -fopenmp-simd. The C arithmetic relies on IEEE comparisons with NaN and signed infinities. Avoid -ffast-math.

| Check | Observed result |
| --- | --- |
| Archived API pages | 3 labels, 289 positive ordinates, 300 coefficient slots, 220 integral slots |
| Exact rational audit | All 289 round correctly. Maximum absolute conversion error approximately 1.42 × 10⁻¹⁴. No collapsed gaps. [Report](../sample/precision.json) |
| Random decimal representations | 100,000 values across exponents −250 to 249, 11 exact halfway cases, 0 wrong roundings |
| API response validator | 102,116 checks including 100,000 seeded mutations, no live traffic |
| Packer | 1,024 mutated inputs isolated in child processes. 105 produced readable images and 919 were rejected |
| Image reader | 20,000 mutations. All 10,000 stale checksums rejected. The remainder exercised structural validation with recomputed checksums |
| Interval scan | 30,000 random cases including vector tails, NaN and adjacent bounds |
| Rank | All 65,536 binary 4×4 supports and 1,000 sampled 64×64 supports matched separate scalar elimination over both fields |
| Entropy and collisions | 378 randomized cases plus three stress controls against GCC binary128. Maximum absolute discrepancy 4.87 × 10⁻¹⁶ in the reported units |
| Knowledge index | 216 generated rows, four probes, reversed input and 23 invalid mutations. Verified local Pincer and DB64 source join separately |

The near-independence control exposed cancellation. The corrected divergence uses integer differences before conversion and a local series near equality. The test checks relative error against approximately 2.44402 × 10⁻²¹ bits on 262,144 samples. A loose absolute tolerance would miss this issue.

The JSON and mmap mutation tests exercise the ingestion boundary, offsets, counts, integrity and numerical behavior. An edited value with a recomputed digest may still represent a valid image. Rebuild from the pinned pages to validate semantic provenance. The tests are seeded mutation and differential checks, not an exhaustive search. Network behavior is tested with captured responses, constructed pagination and offline failure cases. A live narrow capture succeeded and a separate live request returned an HTML challenge. The client stops on the latter.

## What the benchmark measures

[Raw samples](benchmark.json) cover a deterministic synthetic image containing 100 pages, 10,000 rows, 1,000 missing first ordinates and a known count of 5,000 in [3,8). The file is 1,204,459 bytes. The scanned column alone occupies 80,000 bytes. One process alternates the order of two functions built from the same C source, using one warm-up batch per function and 15 timed batches per build. Both paths check every result. The scalar build disables tree vectorization and omits the SIMD pragma flag. The native loop showed AVX-512 packed comparisons on this host.

| Cost | Observed |
| --- | ---: |
| 2,000 native scans, median | 2.503 ms |
| 2,000 scalar scans, median | 18.218 ms |
| Ratio of medians | 7.28× |
| Pack process including publication, one observation | 59.78 ms |
| Open and validate, one observation | 2.60 ms |
| Linux peak RSS, packer / reader | 6,048 / 4,240 KiB |

The ratio applies only to the warm first-zero count. JSON, network, file creation, validation, GMP audit, probe and KB work are excluded from that ratio. A linker wrapper counted one direct image mmap and one munmap across 2,000 scans. It cannot count third-party library calls. The same cache and timing conditions may not hold for large collections. Holding one verified LF view across repeated queries avoids paying the open cost per scan.

## Cloud sandbox

The host reported Linux x86-64, AMD EPYC 9V74, nine allowed logical CPUs, 4 KiB pages, approximately 9.7 GiB RAM visible in procfs and no swap. The 20 GiB workspace volume had about 12 GiB available during inspection. The stack and locked-memory limits were 8 MiB each. The file descriptor limit was 16,384 and the kernel reported 65,530 mapping areas. The cgroup filesystem was unavailable, so the effective CPU quota and memory ceiling were unknown. These observations are transient.

The default scan is single-threaded SIMD. It does not require huge pages, mlock, perf counters or one mapping per row. The 32 MiB capture buffer is reused. The packer has two passes and a page-sized parser tree whose heap use depends on JSON structure. The GMP audit is a separate process. The KB adapter streams base metadata and holds a projected index for the current sample. That index, parsing overhead and page cache all consume memory independently of file size. Keep the default one-page budget while measuring a new family, then increase the cohort size only if measured headroom permits. Prefer a few build workers in a shared sandbox.

The host had the json-c runtime without development headers. The verification build used the matching Debian json-c 0.18 headers from an unpacked development package and linked the installed shared library. No root access or local package installation is required when the headers are available. For a normal Linux development installation use the packages in the main README.
