# Forge • shared gates and two live cuts

[Crossing.md](Crossing.md) gives a conditional construction with the count of large coordinates removed from the leading price. It reaches fraction $2^{-(0.6465525722+o(1))L}$ at $2G$, with constant live width at the two prescribed boundaries. The target $2^{-0.6L}$ at that price remains open. [Native.md](Native.md) gives the modular construction, [Selector.md](Selector.md) proves the rounding obstruction, and [Groups.md](Groups.md) reuses actual row factors across normalized products and quotients. [research.json](research.json) links these claims to the preceding work.

## Run

From the repository root on 64-bit Linux with GCC, make, GMP development headers and jq installed, use the following commands. The core library uses libc. GMP is a test oracle. The default build targets the current machine. Use `CFLAGS=-O3` for a portable build within the target architecture. Keep assertions enabled for the controls.

```sh
make -C reuse -j3
make -C reuse test
make -s -C reuse bench > /tmp/forge-bench.ndjson
cd reuse
d=$(mktemp -d)
./rows_check packed-groups >"$d/word.fg"
./observe "$d/trace" word ./gateaudit "$d/word.fg" 2000 16 >"$d/plans"
jq -s 'map(select(.feasible>0)) | min_by(.gates)' "$d/plans"
jq -s -f observe.jq "$d/trace"
./prefix_check seeds 16 >"$d/seeds"
./prefix 16 3030 "$d/seeds" >"$d/support.csv"
```

The test and fuzz targets run the same deterministic suites, native and with ASan/UBSan. Leak detection is disabled here. No Python, C++ or network is needed. Use a new path for each log. The observer never overwrites a file. For the public C API link `libreuse.a` and include [gates.h](gates.h) with the path to [stage.h](../fast/stage.h), or [prefix.h](prefix.h).

## A real word calculation

The small control fixes $n=4$, $x=5$, $y=13$, $m=65$, $k=36$. It computes CRT weights and the two tail steps, then emits a zero/one addition and multiplication DAG for 19 **signed readings** of the terminal calculation. It charges the group powers, cofactors and common base inputs by constructing each as an integer, including $K,C,H_R$. The two output lists separate the common and first selected data from the second selected data and inclusion quotient. This is one word subcalculation. It excludes the rest of the history, the order and digit certificates, the derivation constraints on the base data, and the nonnegativity auxiliaries. The test capacities below are engineering choices unrelated to the asymptotic cap.

The four arguments to `rows_check` give the following measured constructions. All use the same 19 integer readings. Binary uses doubling and optional addition of one. Packed builds the 0 to 256 digit table from one and uses base-256 Horner steps, rebuilding the table near each 2,000-gate boundary. Both methods charge the table or the doublings. The grouped versions build the cofactor inputs and then compute the readouts. Direct versions build all readings independently. [rows.ndjson](rows.ndjson) records the plans. The unparameterized check replays every retained raw wire value with GMP after each optimization.

| Mode | Stage cap | Original gates | Global gates | Local gates | Best local live widths | Legal local cut pairs with limit 16 |
|---|---:|---:|---:|---:|---:|---:|
| binary | 9,100 | 80,033 | 79,938 | — | — | 0 |
| groups | 9,100 | 27,253 | 26,251 | 26,692 | 7 and 11 | 185,745 |
| packed | 2,000 | 15,365 | 13,576 | — | — | 0 |
| packed-groups | 2,000 | 5,798 | 4,761 | 5,272 | 7 and 13 | 208 |

A missing local plan means that even ignoring width, the original order could not fit three stages. The packed grouped global plan needs 261 and 257 live wires at its best cuts. Retain the local plan for this fixture. Its best cut positions are 1,989 and 3,967. Peak width **inside** the stages is 256. Applying a width cap everywhere would discard the working solution. The measurements compare implementations and give no minimality certificate.

## Input and accounting contracts

