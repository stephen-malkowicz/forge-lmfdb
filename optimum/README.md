# Forge | Three stages at width 16

For the [four-row word](../reuse/README.md) the best exact construction here uses **1,140 gates**, with **380 in each stage**. Both designated boundaries carry 16 wires. Only one cut pair works under those limits. The earlier stage-local construction used 5,272 gates at the same width limit. Both produce the same 19 signed integers. The new program shares 1,092 gates between the two output lists. Merging one more repeated expression would push the second cut to 17 in the global rewrite tested.

| What we can certify | Result |
|---|---|
| Fixed-radix full-table model with original kernel | Exact optimum 530 per stage |
| Joint sparse-table menu with revised kernel | Exact optimum 380 per stage |
| Any positive zero/one addition and multiplication program for these readings | 34 to 1,140 gates total. Stage cap 12 to 380. |
| Arbitrary batches on one fixed labeled table and positions | Matching worst-case order $\Theta_{F,C}(mn/\log n)$ under the stated range |
| Infinite legal crossing at $2G$ and $2^{-0.6L}$ | Open. The complete true endpoint remains missing. |

Read [Optima.md](Optima.md) for the precise optimization domains, proof of the lower bound, and search exhaustion. [Rows.md](Rows.md) derives the shared row construction and cost of allowing position permutations. [Bounds.md](Bounds.md) addresses natural slack witnesses separately. [research.json](research.json) connects these results to the previous knowledge base. This directory is a self-contained build target inside the repository and uses the existing Forge reader and gate auditor.

## Reproduce

From this directory on little-endian 64-bit Linux use GCC with GMP development headers, make and jq. Compilation of the search driver uses OpenMP by default. Set `OPENMP=` for serial search or `OMP_NUM_THREADS` to limit concurrency. The replay library has runtime CPU dispatch. Build it without a global architecture flag to keep its generic fallback. The controls keep assertions enabled.

```sh
make -j3
./terminal verify
./terminal floor
./terminal bands 15
./terminal joint 6 emit > /tmp/forge-joint6.fg
cmp joint.fg /tmp/forge-joint6.fg
./terminal joint 7 emit > /tmp/forge-joint7.fg
cmp joint.fg /tmp/forge-joint7.fg
make test
make deep
make -s bench > /tmp/forge-bench.ndjson
```

The supplied [joint.fg](joint.fg) and [word.fg](word.fg) are binary FG01 data. Verification regenerates the independent mathematical reference with GMP, replays the saved data over natural integers and audits cut feasibility. It skips the long search. Regeneration compares raw integer output wires across local rewrites and signed readings against the reference. Different C compilers may evaluate independent operand expressions in different orders. The byte comparisons refer to the shipped GCC build order.

| Command | Work |
|---|---|
| `./terminal`, `./terminal products` | Full-dictionary width sweeps |
| `./terminal beam emit 16` | Bounded frontier of residuals, binary graph on stdout |
| `./terminal quick`, `split`, `defer` | Separate smaller last dictionary. The last regenerates the 415-cap program with `emit`. |
| `./terminal sparse` | Select combined head lengths before dictionary optimization |
| `./terminal joint 7` | Optimize all choices in the seven-operation suffix menu. Horizons 4–7 supported, default 4. |
| `./terminal floor`, `./terminal bands 15` | Minimum signed separation and 15-gate prefix exclusion |
| `make test`, `make fuzz` | Deterministic native and sanitizer checks, including scalar fallback |
| `make deep` | Adds beam checks, sparse search, regeneration of both fixtures and a sanitizer run of the joint search at horizon four |

The joint search used 14.26 seconds at horizon six and 39.85 seconds at seven on the shared sandbox, producing identical files. The searches use at most nine workers. The hash tables check full integer equality before reuse. [residues.h](residues.h) groups small divisors under common multiples fitting machine words, with one exact correction after reciprocal multiplication. All gate prices, threshold logic and signed equalities avoid floating-point comparisons.

## C library and hot paths

[batch.h](batch.h), [wide.h](wide.h) and [schedule.h](schedule.h) expose the reusable components in `liboptimum.a`. Include `../fast` and `../reuse` on the header search path. The search and exact oracle use GMP. The library itself needs no GMP or OpenMP.

| Work on this guest | Control | Optimized | Ratio |
|---|---:|---:|---:|
| All 38 output wires of joint.fg across 64 primes, median warm batch | 204.035 µs | 9.507 µs | 21.46× |
| Previous 5,272-gate graph across 64 primes, median warm batch | 772.161 µs | 12.584 µs | 61.36× |
| Uniform 64-bit prefix support, one million rows, retained scratch | 123.257 ms | 10.603 ms | 11.62× |
| Uniform 64-bit prefix support, 16,777,216 rows, one full-cap observation | 2,289.337 ms | 292.476 ms | 7.83× |

[Batch.md](Batch.md) and [Wide.md](Wide.md) give the algorithms, resource bounds, alternative cases and methodology. The 64-prime control is the fastest of three direct scalar evaluators for that same graph. [mixed.ndjson](mixed.ndjson) records the new graph under `joint-mixed`. The 306 compiled replay instructions, 50 vector slots, 6,726 tape bytes and 3,200 scratch bytes describe the execution plan only. In particular no compilation step discounts the 1,140 proof gates. The two cuts bound designated checkpoints. The maximum live width between them is 88.

### Running mapped files

```sh
./fg-run joint.fg moduli.u32 mixed > residues.u32 2> run.ndjson
./wide 64 1000000 seeds.u64be > support.csv 2> support.ndjson
```

Supply immutable regular files. The modulus column is nonempty little-endian uint32 values of at least two. Output is little-endian uint32 residues in pointer-major order, then modulus order. Adjacent output pointers encode the signed difference. The column limit is 64 MiB and the output limit is 256 MiB. Modes are `mixed` (default), `binary`, `plain` and `scalar`. Scalar forces scalar execution of the mixed plan. Seeds for the separate support tool are big-endian with zero high padding.

A [single CLI trace](replay.ndjson) with 64 copies of UINT32_MAX gave 17.8 µs mapping, 161.7 µs preparation, 19.9 µs replay and 43.0 µs write and cleanup in mixed mode. Plain won that one-shot trace at 158.5 µs overall versus 242.4 µs. These are separate from the warm prime medians. Keep the compiled plan for repeated work. Mapping is lazy, and first touches can appear in later phase times. Immutable file mappings and private anonymous scratch can be discarded. A saved FG01 file persists on its backing storage. Standard output flushes through libc with no explicit disk durability barrier. The caller controls where data are stored and whether publication needs an atomic rename and fsync. Do not truncate a live mapping.

The arithmetic checks cover a small word, exact modular replay and verified prefix counts given input labels. They do not authenticate labels, verify an entire history, or establish a P versus NP separation.
