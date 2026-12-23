# PRD 5 · Experiment records and knowledge-base integration

**Owner role** · Research infrastructure  
**Priority** · P0 minimal record, P1 indexing and claim review  
**User need** · Start at any reported number and recover the exact inputs, populations, program, checks, failures and assumptions. A reviewer can tell whether a change affected runtime, stored data, a finite witness or an argument.

## Three separate decisions

| Decision | Example states | Authority |
|---|---|---|
| Source quality | generated, curated, archived and checked, live capture with stated stop, quarantined | Capture verifier and source contract |
| Execution | incomplete, failed, reproduced in stated scope, independently checked | Process status, required outputs and oracle |
| Mathematical use | exploration, finite statement, proposed implication, reviewed implication, rejected interpretation | Human review or a named formal artifact with assumptions |

A synthetic control can be independently checked. A genuine archived sample can fail validation. Neither receives a proof status automatically. Keep rejected attempts, including skipped or absent oracles. Treat supersession and disagreement as edges between immutable records.

## Product behavior

1. **Freeze the specification before the run.** Include question, revision, semantic definitions, parameter ranges, admissible sample and exclusions, identities, normalization, split, permitted side information, complete accounting, precision schedule, expected invariants, success comparison and stop rules. Log a changed plan as a new spec. A data-dependent tuning phase must be recorded.
2. **Assemble an attempt.** Proposed files are `spec.json`, `inputs.json`, `build.json`, `events.ndjson`, `result.json`, `checks.json` and the final `manifest.json`. Use a per-run directory. Builders receive explicit inputs. Never include tokens, environment dumps or personal paths. Output must parse to the end with exact sizes and schema versions.
3. **Check result semantics.** Reopen the verified image, regenerate the rows and rerun the C probe with the declared parameters. Compare prime arguments, columns, coefficient eligibility, counts, sums, weights, ranks, exclusions and field. Compare decimal audit results and error budgets separately. For a graph check its literal outputs, complete references, allowed gates, witnesses, ceilings and cut widths. Check each declared dependency including the oracle's revision.
4. **Build an index.** Start with sorted NDJSON and bounded per-snapshot projections. Provide lookups by table and label, observation, cohort, origin component, experiment, result digest, proof goal and failure class. Return narrow paths to raw data. Keep the existing [Pincer 0.11 and DB64 anchors](../kb/anchors.json) unchanged. A later source edition gets its own explicitly reviewed digest and migration. No automatic acceptance update in the external KB.
5. **Compare attempts.** A structured diff should distinguish changed source bytes, row order, eligibility, parameters, graph semantics, architecture, compiler and output. Present a change in coverage only for the same target and admissibility contract, or with explicit reviewed transport. Hide incomparable ratios by default.
6. **Publish after validation.** Link a completed immutable manifest from the verified view only after all declared mandatory checks pass. A valid empty result and an incomplete acquisition have different statuses. Require the [recovery rehearsal](Experiments.md) before a result enters a release.

## Proposed record constraints

| Record | Required fields and invariants |
|---|---|
| Experiment | schema, spec digest, dataset IDs, model ID, universe and denominator definition, seed, split digest, restrictions, evidence target, cost model, numeric policy and stop rules |
| Attempt | revision and dirty-state digest or clean tree, build flags, dependencies, run ID, environment profile, explicit unknowns, allowlisted operation and nonsensitive arguments, requested and actual resources, timing units, output digest list and unique terminal state |
| Observation | key, source identity and path, scope, value, units, exact or interval or estimate, exclusions, sample size, comparison result and reference implementation |
| Witness | fixed presentation, label pair, incidence permissions, stage policy, graph digest, all output pointers, total and stage costs, actual live wires, semantic check results and price components |
| Review | reviewer role, date, source versions, assumptions, counterexample attempted, claims allowed, claims withheld, supersedes and dependency links |

The immutable result manifest identifies its inputs and component files. Its digest lives in the parent index, avoiding self-reference. The spec hash excludes attempt metadata, so a rerun on a new machine can retain the experiment identity. A changed presentation, population, side-information rule or split changes that identity.

## Link to current research

Use the December 23 RT14 planning revision 4 as a review protocol. AX01 declares permissible assumptions, AX02 freezes one package and AX03 separates planning obligations from actual proof review. A program can check digests, fields and dependency edges. It cannot infer that every mathematical premise is independent of the desired coverage.

Keep the following observable types distinct. One is a successful single-label projection. Another is a set of ordered pairs with complete joint witnesses. Another is a matrix over all mask intersections. Another is a cohort of L-function objects linked to several origins. No generic “support” field may substitute one count for another.

**Exit tests** · A replay verifier rejects p=4, impossible missing weights, a moved occupied cell, an incompatible image digest and a changed capture stop. A stale knowledge anchor blocks that attachment while the standalone numerical result remains accessible. Show the same run from a goal backlink and from a label. Deleting the disposable index and rebuilding must yield the same keys and result links.