* [gateaudit.c](gateaudit.c) maps an immutable little-endian FG01 regular file read-only. Its header is the four ASCII bytes FG01 and three uint32 counts for gates, left outputs and right outputs. Follow with contiguous triples of uint32 operands a, b and operation (0 plus, 1 times), then the left and right uint32 output IDs. Gate index i creates ID i+2. Both lists must be nonempty. Up to eight million gates and eight million output pointers are accepted. Syntax, topology and exact lengths are checked. The command emits NDJSON for original, global and when applicable local plans, with mapping and wall time on stderr. Zero feasible plans is a valid measurement. A candidate is usable only when its own feasible count is positive. See [GATES.md](GATES.md) for costs, cut semantics, counterexamples and replay benchmarks.
* [prefix_main.c](prefix_main.c) accepts B, the total pool size, and an immutable regular file with exactly one unsigned big-endian seed per **served label**, each padded on the left to ceil(B/8) bytes with zero unused bits. B is 4 to 65,536, total labels 1 to 4,294,967,295, served rows at most 2²⁴, file at most 256 MiB. Omit unserved labels from the file while retaining them in the denominator. The caller must ensure distinct prime labels and valid endpoint seeds. Equal seed values for distinct labels count separately. This tool cannot authenticate labels or submissions. An empty input yields zero support. Modes `sorted` and `reference` respectively require sorted input and use a comparison sort when needed.
* Both file tools reject symbolic links. Use versioned immutable snapshots. A concurrent truncation can fault a mapped reader. Mapped scratch is anonymous and discarded. The measurements create no durable data index. Mapping time excludes page faults on first touch. To preserve a run retain the input, compiler flags and output logs outside ephemeral storage.
* [Telemetry.md](Telemetry.md) explains the per-process and per-thread observer, overhead experiments, missing-counter behavior and six-thread Forge ring trials. This guest exposed nine logical CPUs and about 9.73 GiB of memory with no swap. Hardware counters were unavailable under the sandbox filter. Per-process CPU, faults, I/O, thread occupancy and scheduling counters remained measurable. Use the host probe and retest on each machine.

## Prefix algorithm and precision

An MSD radix pass orders row indices without moving wide keys. Already sorted files bypass it. Scan adjacent common-prefix lengths, maintaining an increasing stack. When a boundary closes, its two child sizes contribute twice their product at that exact prefix length. Equal-depth boundaries can merge in any binary order. Each distinct ordered pair is charged at the first node joining the two leaves. The diagonal contributes one per row at full length. A reverse cumulative sum yields support at every prefix. The scan after sorting is linear in bytes examined plus B, using O(B) stack space. Worst-case radix work scales with row count times key width. The unsorted path uses a 32-bit permutation, scratch indices and disjoint pending spans. Integer counts fit in uint64.

The CSV compares density alone to $2^{-0.6L}$ using the existing [outward-rounded Q44 intervals](../lanes/crossing/price.h). A zero-crossing interval is reported as unresolved unless exact power-of-two arithmetic decides the comparison. Gate feasibility is independent. The 16-bit smoke test uses the least root of $1+x^2$ for each eligible prime and is only a seed fixture. Of 3,030 prime labels, 1,511 are served. Prefix zero has 2,283,121 ordered pairs. Full width leaves 1,511 diagonal pairs.

[Prefix trials](prefix.ndjson) use one million 64-bit rows, including duplicates, nine trials per mode, with the two unsorted modes in alternating order. Median elapsed times were 304.59 ms for comparison sort, 94.82 ms for radix and 16.78 ms on preordered input. Median radix ordering took 74.80 ms. The sorted time excludes upstream sorting. Radix used 14,000,012 bytes of mapped scratch in this run. Sorted used 520 bytes. Comparison sort used 4,000,520 mapped bytes plus any libc workspace. All histograms agreed. These are local measurements.

## Regression coverage

The deterministic controls compare 15,000 prefix matrices in two modes with exhaustive ordered pairs and check 20,000 prices against long double. The DAG suite checks 20,000 generated DAGs and 40,000 rewrites against slower width and arithmetic oracles. Arithmetic checks include 6,320 terminal sums, 11,664 selector cases and all 81 honest bit inclusions through width four. Process tests cover malformed records, unavailable counters, log privacy and exit propagation. The finite controls exercise the implementations separately from the manuscript-dependent claims.
## Independent build from the private archive

The [repeat trials](recheck.ndjson) used the clean GitHub archive at 6a690f7. All gate counts, legal cut counts and live widths in the word comparison reproduced exactly. The repeated-product control ran in 64.77 ms per batch before optimization and 29.60 ms after a 35.66 ms global build. On this run the first batch alone did not recover the setup cost. For the low-repetition control the corresponding times were 45.54 ms, 52.79 ms and 61.23 ms. Keep both plans available and amortize preprocessing over repeated replays only when a measured saving exists.

The one-million-row prefix medians on this repeat were 398.19 ms for comparison sort, 145.18 ms for radix and 21.04 ms for preordered input. The ordering of the methods persisted in both runs. No portable timing guarantee follows.
