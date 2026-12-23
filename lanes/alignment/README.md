# Alignment under changes of representation

A gate adds or multiplies two previous natural values, starting with 0 and 1. The budget is shared by two outputs. These polynomial controls have **no integer roots**, even with signed coordinates. The experiments count ordered prime pairs including repeats. They test controls from DB65 and a variation using the cubic-root polynomial from SC3.

| Family | Left | Right | Prime pool |
|---|---|---|---|
| gauss | $x^2+1$ | $y^2+1$ | $p=1$ mod 4 |
| mixed | $x^2+1$ | $y^2+y+1$ | $p=1$ mod 12 |
| sixth | $x^2+1$ | $y^2-y+1$ | $p=1$ mod 12 |

Each side has two unrestricted roots at every prime in its pool. Both right-hand polynomials in the last two experiments have discriminant −3 and are interchanged by negation. They have the same root counts modulo every modulus. In the natural model every pass for the middle family transports to the last family with at most one extra gate by sending $y$ to $y+1$. In the signed model, $y=u-v$ with both pointers paid. Swap the pointers to negate the value at zero extra gate cost. This proves **entrywise equality of the signed coverage matrices at every budget** provided those pointers can be exchanged without affecting other constraints. A related claim for a shared output used elsewhere would require transporting all its uses.

## Exhaustive comparison at B = 12

The two mixed families have the same 62-prime pool. See [signed.csv](signed.csv).

| Gates | Natural mixed | Natural sixth | Both natural matrices intersect | Signed mixed and signed sixth, each |
|---:|---:|---:|---:|---:|
| 5 | 0 | 0 | 0 | 6 |
| 6 | 4 | 8 | 2 | 190 |
| 7 | 53 | 89 | 22 | 2,158 |
| 8 | 795 | 980 | 465 | 3,844 |

At seven gates the signed matrices are equal below saturation. At eight gates they cover every pair even though every endpoint is false. At that cap, natural mixed has 330 exclusive cells and natural sixth has 515. The difference is representation-sensitive. The full verifier charges pins, all raw coordinates and helpers. It also constrains where signs may be changed. This control isolates a source of spurious arithmetic preference.

## Construction and checks

[state.h](state.h) is the private DB65 Lane B state generator. Remove unused and duplicate gates, and operations that do not strictly increase both operands. Sorting by value then gives a topological order. Enumerate the reachable value sets by adding a new largest output. The only overflow case is $2^{128}$ at the eighth gate. Its reserved code is handled explicitly in modular reduction and bit length. The catalog has 22,568 values and 537,258 strict co-production edges. Each smaller endpoint is a seven-gate value, so a rectangular map of 22,568 by 2,659 bytes suffices. Compact it into adjacency lists and record minimum costs. Matrix aggregation visits the product of the actual passing-label lists only. Each orientation and all loops are considered. A direct pass over every state checks every matrix entry independently of the edge compression at B = 9 and B = 12. The signed run caches both orientations of differences by pair of scalar IDs and tests the transport inclusion and exact equality for all 62² cells.

[layers.csv](layers.csv) uses one common permutation of whole left/right support vectors among vertices matching minimum price, exact bit length and bit length of compatibility degree at cap eight. This fixes marginal construction costs and same-wire coverage at each cap, leaving the computational adjacency fixed. The 256 trials per family and bit width describe sensitivity to this choice of matching. They give neither independent replications across budgets nor a distributional theorem. Unmatched higher-order neighborhood effects remain. The column M counts distinct ordered cells, same counts cells with a common output, and at_least_actual counts permutations with coverage at least M.

At eight gates for the Gaussian control the observed count at B = 12 was 3,875 versus a matched mean of 3,727.16. At B = 13 it was 3,409 versus 3,481.81. The local excess is unstable. At B = 15 the mixed and sixth counts were 763 and 951 versus means 776.45 and 880.66. The reversal test above is more informative than a favorable permutation tail selected after examining many rows.

The earlier exploratory table used unordered distinct primes. For the symmetric Gaussian case convert to ordered pairs by doubling and adding the actual diagonal. At B = 12 this is $2(1874)+127=3875$. The two different predicates in the mixed families require direct ordered counts.

## Run

Compile `align.c` and `signed.c` separately with `-O3 -std=gnu11`. Pass the alignment binary a fresh empty output directory. It writes minimum costs as text under names such as `gauss12.txt` for the scanner in [crossing](../crossing/README.md). Label IDs are the primes in increasing order. Run the signed binary without arguments. The top-level driver checks the exported catalogs against every nonempty layer. RAM use is bounded by the fixed eight-gate model. Increasing the gate cap requires redesigning integer representation, indexing and resource limits.
