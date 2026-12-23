# Exact replay across many moduli

The stage-local 5,272-gate word from [the preceding study](../reuse/README.md) replays in **12.584 microseconds across 64 primes** on this guest after preparing the plan. That includes all 38 nonnegative output wires. The fastest direct scalar reference took 772.161 microseconds. The same vectorized evaluator without constant or chain fusion took 246.800 microseconds. Packing literals accounts for much of the gain.

The 97 replay instructions do **not** replace 5,272 gates in the proof. They evaluate its integer outputs modulo each supplied modulus. Pricing, checking both live cuts, choosing a legal DAG and validating the complete verifier remain separate operations. This is a small word fixture and time to evaluate a known DAG says nothing about finding an accepting one.

## Use

```sh
cd optimum
sh check_batch.sh
BENCH=1 sh check_batch.sh > /tmp/forge-batch.ndjson
cc -O3 -std=c17 -I../fast -I../reuse -c batch.c
```

The library needs libc and Linux anonymous memory mappings. The tests also use GMP to generate the real FG01 fixtures. Build without global instruction-set flags to retain CPU dispatch. Defining `FG_NO_SIMD` disables the optional x86 kernels. The scalar path uses unsigned 128-bit intermediates with a division fallback in the library. The benchmarking control requires compiler support for unsigned 128-bit integers.

```c
#include "batch.h"
/* Supply a valid FGView v, k moduli and an output allocation of
   capacity uint32_t elements. Release the owner even on run errors. */
FGBatch plan = {0};
int status = fg_batch_prepare(&plan, v);
if (!status) status = fg_batch_run(&plan, moduli, k, output, capacity, FG_AUTO);
fg_batch_drop(&plan);
```

Use one plan per concurrent caller. The compact tape is read-only after compilation and each owner reuses its own mapped scratch. Keep the plan for repeated calls. The original arrays can be released after preparation. Each list of gates and combined output pointers may have at most eight million entries. Inputs have the same wire numbering as [FGView](../reuse/gates.h). Zero gates with at least one constant output is legal. All gates, including unused ones, undergo reference and operation validation. The output in element `j*k+i` corresponds to pointer j in the concatenated lists at modulus i. The range is 2 through 4,294,967,295 inclusive, with repeats and composite moduli allowed. No primality test is implicit. The API rejects a short output capacity and invalid moduli before writing output. Arrays must be valid, correctly sized, disjoint and immutable for the call except for the output and owner.

## Algorithm and exactness

1. Scan every gate in order, count distinct consumers with saturation at two and mark natural values that provably fit uint32. Two such factors multiply without overflow in uint64. In the reverse sweep an output or a wire with multiple consumers marks a boundary. Drop unreachable arithmetic.
2. Fuse consecutive appends of the form $x2^s+d$ for $1\le s\le31$, $0\le d<2^s$. Recognize doubling, a multiplication by a power of two, or a private shift followed by an addition. The compiler stores the suffix as little-endian 16-bit words with one optional partial leading digit. The chain can start at a large variable or a known constant. A chain with r recognized shifts requires at most $\lceil(31r+32)/16\rceil\le 4r$ words. A private interior has no other use, so total work and storage are linear in input gates plus pointers.
3. For scalar evaluation use Horner in base $2^{32}$ after accounting for a possible partial digit. For SIMD evaluation group up to eight moduli in a vector. Four to seven remaining lanes use masked output stores, and one to three moduli use scalar evaluation. Precompute powers $2^{16i}\bmod p$ through the longest chunk, at most 512. A run becomes a dot product of digits with powers, followed by one Horner merge per chunk after the first. Four independent accumulators split the dependency chain. This reuses the same powers across all runs. A nearly empty set of literal runs leaves little to amortize the work.
4. For $0\le x<2^b$ set $m=\lfloor(2^b-1)/p\rfloor$. The difference $x/p-xm/2^b$ lies in $[0,1)$, so $x-\lfloor xm/2^b\rfloor p$ needs at most one subtraction of p. The scalar version uses $b=64$. The vector version uses $b=52$ and AVX-512 IFMA high and low products. Every lane with $p\le 2^{26}$ has product plus reduced addend at most $p(p-1)<2^{52}$. A 512-term digit dot product is below $2^{51}$ in this case.
5. If any modulus in the block exceeds $2^{26}$, use full 64-bit scalar products in vector lanes. A 512-term digit dot product remains below $2^{57}$, with each individual product below $2^{48}$. Reduce the high 52 bits of a general uint64 dividend first. Their provisional residue is below $2p$. Restoring the low 12 bits therefore gives a nonnegative number below $2^{45}$, ready for the one-subtraction path. All paths are integer only.

## An exact slot bound

For the **fixed compiled order**, treat the lifetime of each produced tape value as a half-open interval from its production to its last read. Inputs may be overwritten after being read at the same instruction. Final pointers survive until the output copy. When each live tape value requires its own vector slot with no spill, recomputation or value-based aliasing, the maximum overlap is a lower bound. The reverse allocator frees the current destination, then assigns slots to newly live operands, taking a fresh slot only if none is free. Each such increment realizes an overlap of precisely that size. The allocator therefore meets the lower bound. This is a storage optimum for a fixed order and representation. It does not prove an optimum over other schedules or over submission circuits.

