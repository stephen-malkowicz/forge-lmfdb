# Forge research engineering plan

> Historical plan. The source repository is now public. Treat the private-release assumptions below as historical. Current requirements are in [CONTRIBUTION.md](../CONTRIBUTION.md).

**Decision memo · 23 December 2026 · Private · Proposed**  
Baseline [757d1ba](https://github.com/stephen-malkowicz/forge-lmfdb/tree/757d1ba11c87d966a4c276d12e79770c07a7ee3f) · [Engineering backlog](Backlog.csv) · [Audit findings](Audit.md) · [Raw baseline](Baseline.json)

**Prioritize an offline, reproducible experiment from source bytes to a verified result.** Use that path to answer two questions separately. Can the same computation run faster on this machine? Can the same mathematical outputs be constructed with fewer paid gates? A result can win either comparison without winning the other.

## The decisions to make first

| Decision | Recommendation | Evidence that would change it |
|---|---|---|
| First engineering investment | Make wrong results fail. Start with the five reproduced gaps | None of the performance comparisons is promotable without reliable outputs |
| First systems investment | Reuse verified views and benchmark preparation plus execution on identical inputs | If a bounded A/B study finds no stable crossover, keep explicit modes |
| First research investment | Freeze the four-row priced comparison and compare carries against the direct construction | If no legal candidate survives, report the first unpaid value and attack that obligation |
| First new data | Preserve the level-11 origin graph and reproduce level 23 and level 54 with their actual coefficient orders | If source provenance or basis alignment fails, fix the adapter before broadening the corpus |
| Infrastructure | Keep the monorepo, mmap C, ordinary Linux jobs and private storage. Use GitHub-hosted correctness checks after a manual pilot | Move expensive benchmarks to controlled hardware only if shared-host noise prevents decisions. No new cloud spend in this pass |

The [audit](Audit.md) found a single comparison change that erased every held-out rectangle recovery while both builds still passed. It also found that a failed report write can return success. A printed green test and a fast loop are insufficient as research evidence.

## Six work lanes

| Lane and PRD | First deliverable | Measure of success |
|---|---|---|
| [1 · Delivery](Delivery.md) | One offline check command, build profiles, negative controls, recovery procedure | Every required check accounted for, every seeded critical fault caught |
| [2 · Engine](Engine.md) | Reusable batch session and paired timing protocol | Lower total time at equal outputs within a memory budget |
| [3 · Data](Data.md) | Verified capture and typed multi-table joins | Reproducible cohorts with no silent loss or duplicate mass |
| [4 · Arithmetic](Arithmetic.md) | Two exact quadratic orders, precision spectra and interval carry certificates | Correct held-out values, explicit abstentions and zero false certificates |
| [5 · Evidence](Evidence.md) | Frozen specification and source-bound replay before KB promotion | Trace a claim to its inputs, recheck it and recover its limitations |
| [6 · Research](Research.md) | A direct-versus-recovered circuit on a fixed presentation | Smaller verified price at the same constraints, or a specific rejection |

[Architecture.md](Architecture.md) defines interfaces, resource ownership and publication states. [Experiments.md](Experiments.md) gives twelve bounded decision tests. [Fitness.md](Fitness.md) gives eighteen checks with scope, frequency and disposition. The proposed commands, gates and thresholds have not been deployed.

## Sequence

```mermaid
flowchart TD
  A["Build and output controls"] --> B["Offline verification"]
  C["Golden mathematical answers"] --> B
  C --> D["Replay evidence"]
  D --> B
  E["Freeze four-row target"] --> F["Carry certificate"]
  G["Timing and resource contract"] --> F
  G --> H["Reuse and ingestion profiles"]
  F --> I["Price the same outputs"]
  D --> I
  A --> J["Strict intake"]
  J --> B
  J --> K["Origin and order fixtures"]
  K --> L["Replicate on level 54"]
  D --> L
  B --> M["Restore and release review"]
  H --> M
```

This diagram shows the major joins. [Backlog.csv](Backlog.csv) is the detailed dependency list. Each row is a proposed change with one responsible role, prerequisites, an effort range in engineering days, experiment IDs, fitness IDs and a concrete exit. Dependencies are conjunctive. Waves suggest an order, not a global barrier. Roles can be held by the same developer. Keep at most two changes in flight and designate a different reviewer or independent implementation for decisive arithmetic checks.

### Step-by-step execution

1. **Start with three small reviewable fixes.** T01 makes the build reproducible. T02 pins arithmetic outputs independently. T03 checks loss of the final audit write. In parallel freeze T04, the arithmetic target, and T05, the minimal result schema. Record the pre-fix counterexamples first.
2. **Close the evidence loop.** T06 validates manifests and T07 replays numerical claims. T08 brings existing suites under one verdict. Run T09's A/A calibration before any proposed kernel change. These steps need only offline data.
3. **Run three independent trials.** T11/T12 compare full lifecycle costs. T13/T15 price actual recovery without waiting for an LMFDB fetch. T14/T16 establish multi-table provenance and cross-order replication. T10 pilots CI only when the usage allowance is understood.
4. **Decide what survives.** T21 reviews the priced construction. Reject, narrow or retain the candidate. T17–T19 extend indexing, tensor precision or worker scaling only if a decision depends on them. T23 requires a genuinely untouched source.
5. **Rehearse failure before release.** T20 restores the previous generation, tests rejected artifacts and rebuilds the index. T22 qualifies a scoped portable bundle. New arithmetic or hardware features must pass their own gates before inclusion.

### Effort and stopping points

| Milestone | Cumulative single-engineer effort for that milestone's prerequisite set | Stop and review |
|---|---:|---|
| First three fixes, T01–T03 | 3–6 days | Can we detect the previously invisible failure? |
| T08 offline verdict | 9–18 days | Can a fresh checkout reliably reject a bad claim? |
| T16 second order | 12–23 days | Does normalization transfer with independently checked source data? |
| T21 terminal research decision | 14–28 days | Did joint price fall under unchanged constraints? |
| T22 base release decision | 16–31 days | Can we reproduce, recover and roll back the base scope? |
| All 23 items including options | 34–68 days | Reprioritize after each result. Do not fund this as a single undifferentiated build |

These estimates measure engineering effort. Calendar time depends on staffing and availability. Milestone prerequisite sets overlap and must not be added. External access delays and discovery of a new proof are outside the estimate. Each research item budgets a bounded decision, including a negative outcome.

## What would count as progress

Keep a three-column decision record in every review.

| Correctness and lineage | Machine performance | Research price |
|---|---|---|
| Fixture, independent oracle, uncertainty and all required checks | Time to a verified result, memory and useful work per second | Paid gates, designated cuts, complete witnesses and distinct supported labels |
| Reject a semantic mismatch | Reject a faster wrong result or a noisy default change | Reject an unpriced correction or merged incompatible scale |

The immediate theoretical target is a **cheaper complete realization on a fixed scope**. The conditional coverage result, selected-sum bounds and level-23 recovery pilot motivate that experiment. None currently establishes the full infinite-subsequence crossing, an unrestricted circuit lower bound or a separation of P and NP.
