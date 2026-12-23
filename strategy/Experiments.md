# Twelve minimum viable experiments

Each card ends in a decision. E00, E03 and E05 protect the reliability of the other experiments. Start E01 and E09 design immediately. Hardware and arithmetic work need not wait for live data. Durations below the first measured scale are intentionally bounded by fixtures, not by guesses about sandbox uptime. [Fitness.md](Fitness.md) governs promotion and [Backlog.csv](Backlog.csv) supplies dependencies.

## E00 · Can a wrong result pass?

**Given** the original three-row snapshot and level-23 fixture, repeat two clean repacks, verify all references, then run the five [negative controls](Audit.md) in isolated trees. Capture unmodified and perturbed results, return codes and selected suite list. The guard mutation must fail for a wrong count, not a syntax or build failure. Assert full output handling under /dev/full, fake metadata rejection, a forged probe blocked by replay, and a simulated header change rebuilding all consumers.

**Decision** · The initial audit reproduced all five gaps. Keep new evidence promotion disabled until all five fail for their intended reasons and all matching valid controls succeed. A legacy navigation path may accept incomplete records with an explicit lower evidence status.

## E01 · When does preparing a replay plan pay?

**Minimum** · Freeze `optimum/joint.fg`, the same ordered block of 64 consecutive primes beginning at 1,000,003 for every mode as in [batch_check.c](../optimum/batch_check.c) and a second block of 64 copies of UINT32_MAX. Use one shared output sink and the same graph on plain, mixed, binary and scalar. Try R=1,2,8,64 repetitions per open. Compare cold process, retained plan and execution only. Outside the timer cross-check all 38 × 64 output values against independent GMP residues.

**Extend only if informative** · Boundary k=1,3,4,7,8,9,257, mixed moduli including both sides of $2^{26}$, duplicates and composites, then the older stage-local graph. Fit the selection policy on a subset of fixtures. Validate unseen batches and an unknown R. Log tape, scratch, result bytes and scalar tails.

**Decision** · Adopt an automatic policy only after the controlled performance gate. If there is no stable crossover, preserve explicit modes and publish the table. Return the fastest verified mode per workload even if no automatic policy wins.

## E02 · Which stage dominates ingestion?

**Minimum** · Replay the archived sample and the synthetic 100 × 100 corpus on the same filesystem with stream and prefix packers. Use a fresh destination per run. Include full validation, audit and result publication. Compare one reopen per query against one verified view for 2,000 queries. Run a second read-only timing with aggregate-only output to separate export overhead. Hold the required deliverable fixed in each comparison.

**Extend** · A larger variable-length coefficient cohort only after measuring peak resident memory. Compare tmpfs with workspace under a declared memory limit. No dropped caches. Separate decode, validation, fill, copy, digest, map, faulting, audit, serialization, file sync and parent sync.

**Decision** · Optimize the largest reproducible stage. At a 10% total improvement target, a phase representing less than 10% cannot deliver that by itself even if eliminated. Reject any candidate changing bytes, exclusions, failure behavior or numeric policy.

## E03 · Can we trust a cohort and its joins?

**Minimum** · Use the archived pages, constructed two-page controls, a 100-row budget stop and an empty terminal response. Validate every required field. Independently alter cursor, bytes, filters, table, timestamp syntax, record count, repeated ID, order, query, stop and file set. Interrupt staging before and after publication. Exercise two publishers for the same name.

