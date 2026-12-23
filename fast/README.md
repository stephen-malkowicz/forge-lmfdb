# Forge performance and staged crossing

**The full-ring verifier was the longest step in the measured Forge 2560 case.** At the same three threads it ran 4.45 times as fast after changing the layout and the update loop. The LF ingestion profile points first to JSON parsing and conversion. The file mapping call was small on this warm dataset.

**Proof status.** [Submission.md](Submission.md) constructs complete modular lists given a short accepting record for a fixed, slotted variant of the favorable core, with two narrow cuts and a higher price. An explicit failed integer power rules out this lift at the requested price under the stated counting assumption. [Core.md](Core.md) extends the scalar obstruction to a free rational parameter through the position and weight in an actual word test. The requested infinite lower bound remains open. [research.json](research.json) links the results to the prior knowledge base.

## Use the C tools

From the repository root on Linux, use GCC, make, jq, bash, OpenSSL, GMP and json-c development files. The root tests also use libcurl and GCC quadmath. Keep the original image immutable while mapped. A trace file may contain the child's own error text on failure.

```sh
make -C fast -j3
fast/watch host
fast/watch run count fast/forge.trace count image.lfm 3 8 2000 2>count.ndjson
sh fast/profile.sh >local.ndjson
jq -s -f fast/summary.jq local.ndjson
make -C fast checks
make native
make sanitize
```

The working directory for `profile.sh` is a fresh directory in `TMPDIR`. Set it to the actual target filesystem. Optionally supply an executable path as the first argument for a byte-for-byte comparison with a previous packer. Work and shared-memory measurements used the same GCC 14.2 `-O3 -march=native -fopenmp-simd` and the original CLI from commit `23c0fb9aa6f5751808fa153756010eaa39d10112`. Set `TRIALS` to change the 15 repetitions. Tests here used staged json-c headers with the installed libjson-c.so.5. The makefiles accept `CPPFLAGS` and `JSON_LIBS` overrides. Rebuild native objects on the execution machine. The optional ring target additionally needs x86-64 AVX-512F/BW/VBMI.

| Task | Change | Measured comparison |
|---|---|---|
| [Full periodic ring](Ring.md) | Aligned transposed states, three-column unroll, four fused time steps, one working ring per worker | 9.539 → 2.144 s at 3 threads. Best median 1.426 s at 6, then 1.844 s at 9 |
| [Eight-gate alignment](ALIGNMENT.md) | Compact state and reversible updates to occupied cells | 11.683 → 3.537 s. Traced peak RSS 62,976 → 18,372 KiB |
| [Two million catalog entries](Coverage.md) | Dense minima, ordered collapse or sparse radix as appropriate | 4.82–6.99× on the three two-million-row controls |
| [First-zero intervals](RANGE.md) | Runtime-dispatched AVX-512 or sorted read-only index | 4,096 varying queries, nine distinct values, 5.083 → 4.748 ms for SIMD, 0.297 ms including a fresh index, 0.176 ms reusing one |
| LF pack | Reuse source buffer, stage validated columns and check every digest again | 63.16 → 40.23 ms on the workspace. Median peak RSS 6,160 → 6,252 KiB |

Use the original LF API for infrequent scans. Use the additional index for many intervals over the same snapshot. The fresh index first won at the sampled batch of 256 queries on the small-cardinality image and 1,024 on a higher-cardinality control. Keep hashing and validation at snapshot open. Reuse one verified view across batches and retain its lifetime through the last reader.

### What the end-to-end traces show

[ca.ndjson](ca.ndjson) replays the original 2,560-position problem with parameters 330, 2120, 4, 5, 240. Reproduce with `sh fast/ca_profile.sh /path/to/Forge_2560/ca 3` against the private source archive. It builds in a temporary directory and compares the generated binary grid, CSV, both ring outputs, case, log and verifier report against the originals. The two ring runs are alternatives for the same step. Excluding compilation and file comparisons, the single trace had 1.241 s generation, 10.561 s original ring or 2.145 s optimized ring, 0.444 s solve and 0.484 s verification. The first two tasks used three threads. The latter two exposed one each. The original ring accounted for 83% of this sequence. Independent trials are in [ring_bench.ndjson](ring_bench.ndjson). The passing finite grid has 16 rules and 1,048,576 recorded flags. It gives no universal cellular theorem.

[work.ndjson](work.ndjson) and [shm.ndjson](shm.ndjson) contain the **same 1,204,459-byte image** generated from 100 local synthetic JSON pages containing 10,000 rows, 9,000 ordinates and 1,000 missing values. They include generation, image identity checks, pack, file and directory sync, reopen, source verification, scan, export, decimal audit and a two-page sample probe. No network latency is included. Four executable variants pack per trial. The three uninstrumented variants rotate order. The instrumented variant goes last. Every result must match the image byte for byte. Median times are per phase, so they need not add to the median of whole runs.

| Workspace stage | Median |
|---|---:|
| Parse 100 JSON pages | 11.08 ms |
| Validate and fill preliminary columns | 8.26 ms |
| Check 200 page digests | 2.65 ms |
| Sync file / sync parent directory | 2.36 / 1.11 ms |
| Copy validated prefix into final image | 0.60 ms |
| Map image during subsequent count | 5.32 µs |
| Digest that mapping, including first touches | 2.34 ms |
| Validate structure after digest | 0.062 ms |
| 2,000 warm scans in the count command | 2.75 ms |
| Whole count process with startup and validation | 9.20 ms |

