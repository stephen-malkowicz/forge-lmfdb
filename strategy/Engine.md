# PRD 2 · Fast reuse of verified data and compiled programs

**Owner role** · Systems maintainer  
**Priority** · P0 measurement, P1 optimizations  
**User need** · Obtain the lowest measured total cost for a stated batch without sacrificing correctness, portability or bounded memory. A researcher must be able to ask how much time was spent reaching a result and how much arithmetic the represented program costs.

## Minimum product

1. **One measured lifecycle.** Wrap [watch](../fast/watch.c), [LF meter](../src/meter.h) and [fg-run](../optimum/run.c) in a versioned run record. Leave existing machine-readable stdout stable. Write summary events to a separate file or stderr. Include a final valid/failed marker, exit and signal, timings and identities. Keep the untimed build free of per-row logging. Replace translation-unit-local mutable meters with explicit per-run accumulators before instrumenting concurrent workers.
2. **Scoped reuse.** Start with a process that loads a verified image or FG01 graph once, executes a specified finite list of queries or replay batches, emits results in order, and drops the owner. Compare against existing CLIs. No background service. Carry no mutable scratch across unrelated jobs. Cache keys include all semantic inputs, operation, plan version and relevant CPU capabilities.
3. **Explainable replay mode.** Support explicit plain, binary, mixed and scalar paths. Add advisory mode selection after E01 with expected repeat count, modulus class and valid ISA as inputs. Unknown counts use the measured conservative one-shot choice. Report selected mode and reason. Experimental policies can be disabled without re-encoding a file.
4. **Bounded allocations.** Expose predicted scratch and output sizes, a byte ceiling and maximum worker count. Reject size overflow before allocating. Use chunked output only with stable layout. Explicitly release large scratch after an outlier. Do not hide a fallback, a skipped vector capability or an incomplete batch.
5. **Evidence before optimization.** Run E02 before changing parsing. Profile E10 across skewed and sorted data before changing prefix leaves. Require compiler vectorization reports, disassembly and differential tail tests for a proposed unroll or ISA specialization. Retain the simpler loop when total time is unchanged.

**Out of scope** · Replacing mmap, rewriting the engine in another language, a new general JIT, all-to-all distributed search, a GPU port, changing the circuit cost model or adding unpriced arithmetic.

## Proposed API boundaries

| Operation | Borrowed inputs | Owned state and outputs | Failure semantics |
|---|---|---|---|
| LF batch session | Pinned image manifest and query list | One verified LF view, optional lazy sorted index, streamed response | No query on failed validation. Rebuild optional index or fall back with explicit reason |
| FG batch | Verified graph, modulus block, output buffer | Private prepared FGBatch and exclusive scratch | No concurrent mutation. Preserve integer outputs and exact pointer order |
| Prefix study | Immutable seed column, bit width, policy | WideScratch per worker, counts, memory stats | Above 64 bits route explicitly to reference. Reject impossible sizes before reading |
| Resource plan | Host facts and caller limits | Worker count and byte estimates, assumptions and rejected alternatives | Missing limits are unknown. Start one modest worker and expand on measured headroom |

Preserve [existing ABI](../src/lf.h). Prototype integration through ordinary linked adapters. An opaque shared immutable tape and per-worker workspace is a second step only if duplication proves costly. No pointer-bearing plan is serialized.

## Performance method

Define total time for R batches as open, digest, validation, setup, R executions, serialization, synchronization and close. Report resident execution separately. At equal outputs, estimated break-even is the extra setup divided by the per-batch saving. The smallest strictly winning integer repeat count is one more than the floor of that ratio when extra setup is nonnegative. When the saving is nonpositive, no threshold follows. Use measured end-to-end time to validate the estimate, especially for small R.

For LF scans report rows/s and logical bytes scanned, missing-value and selectivity mix. For replay report raw pointer-values/s, graph gates, compiled steps, vector blocks, scalar tails, tape and scratch bytes. For search report distinct verified pairs per second, rejected cases by cause and peak resident bytes. For every result retain process wall time, CPU time, minor/major faults, context switches, compiler, flags, affinity, actual workers, filesystem and output sink. Log kernel and host model, IFMA, BW, VBMI, F, POPCNT and fallback reason. Treat memory-bus traffic as unknown when counters are unavailable. Do not collect process command lines, unrelated filenames or environment values.

### Candidate order

| Candidate | Evidence needed | Reject or postpone if |
|---|---|---|
| Retained batch and adaptive replay | E01 end-to-end improvement including setup, caller output and validation | No stable break-even or policy loses on short jobs |
| Decode once into bounded columns | E02 profiles parser, copy, hashing, GMP audit and output independently | Speed depends on skipping second-pass source verification or retaining unbounded trees |
| Lazy label and range indexes | E04 amortization, size and stale-parent tests | Scan-only or one-lookup jobs pay the extra cost |
| Prefix leaf and worker tuning | E10 profiles residual work under skew, before any change to unrolling | Only the favorable distribution improves, or CPU time/RSS increases beyond budget |
| Plan/workspace split | Replicated plans are a material fraction of multiworker peak memory | No user-level scaling benefit or lifetime checks fail |

## Measurement contract

Freeze corpora and a correctness oracle before timing. Use one warm-up per mode and at least 15 paired batches with balanced AB/BA order, repeated across three fresh processes for a promotion candidate. Retain every raw sample and order. Measure a same-binary A/A control first. Use the median paired candidate/base time ratio and a paired resampling interval clustered by process. Three processes are a screening minimum. Use at least ten independent starts for a release decision, and at least 100 observations before quoting p95. Flag host drift or high A/A noise as inconclusive. Do not claim physical cold reads from a new process alone or drop shared caches.

Proposed default change gate on a controlled machine is ≥10% median total-time improvement for the target workload, upper 95% interval below 1, no protected workload with an upper interval above 1.05, and within the [memory and integrity limits](Fitness.md). Re-run a marginal result. If evidence remains noisy, keep the existing default and an opt-in candidate. Hosted timings remain advisory.

**Done** · E01 and E02 have reproducible break-even or negative results. A result is equally usable when the simpler baseline wins. E10 may run later and cannot block arithmetic work.