The local word uses 36 slots (2,304 mapped scratch bytes) and a 4,332-byte compact tape. These byte counts exclude page rounding, caller arrays, compilation workspace and the vector power table of up to 32,832 stack bytes. Preparation scans and validates the full DAG on each new plan. Compilation needs a temporary wire and free-slot array plus capacity for steps and packed digits. On this build these initially reserve $44(n+2)+4m$ bytes for n gates and m output pointers, prior to compaction, apart from page padding. Long-lived scratch uses 64 bytes per slot. In scalar mode only the first four bytes per slot in aggregate are used.

## Measurements

[Recorded medians](batch.ndjson) came from GCC 14.2 at -O3, one process with one thread on the shared AMD EPYC 9V74 Linux guest. Each timing has nine trials following a warmup, with rotating order and repetitions inside trials as given in the log. All results use microseconds per complete batch. Inputs are consecutive primes starting at 1,000,003, except local32, which starts with the first prime at least 4,200,000,001. The local inputs have already undergone stage-local sharing. The first three direct controls use uint64 remainder throughout, conditional subtraction on additions, and conditional subtraction plus reciprocal reduction on products. Direct reports the fastest median among those three. Plain is the slot-recycled vector evaluator with reachable arithmetic preserved. Fused scalar disables vectorization in the compiled evaluator. Auto uses the eligible CPU route. Preparation covers the fused plan only, including memory mapping and compaction. All replay timings are warm. File loading, fixture generation and DAG selection are outside the timing.

| Input | Moduli | Direct µs | Plain µs | Fused scalar µs | Auto µs | Prepare µs | Batches to recover setup |
|---|---:|---:|---:|---:|---:|---:|---:|
| packed-groups | 1 | 13.660 | 14.062 | 2.814 | 2.971 | 55.683 | 6 |
| packed-groups | 8 | 106.439 | 32.971 | 25.071 | 2.626 | 85.378 | 1 |
| packed-groups | 64 | 865.404 | 261.013 | 218.225 | 21.546 | 55.213 | 1 |
| local | 64 | 772.161 | 246.800 | 139.768 | 12.584 | 77.987 | 1 |
| local32 | 64 | 791.183 | 304.942 | 143.981 | 15.661 | 76.505 | 1 |
| groups | 64 | 4,211.863 | 1,221.397 | 161.116 | 18.883 | 311.898 | 1 |
| mixed | 64 | 12,832.441 | 3,496.094 | 16,337.464 | 3,563.055 | 1,952.439 | 1 |

The threshold estimates the first integer batch count r with prepare + r × auto strictly below r × direct, using separate medians. Zero in the log denotes no estimated recovery. Local reached 61.4× relative to direct and 19.6× relative to plain. Including preparation gives about 8.5× over direct on the first 64-prime batch by summing medians. A single modulus on a new graph favors direct evaluation. The 65,536-gate synthetic mixed chain had only 1,080 packed digits, the plain vector control slightly beat fusion and fused scalar regressed against direct. Prefer plain for this workload. Timings vary with scheduling, cache behavior and compiler. The slot theorem provides a storage bound, with no claim of maximum CPU throughput.

## Checks

The native, forced scalar and ASan/UBSan builds each run 12,000 deterministic random DAGs, malformed-reference and malformed-operation checks, duplicate and constant outputs, short-capacity rejection, mixed-width moduli, edge words, 31-bit shifts, long runs of all-zero and all-one suffix bits, and both real FG01 fixtures. The oracle uses independent unsigned 64-bit remainder at every original gate. Each returned output is compared, including the final partial SIMD block. A separate interval overlap sweep checks the plain allocator. Leak detection was disabled in this guest. Each timing variant is checked against the direct original calculation after its repetitions.

## General private chains

The optional `fg_batch_prepare_mixed` entry point also handles alternating multipliers and addends from arbitrary uint32 table values. It traces backward through at most 192 operations with one small operand per gate. Only the initial gate of the trace can have multiple consumers. If the trace reaches a known small literal after at least three operations, it constructs the exact constant with little-endian uint32 limbs. Otherwise it falls back to the ordinary appending rules above. Each limb product plus carry fits in uint64, and each operation adds at most one limb. The serialized digits therefore take at most $2(k+1)\le4k$ uint16 words for $k$ absorbed operations. The bounded lookback and per-chain length ensure a linear worst-case build cost in the gate count, with a higher constant than the binary-only route.

[mixed.ndjson](mixed.ndjson) uses the same warm benchmark protocol for the 1,587-gate fixed-radix program and 1,140-gate joint program. Entries tagged `radix` and `joint` use basic appending, while `radix-mixed` and `joint-mixed` enable general private chains. Every timed method is compared against the independent direct integer evaluator. On joint.fg and 64 small primes, ordinary appending took 40.287 µs, plain SIMD took 47.187 µs and general chains took 9.507 µs. General compilation took 61.974 µs in this warm run. The [separate CLI trace](replay.ndjson) also includes file mapping, output and cleanup. Different moduli and process setup give different timings.