The workspace uninstrumented pack varied from 29.36 to 62.88 ms. In tmpfs it took 32.02 ms median versus 53.18 ms for the original. The workspace count and packing runs recorded zero major faults. Cached reads, first accesses, digest work and writeback have different costs. These figures cannot establish physical cold-storage performance. The profile leaves shared caches alone. A single export to a local file took 38.35 ms and the synthetic exact audit took 27.61 ms. When a consumer needs only an aggregate, avoid serializing all rows.

[Catalog records](catalog.ndjson) and [range records](range_results.ndjson) document their separate finite workloads. Synthetic samples establish code behavior only.

## Storage and failure boundaries

* The default packer uses a reusable 32 MiB anonymous input buffer. It stages a prefix in an extra anonymous column mapping of less than 12 MiB virtual space, faulted as used. Admission stops before exceeding any conservative column limit. Every input is reread and checked against the first digest. A verified prefix is copied once, and the remainder uses two parses. `fast/forge.stream` or `-DLF_PREFIX=0` disables the cache. The complete output mapping, parser allocations and kernel page cache are additional. Limit concurrent pack jobs when headroom is low.
* The disposable index, bucket buffers and ring state are private anonymous mappings. Losing a process loses that state. A file in tmpfs can outlive one process, consumes memory and has no promise of surviving a restart. The sandbox reported no swap. A disk-backed image is reopenable during the workspace lifetime. This run establishes no persistence guarantee across sandbox disposal.
* Use a stable, trusted destination directory. Publication writes and syncs a temporary file, verifies it through a read-only mapping, hard-links it without replacement, removes the temporary name and syncs the directory. A late cleanup or directory-sync failure returns an error **after** the name may be visible. Verify that image before recovery. The filesystem and its backing storage determine the remaining durability guarantees. The packer requires a readable directory supporting sync and hard links. It never overwrites a mapped image. Keep source versions and important results in private durable storage.
* Linux [mmap](https://man7.org/linux/man-pages/man2/mmap.2.html), [msync](https://man7.org/linux/man-pages/man2/msync.2.html) and [fsync](https://man7.org/linux/man-pages/man2/fsync.2.html) describe the separate operations. Writable shared mappings require explicit synchronization for writeback. The reader uses a private, read-only view and publishing uses write plus fsync. Rust can use [memmap2](https://docs.rs/memmap2/latest/memmap2/struct.Mmap.html) with the same immutable-file discipline.

## Telemetry contract and limits

The host sample reports the guest's Linux 6.18.64, EPYC 9V74, nine online and allowed CPUs (0–8), reported nine cores and nine siblings per socket, 4 KiB pages, 9.73 GiB visible RAM, 4.77 GiB available, no swap and about 10.1 GiB workspace free. It saw five processes and five threads in that snapshot. Host load, physical topology and effective cgroup quotas are unknown. Use the measured six-thread result as a starting point only for this ring workload. Running several jobs each requesting all nine threads risks oversubscription.

* `watch host` reports whitelisted system fields and counts readable processes. Missing numeric proc fields use −1. Empty root cgroup values mean unavailable. They are diagnostics only. The logger never sends telemetry off-host.
* `watch run LABEL COMMAND ...` writes a JSON event to stderr with the child PID, exit code and signal, monotonic start and wall time, user/system CPU, peak RSS in KiB, faults, block-operation counters and context switches via wait4. Block counts are not bytes. The PID file descriptor sampler checks the direct child's thread count at roughly 5 ms intervals and can miss short bursts. A value of −1 indicates no observation. Wrap individual executables for attribution. The logger records the label, never the command arguments, input rows or environment. Child stderr is passed through.
* `forge.trace` adds serial CLI phase aggregates, including counts, requested bytes, total nanoseconds and first/last monotonic times, to stderr. Join by PID within one profile and sort by first time for chronology. Calls can interleave. The first-to-last span is not the aggregate cost. Error paths may yield partial phases. The ordinary build compiles out these sites. Clock reads and sampling add overhead. Neither CPU cache misses nor kernel-internal I/O latency were measured.
* For alignment set `FORGE_TRACE=1`. For the coverage scanner set `FORGE_COVER_TRACE=1` and take the last stderr line. These switches are opt-in. [Ring.md](Ring.md) gives the independent full-grid checks.

## Gates and validation

[stage.h](stage.h) and [stage.c](stage.c) expose `forge_width`. Each wire is either zero, one or an ordered addition or multiplication. Supply all final output pointers for both lists. A single reverse pass measures live wires at the two rounded thirds and the peak, in linear time with one anonymous byte per wire. Repeated equal values on separate wires may overstate value width. This is a sufficient width check. It does not certify missing outputs, primality or the verifier equations.

[stage_check.c](stage_check.c) checks 20,000 random DAGs against an explicit cut scan, invalid references and operations, and 2,000 GMP evaluations of one screened width-power component. For exponent 4,095 and primes 1,009 and 1,013 the lifted component cost 66 gates at widths 2 and 3. The exact power cost 49 gates at widths 1 and 3. These partial lists cannot enter the full coverage count. [core_check.c](core_check.c) independently checks native row arithmetic and interpolation.

Root native and ASan/UBSan tests passed, including 100,000 decimal ordinates with 11 ties, no incorrect rounding or collapsed gaps, 20,000 image mutations, 30,000 scan comparisons and the probe and KB tests. The two sample pages had 289 inexact binary64 conversions, zero wrong roundings and a maximum directional error near 0.4999152 ulp. The checks also cover mixed prefix/stream execution, a changed second read, sync failures, refusal to replace an image and child status propagation. See the linked kernel reports for individual differential tests. Sanitizer runs disabled leak detection. The measurements are local to this sandbox.