**Real join** · Freeze [2-11-1.1-c1-0-0](https://www.lmfdb.org/L/data/2-11-1.1-c1-0-0). The displayed data gives an elliptic curve origin, a newform orbit and an embedding. Require one observation and three distinct edges spanning two Lhash strings. If the source changed, preserve the version mismatch and review the new fixture separately. Verify the whole identity component stays together when splitting cohorts.

**Decision** · All corruptions rejected or explicitly downgraded. Every observation has provenance. A trustworthy partial cohort remains usable within its stated limits. Any silent expansion of sample size blocks promotion.

## E04 · Does indexing reduce total query cost?

**Minimum** · On 10,000 labels compare linear label lookup with a sorted uint32 permutation, using 1, 10, 100 and 10,000 queries, 50% deterministic misses over the set of trials and a separate repeated hot-label case. For a single lookup pair one all-hit run with one all-miss run. Independently test scalar, vector and the existing sorted z1 index for 1, 64, 256, 1,024 and 4,096 varying intervals on low and high cardinality columns. Include missing, repeated and boundary values. Distinguish an identical interval memo from a varying batch.

**Decision** · Report crossover including build, validation and release vs retained reuse. Require every result equal, stale index rejected, no sidecar access on the simple path and label payload ≤4 bytes/row plus fixed header. Only implement disk persistence if reuse across processes amortizes the extra read and validation. Otherwise keep the index volatile or keep scanning.

## E05 · Can the Hecke experiment survive a broken algorithm?

**Minimum** · Independently regenerate [23.2.a.a](https://www.lmfdb.org/ModularForm/GL2/Q/holomorphic/data/23.2.a.a) from a frozen source, compare extracted files with the earlier fixture, then validate each predicted integer as well as totals. Until that acquisition is available, use the curated fixture for the algorithm test. Split odd good prime products at 500, cap at 1,000, exclude 23, use p < q. The observed cells are never transposed into extra training observations. Keep doubled anchor indices disjoint from withheld odd products.

| Required check | Expected |
|---|---:|
| Coordinate pairs recovered / compared to expansion | 500 / 99 |
| Full product identities | 3,050 |
| Observed / held out | 86 / 96 |
| Shortcut correct modulo 5 / modulo 25 | 96 / 29 |
| Anchor successes modulo 25 | 96 |
| Exact rectangles / distinct recoveries / abstentions | 618 / 46 / 50 |
| Nonzero corrections modulo 25 overall / among recovered | 67 / 33 |

**Decision** · Kill the E00 guard mutation, reject any training access to a hidden target, verify eligible rectangle IDs and preserve abstentions. Freeze the enumerator separately from optimized C. Record prediction coverage and accuracy separately.

## E06 · Does the method transfer to a different order?

**Minimum** · Independently capture [54.5.b.a](https://www.lmfdb.org/ModularForm/GL2/Q/holomorphic/data/54.5.b.a). Use its exact basis and [bad-prime anchor rule](Arithmetic.md). Hold out $500<pq\le1000$ for primes $5\le p<q$. Calculate integral residuals from training only. Freeze their gcd, divide exact training residuals by that content and require an odd pivot for the normalized rectangle rule. Use the retained scale in reconstruction. A second run with no common-content normalization is the negative control.

**Exploratory reference, pending independent C replication** · A planning calculation on the displayed 1,000 traces and 100 coordinate pairs found 57 observed pairs and 72 targets, 72 shortcut successes modulo 256 and 62 modulo 512. Training content was 144. There were no raw odd pivots. After normalization, 89 eligible rectangles covered 36 targets exactly with 36 abstentions. This sample has already been inspected. It is a replication fixture. Select a different untouched orbit before claiming prospective prediction.

**Decision** · Require exact agreement or a documented source/normalization discrepancy. Compare anchor, raw and normalized results including pivot, scale and correction costs. A loss on the total cost metric is a valid negative result.

## E07 · Does precision scale with tensor arity as predicted?

**Minimum** · For both trace pairings and an invertible control, enumerate all ambient inputs whenever $(p^k)^{2^r}\le10^6$ for r=1,2,3 and k=1,2,3. Count image size and fiber histogram exactly. Compare to the Smith histogram formula. Then calculate r through 64 with multiplicity convolution and checked large integers. Test both sides of $k/r=1/2$ for level 23. Compare empirical coefficients separately.

**Decision** · A single exact disagreement blocks promotion. Distinguish a wrong formula, nonuniform sample, basis or reduction mismatch. Verify identical elementary divisors under unimodular changes. A tensor-entropy identity provides no price bound on an unrestricted circuit.

## E08 · Can we certify carries without full-precision evaluation?

**Minimum** · Exhaust all 24 × 16 and 40,320 × 256 weighted cases from [precision](../precision/). Compare interval certificates to an independent exact sum. Enumerate unweighted masks separately. Alter fixed lifts and verify the linear correction. Include an intentionally mask-dependent adjustment to test the guard against misusing invariance.

**Targets** · Mixed ranks range 1–11 and 24–246. Common interval certificates need at most 13 and 29 bits for the given weighted families. The observed one-sided upper successes at 9 and 28 bits have a different meaning. Full unweighted downward truncation must fail through 52 bits. Keep exact identity or fallback.

**Decision** · Zero wrong accepted floors. Report fallback rate, high-water precision and total including prefix generation, certification and storage. Extend to 12 and 16 rows only on frozen seeded masks, never label sampled placements exhaustive. No claim of an asymptotic gate reduction follows.

## E09 · Does recovered information save gates?

**Minimum** · Freeze the four-row reference. Reproduce the baseline before testing any candidate. Withhold a weighted carry prior to target-dependent choices. Compare direct construction, certified prefix and one reusable correction, with all missing inputs priced. Keep the chosen position order fixed in the first comparison. Evaluate candidate placement permutations separately only where allowed. Use [the price checklist](Research.md).

**Decision** · Exact 19 signed outputs, legally accounted raw wires, both widths ≤16, no stage above 380 and a strict improvement in total gates or maximum stage price qualify as a terminal improvement. Preserve the 1,140 reference. Discard any candidate depending on a free table, inverse, unpriced floor or dead-wire trick. If none improves, archive the tested menu, best counterexample and first over-budget component. The next experiment must extend to the slack and scanner interfaces before counting complete records. Keep an explicit blocked state if the checker is unavailable.

## E10 · Is more parallelism or a wider loop useful?

**Minimum** · Retain scratch on 1M labels and compare uniform, hot-prefix, sorted and duplicate-heavy distributions against prefix_counts. Include 64/65-bit boundaries. If the pinned grid is present, separately compare ring results at one, three and six workers, adding nine only with headroom. Measure actual utilization, elapsed/CPU, fault counts, observed throttling if exposed, context switches and RSS. Use the existing vector and scalar tools first.

**Decision** · Try one loop or layout change only after isolating residual work. Promote under the controlled gate with exact arrays and all recorded grid flags unchanged. Reject a policy that wins only through oversubscription. Unsupported ISA is a feature-specific skip, never an assumed success.

## E11 · Can a result be restored and a bad release reversed?

**Minimum** · Starting from a clean temporary tree and a sealed bundle, rebuild the portable consumer and one reference experiment. Remove disposable indexes, substitute a stale sidecar and an inconsistent result, then simulate a failed publish before rename and after the visible rename. While an old reader is open, select a previous known good generation for new readers. Verify both immutable views and the restored report.

**Decision** · No auto-promotion on incomplete results, no replacement of an active mapping, deterministic restored numerical content and a recorded recovery path for every state. Proposed initial objective is restoration of the small reference bundle in 15 minutes with an already provisioned machine. Record the measured time before promising a service level.
