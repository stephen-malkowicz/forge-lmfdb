# Architectural fitness functions

A fitness function is a repeatable check on a design property. These gates are **proposed**. A plan row is not a passing CI check. Each future receipt needs ID, revision, input digest, host class, scope, measured values and units, bound, oracle, verdict and retained counterexample or raw data.

## How to read the gates

- **Block** means no release or evidence promotion for a scope requiring the check. Missing, unsupported, failed and inconclusive are distinct outcomes.
- **Default** means the candidate cannot become the default until it passes. Alternatives can remain explicit experimental options.
- **Watch** means investigate a change. A noisy shared host never authorizes or vetoes a speed claim alone.
- Initial budgets below are design choices, except for exactness, defined file-format bounds and the stated fixture contract. Change thresholds in a reviewed spec before a new run, never to rescue a failed trial.

| ID | Owner and property | Measurement and acceptance | Gate and cadence |
|---|---|---|---|
| F01 | Delivery · complete test selection | Compare required cases to per-case receipts. Zero omitted required cases, zero required skips, each alias runs once, all five E00 adverse cases detected | Block every change in scope |
| F02 | Delivery · rebuild integrity | Change header timestamp in a copy and vary flags. Rebuild every dependent. Clean and incremental consumers agree. Zero stale links or new strict compiler warnings | Block PR |
| F03 | Systems · layer isolation | Inspect archive members, includes and linked smoke consumers. Zero new production inclusions of .c files. No curl, json-c, GMP or OpenMP requirement in the baseline LF scan consumer. No native-only ISA in the portable path | Block PR and release |
| F04 | Systems · map lifetime | Linker wrappers on the existing scale fixture count one direct LF map and one close over 2,000 repeated scans. Zero per-query maps or heap allocations in the warmed scan and prepared replay kernel. Declare lazy setup separately | Block relevant PR |
| F05 | Systems · numeric fidelity | Scalar, vector, fallback and GMP or independent computations match exactly on integer outputs, raw pointer arrays and thresholds. Zero bad half-ULP conversions or collapsed distinct neighbors on the precision fixtures. No fast-math or finite-only builds | Block each numerical run |
| F06 | Systems · statistical numerics | Retain the [binary128 differential controls](../tests/fuzz_probe.c), including tiny near-independent mutual information. Retain the source error test below 5e−14 and relative error below 2e−14 on the tiny control, plus sign and finiteness tests. Report undefined estimates as null. Fail a strict comparison if the interval straddles its boundary | Block numerical evidence |
| F07 | Data · intake integrity | Every included row references its correct page, observation and normalization. Zero silent key collisions or unexplained exclusions. All malformed E03 inputs rejected for strict promotion. Level-11 counts agree | Block capture promotion |
| F08 | Data · index integrity | Verify sortedness, parent, shape, bijection, hit/miss and range parity. No extra mandatory index IO on the simple path. Label permutation uses 4n bytes plus a fixed header | Block index release |
| F09 | Arithmetic · independent answers | Exact E05 fixture totals and guard-mutant rejection. E06 has separate replication and prospective statuses. Zero accepted wrong carries, nonintegral silent divisions or arithmetic overflow ignored. E07 enumeration matches analytical counts | Block corresponding evidence |
| F10 | Evidence · lineage | Replay every promoted result from a manifest. No moved histogram cell, invalid prime, altered oracle, mismatched anchor or undeclared transport accepted. Rebuilding the index preserves result IDs and backlinks | Block result publication |
| F11 | Research · price | Verify paid graph, true outputs and both cuts. Keep 1,140 gates, 380 per stage and widths 16/16 as the existing control. Enforce the E09 strict comparator for improvements. Separate incomplete records and distinct labels | Block a price or coverage claim |
| F12 | Delivery · recovery | Zero false success on short writes, full sink, injected sync errors and stale files. One winner under concurrent publication. Post-visibility failures are recoverable. E11 restores the prior data and executable pair | Block release |
| F13 | Systems · performance | Target median paired wall time ratio ≤0.90 and upper 95% bound <1.00. Each protected workload upper bound ≤1.05. Use [the paired protocol](Engine.md). Watch changes above 5% on shared runners and remeasure | Default on controlled host, watch CI |
| F14 | Systems · memory | Reject declared over-budget requests before large allocation. At fixed workload peak RSS increase ≤max(1 MiB, 10% of baseline), reported separately from mapped and retained bytes. Scratch reaches stable capacity over 100 same-size batches and drops on explicit release | Block hard resource cap, default comparative budget |
| F15 | Delivery · portable restore | Clean consumer builds against delivered headers and libraries. Old FLFMAP01 and FG01 fixtures read, unknown versions rejected. Grid, ISA and formal checks required only for claims naming those capabilities | Block scoped release |
| F16 | Research · exclusion and holdout | Train/target intersection empty for the declared split. Distinguish disjoint cells from unseen orbits. No target-derived pivot, pooled incompatible scales, changed denominator or missing abstention | Block generalization or support claim |
| F17 | Delivery · runtime observability | A failed job has an explicit status even if the child emits no output. Unknown limits recorded as unknown. Compare tracing on/off. Initial goal ≤3% median for summary telemetry on long batches. No secrets or unrelated data in logs | Block privacy and missing status, watch overhead |
| F18 | Review · mathematical scope | Compare declared inputs and conclusions to the checked artifact. Record axiom output for Lean. No status transition from numerical result to theorem via an automated import | Block review release |

## Protected performance panel

| Job | Protected cases | Primary measurement |
|---|---|---|
| Capture replay and packing | Archived pages, 100 synthetic pages, large coefficient arrays | Time to verified result, peak KiB, size, digest |
| Scanning | 10k rows, 10% missing, two cardinality regimes, exact endpoints | End-to-end time per query batch and separate warm bandwidth |
| Arithmetic | Both quadratic orders, singular modulus and control modulus | Verified products/s, fallback fraction, rejected inputs |
| Replay | 1,140-gate reference, 64 small and 64 large moduli, R=1 and 64, scalar fallback | Time through checked sink, plan bytes, workspace and tail count |
| Prefix and ring | Uniform, skew, repeated labels, 65-bit fallback and pinned optional grid | Time, CPU seconds, memory, all histogram counts or flags |
| Recovery | Four and eight rows | Verified carries/s, refinements, exact fallback rate and separately paid graph price |

A change can be fast on one panel and lose on another. Declare which cases the change affects before running it. For measurement noise use an A/A trial on the same setup. If the paired median drifts by more than 3% or intervals are too wide to decide, retry once in isolation, then report inconclusive. Never drop the slower runs after seeing results. For performance promotion preserve raw run order, process-level ratio distribution, resampling seed and chosen confidence method. A full panel review is required before a cross-cutting default change.

## Engineering thresholds versus mathematical thresholds

The 5% performance guard can be revised after a calibration study. Integer equality, exact admissibility and strict mathematical inequalities cannot be traded for speed. For distinct-pair fraction $M/N^2$ and target $2^{-0.6L}$ compare using validated outward bounds on L or a derived exact transformation. If the intervals touch the threshold, increase precision or report unresolved. Never compare rounded printed exponents.
