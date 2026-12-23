# Forge 2560 full-ring verification

The independent C verifier consumes the immutable Forge 2560 `ca/grid.bin` directly. Every run advances 16 full 524,288-site periodic rings through 65,536 synchronous steps, then compares every stored terminal state-3 indicator for sites 0 through 65,535. The workload represents 549,755,813,888 logical cell updates and 1,048,576 checked flags. The program never calls the changing-region generator, never consults `old.case`, and reads no solver artifacts. A matching grid establishes only the stored finite check.

## Reproduce

Use Linux x86-64 with GCC, OpenMP and AVX-512 F/BW/VBMI. Compile on the execution machine. Set CA to the directory containing the original `ring.c`, headers, `grid.bin`, `old.case` and `final/ring.txt` for the comparison. The standalone verifier needs only the binary grid.

```sh
CA=/path/to/Forge_2560/ca
gcc -std=gnu11 -O3 -march=native -fopenmp fast/ring_fast.c -o ring_fast
OMP_NUM_THREADS=3 ./ring_fast "$CA/grid.bin"
sh fast/check_ring.sh "$CA/grid.bin"
gcc -std=gnu11 -O2 fast/watch.c -o watch
for i in 1 2 3; do
  sh fast/bench_ring.sh "$CA" ./watch
done 2>ring_bench.jsonl
```

The checker expects exactly 132,096 bytes, consisting of 16 rows of 64 transition bytes in 0…3 and 8,192 flag bytes with the lowest site in the low bit. The grid used here has SHA-256 `d64aacac64733f74445c53a769d0f2b72827b31269a5b1e291e3a00ae7c45b47`. Supply a stable regular file. Truncation during a live read-only mapping can cause SIGBUS. Wrong flags return status 1 and report the first mismatch per rule. Invalid input returns 2. OpenMP schedules one rule per job.

## Measurements

Shared sandbox, exposed AMD EPYC 9V74, CPUs 0–8 allowed, GCC 14.2.0. The wrapper records one process per invocation, including startup, input validation, all updates, verification and exit. The original also reads its legacy case. The harness checked stdout against the saved reference each time. The table gives three-run medians, with observed wall-time ranges. CPU time sums user and system time across threads. Peak RSS is per process.

| Implementation | Threads | Wall s (range) | CPU s | Peak RSS KiB |
|---|---:|---:|---:|---:|
| Original | 3 | 9.539 (9.351–12.087) | 26.984 | 3,968 |
| Original | 9 | 5.966 (5.038–7.154) | 33.768 | 10,292 |
| Fast | 1 | 4.667 (4.639–4.992) | 4.658 | 1,412 |
| Fast | 3 | 2.144 (1.987–2.947) | 5.625 | 2,452 |
| Fast | 6 | 1.426 (1.412–2.509) | 7.132 | 4,008 |
| Fast | 9 | 1.844 (1.167–2.385) | 7.760 | 5,552 |

At equal thread counts, median elapsed time improved by **4.45× at three threads** and **3.23× at nine**. Six threads had the lowest median wall time. Nine gave the fastest individual run, with 1,294 median involuntary context switches versus 590 at six threads. The timing ranges overlap and load varied in this shared environment. Start with six for one isolated replay, or three when sharing CPU with other work. Recheck on the target host. The wrapper observed all requested thread counts and zero major faults across these 18 runs.

## How the loop works

- Store site `j + 8192*k` in byte lane k of aligned vector j. This gives the interior loop three neighboring aligned vectors. The original implementation loaded three overlapping unaligned vectors per step and wrote a second ring.
- Use a different two-bit field for each value of j modulo three. Neighboring fields are disjoint, so one ternary OR produces a 6-bit index for a byte permutation. Three tiny permutations of the original rule table absorb the bit order and encode each next state in the appropriate field. This replaces repeated shifts and adds in the inner loop.
- Unroll three columns and fuse four time steps. Four sliding windows keep intermediate values in registers. Every three input vectors produce three final output vectors after 12 vector updates. Reads advance ahead of in-place stores. The final partial group writes one unused vector in scratch space.
- A four-step radius-one rule needs four old columns across each boundary. Before each block, rotate these columns by one lane with wraparound, then adjust the two-bit field for the new virtual column. Because 8,192 is 2 modulo 3, the field changes at this seam. All shifts stay within the original byte. This preserves the full periodic light cone, including the link from site 524,287 back to zero.
- Per active rule, the process maps 524,288 bytes plus five 64-byte halo vectors in anonymous private memory. No scratch data is persisted. Only the read-only grid is file-backed.

## Independent numerical and negative checks

The kernel uses exact two-bit transitions with no floating point. The differential test generates 32 random full initial rings, three directional or identity rules and 29 random rules. It compares **every state** at steps 4, 8 and 12 against a scalar circular update under both optimized and ASan/UBSan builds. The CLI tests also exercise an empty file, an out-of-range transition and a flipped expected response bit using temporary copies. The complete grid replay verifies the terminal indicator for every recorded site. The original data does not encode the other terminal states.
