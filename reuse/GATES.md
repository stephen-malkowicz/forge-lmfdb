# Reuse under two width constraints

`gates.c` operates on [Forge gate arrays](../fast/stage.h). IDs 0 and 1 are free. Gate index i creates wire i+2. Each ordered output pointer is retained, including repeated pointers, early results and constants. Pass all required outputs. This is a structural accounting tool. It cannot discover missing verifier requirements or establish any asymptotic coverage claim.

## Calling from C

Compile with `-I../fast` from this directory. The production library needs only libc. Tests link the earlier width oracle and GMP.

```c
FGView raw = {gates, n, outputs, left_count, right_count};
FGProfile before, after;
FGPlan result = {0};
if (fg_profile(raw, stage_cap, live_limit, &before) == 0 && before.have_best) {
    if (fg_optimize_local(raw, before.cut[0], before.cut[1], &result) == 0) {
        if (fg_profile(result.view, stage_cap, live_limit, &after) == 0) {
            /* Check after.feasible and verify the complete witness separately. */
        }
        fg_drop(&result);
    }
}
```

Both input lists must fit the supplied memory. A list may be empty if the other is nonempty. Calls return zero on success and −1 with errno on failure. The owner must start zeroed. Keep the read-only plan alive until its last reader exits. The optimized order is deterministic.

## What the measurements mean

* `left` and `right` count distinct gate ancestors of each list. Both include `shared`. Separate evaluation reproducing these subgraphs costs left + right. Reusing existing wires gives left + right − shared, equal to n − dead. This arithmetic compares the **given** implementations only.
* `thirds` agrees with the earlier checker, including consumers in dead subgraphs until pruned. `depth` is maximum multiplication depth among required outputs. `early` counts distinct final gate wires already produced at each chosen cut. The width counts distinct wires, which may overstate width in distinct integer values.
* The cuts obey 0 ≤ a ≤ b ≤ n. Each of a, b−a and n−b is bounded by the supplied integer cap. The best pair minimizes the larger width, breaking ties by total width then lexicographic order. `have_best` tests stage sizes only. `feasible` counts all pairs satisfying both the stage cap and live limit. `lo` and `hi` give marginal extremes of the feasible set. Never combine extremes without checking the joint constraint.
* The forward depth array is reused for reverse liveness. Each wire carries two ancestry bits plus independent liveness and final flags. For fixed b, allowed a lie in [max(0,b−cap), min(cap,b)]. These intervals grow as prefixes when b increases to cap, and as suffixes when b decreases toward cap from above. Two monotone scans tracking minimum width, count and extremes suffice. Profiling takes linear time and 5(n+2) bytes of anonymous mapped scratch, plus constant state.

## Two ways to share work

`fg_optimize` canonicalizes commutative operands, folds addition of zero and multiplication by zero or one, and shares syntactically equal subexpressions. The hash table checks the operation and both full wire IDs. A repeated run first tests the next canonical gate to avoid random lookups. No modular coincidence is taken as integer equality. A backward mark and stable forward compaction drop unreachable gates. Thus original n equals identities + merged + pruned + retained. The algebraic replacements preserve all natural outputs by induction in gate order. They do not try to prove a minimum cost.

`fg_optimize_local` resets eligibility for merging at each supplied boundary, without clearing the hash table. Each stage gets no longer. At a transported boundary, any surviving wire consumed later has an original live preimage. Trace its later use back through collapsed identities, stopping at the original boundary. A merge cannot point back into a previous stage. The same argument applies to final pointers. A single original live wire has just one image, so width cannot increase at these transported cuts. An interior peak can increase. The two transported cuts are in `result.cut`.

There is a nine-gate counterexample in `gates_check.c`. Form 2 through 7 by successive additions of one. Recompute 2, multiply it by 7, add one and output 7 and 15. A cap of three and width one allow exactly (3,6). Global sharing drops one gate but holds 2 across the first cut and loses every feasible pair. Local sharing retains the feasible order.

Construction uses anonymous mappings for the gate array, output pointers, remapping and a power-of-two open-address table with load at most 3/4. Space is linear, with whole surplus pages of the plan released where possible. Expected time is linear under uniform hashing. Collision-heavy inputs can take quadratic time. `probes` records table inspections. For a runtime decision check both the speed of subsequent replay and any change to feasible cuts.

## Reproduce

```sh
sh check_gates.sh
BENCH=1 sh check_gates.sh
```

The first command runs both optimized and ASan/UBSan checks. Leak detection defaults off for the sandbox. The differential test generates 20,000 small DAGs and checks both optimizers. It compares against exhaustive cut-pair enumeration, literal live sets, recursive ancestry and depth, the reference width kernel, six modular evaluations and GMP over the integers on 3,459 inputs with at most 16 gates. It exercises invalid references, operations, lengths and constant outputs. Transported widths and stage lengths are checked separately.

[gates.ndjson](gates.ndjson) records single-thread medians of seven trials after one warmup on the shared Linux guest, GCC 14.2, native optimization. The synthetic lists output A, B, X, Q, R, Y with X=AB and Y=XQ+R, R=1. Both lists explicitly recompute products on the repeated case. Each replay batch contains 12 moduli. The timed evaluator checks those equations and compares an aggregate of output values across variants. The separate differential test compares every output pointer value.

| Repeated case | Original | Global | Local |
|---|---:|---:|---:|
| Gates | 1,000,036 | 400,012 | 866,688 |
| Peak live wires | 10 | 7 | 11 |
| Build ms | — | 30.09 | 54.24 |
| Batch ms | 69.34 | 28.08 | 57.82 |

The global plan has 200,006 shared ancestors. Including the build, its first batch took approximately 58 ms by summing the two medians. Separate profiling of the original took 11.32 ms, versus 3.57 ms for the two fixed widths alone. In the low-repetition control global optimization retained 600,017 of 600,042 gates, cost 55.34 ms, and replay took 36.10 ms versus 31.27 ms originally. Skip preprocessing for isolated queries over low-reuse data. These workloads exercise explicit repetitions. They do not measure the cost of deriving the actual word reductions or constructing unknown quotient witnesses.
