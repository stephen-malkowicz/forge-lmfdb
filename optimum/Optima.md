# What the 380-gate result optimizes

All costs here are for the same 19 **signed integer readings** on the [four-row control](../reuse/README.md). The permitted inputs are 0 and 1. A gate is one binary addition or multiplication with unlimited reuse. A signed reading is the difference of two output pointers. The large nonnegative components may vary between constructions. The labels are counted separately at a cut. Gate order matters. We minimize the largest of three consecutive stage lengths while requiring at most 16 live nonconstant labels at each designated cut.

| Scope | Lower bound on stage cap | Attained cap | Evidence |
|---|---:|---:|---|
| Full fixed radix, original final kernel, before local rewriting | 530 | 530 | [radix sweep](terminal.ndjson) |
| Complete first tables and a separate smaller final table, original kernel, nine started fields at cut two | 395 | 415 | [split searches](split.ndjson) |
| Joint field menu below, horizon 7, 345-gate final kernel, before local rewriting | 380 | 380 | [joint search](joint.ndjson) |
| Saved [joint.fg](joint.fg), arbitrary two cuts in its given order | 380 | 380 | [audit](joint-cuts.ndjson) |
| All programs in the model above | **12** | **380** | [separation](floor.ndjson) and [prefix exclusion](bands.ndjson) |

The table compares different restricted classes. Its last row is the unrestricted finite question. The 34-gate total lower bound is far from the 1,140-gate upper bound. The 16-label rule here is a finite test parameter. An infinite legal subsequence requires a separate construction and proof.

## 1. Full dictionaries

Build the numbers 2 through $R$ for $d=R-1$ gates. Each active field occupies one wire from its first operation to the end of the body. Its first operand is in $1,\ldots,R$. The allowed scalar steps for the first row of the table are multiplication by $R$ and addition of any digit $1,\ldots,R$. All fields have separate chains. At each stage supply the entire dictionary, counting a carried entry just once. The fixed last kernel of price $k(R)$ includes constant identity simplifications and exact operand reuse within the kernel. There is no cross-chain merging in this price.

The exact cost of a positive field $z$ is zero for $z\le R$. Otherwise it is

$$h(z)=h(\lfloor z/R\rfloor)+[\lfloor z/R\rfloor>1]+[R\nmid z].$$

Ordinary Horner steps give this upper bound because a first multiplication of 1 by $R$ is free. To see optimality, $h(Rx)\le h(x)+1$ and $h(x+d')\le h(x)+1$ for $1\le d'\le R$. For the second inequality start with $x\le R$, when the new value is at most $2R$. Otherwise the quotient stays fixed or increases by one. A fixed quotient increases the remainder charge by at most one. On carry the remainder charge cannot increase, and induction bounds the quotient change by one. For the transition from quotient one to two both quotient costs are zero, while the leading multiplication charge increases by one. Thus $h$ is a lower-bound potential on every permitted chain.

At $t$ completed body operations, the fewest started fields is the least number of longest jobs whose lengths sum to at least $t$. Descending order realizes this simultaneously at every $t$. Longer realizations cannot help. Delete excess operations in each chain, substituting its shortest chain in the remaining positions, and a field starts no earlier. Write $l(t)$ for this minimum, $w$ for the cut limit, $s(t)=\min(d,w-l(t))$ on the feasible prefix. The lengths at body cuts $a\le b$ are

$$a+d,\quad b-a+d-s(a),\quad N-b+k(R)+d-s(b).$$

Carry the first $s(t)$ entries and regenerate the others from their predecessors. Since $t+s(t)$ is nondecreasing, taking the furthest reachable first cut and then second cut tests cap feasibility exactly. Binary search finds the least cap. At that cap choose the earliest second cut that suffices and the earliest first cut reaching it, maximizing retention. A larger radix with $R-1$ above the incumbent cannot improve it. The exhaustive sweep closes at $R=72$, cap 530 and 1,589 gates, of which two disappear under the later local rewrite. [schedule_check.c](schedule_check.c) compares this scheduling argument with direct enumeration and the scalar formula with shortest paths.

Allowing variable table multipliers gives a general lower estimate $z\le R^{h+1}$ after $h$ operations. Substituting the resulting integer growth lengths gives 398 for a **common full dictionary**. The product and beam compilers reach 438 and 435 respectively. They use heuristic chain selection.

With two equal full body dictionaries and a smaller final one of radix $r$, all nine fields started before cut two leave just seven retained dictionary labels. Thus the frozen final stage costs at least

$$k(r)+\max(0,r-1-7).$$

Exact enumeration through the incumbent plus one gives 395. Any larger final radix already exceeds the incumbent in the first dictionary. This bound assumes the old kernel and independently priced dictionaries. The new kernel below changes the class.

## 2. Joint sparse search

[Rows.md](Rows.md) derives the nine signed scalar fields and the true product and quotient identities. [newkernel.h](newkernel.h) factors the tail cubic as $(X+Y)^3+Y(3(X+2Y)^2+7Y^2)$, shares $L_i b_i$, and adds each new mask block once with the change in its normalization carry. The antisymmetric pair contributions sum to zero, so one row can be eliminated by taking coefficient differences. The row-specific polynomial shortcut checks its arithmetic identity before using it. GMP only plans and checks. The graph itself constructs every quantity. This kernel takes 345 gates at radix eight for the specified input and ordering.

The **finite family** is given precisely by these rules.

1. Select a cap $R$ from 48 through 128. A field may end in a suffix of at most seven operations using additions of 1 through 8 or multiplications by 2 through 8. Enumerate inverse moves that stay positive and integral. Breadth-first search keeps the first shortest suffix for each residual. All residuals exceed 128 on this fixture.
2. For each retained residual and each body radix from 48 through $R$, run the deterministic [product choice](products.h). Starting at the target, choose a product of up to three permitted factors with an optional additive remainder. The exact comparison raises positive integers to cross powers. The six-divisor shortlist and tie order are part of the algorithm. For each field and suffix length keep **one** shortest head, with the first tie in this scan. This defines the menu. Other chains and alternative tied dictionaries could give a smaller cap.
3. Select one menu entry per field. Use its head in the first two stages. Order the fields in any permutation and cut at any positive head position, possibly at a field boundary. Only one field can straddle that cut. The final stage receives all nine registers plus 2 through 8. It appends the selected suffixes and the fixed 345-gate kernel.
4. For each body stage, require 2 through 8 plus all head constants used there other than 0 and 1. Count one gate per distinct required constant except those retained from the first stage. Retained constants come from the intersection. Charge all head steps separately. This price relaxes constructibility of the required constants. The winner explicitly builds each table at its relaxed price using sums and products of available entries. Thus the minimum is attained before any local merging.

For a proposed cap $H$, fix the straddling field and its menu choice, and partition the other eight fields into whole sets $A,B$. This covers $81\cdot9\cdot8\cdot 2^8=1,492,992$ outer cases at horizon seven, counting even suffix choices excluded by the kernel price. Order inside either set does not affect its cost. [joint.h](joint.h) enumerates their menu selections as catalogs of length, suffix charge and union of required entries. Discarding a partial catalog row with length plus union greater than $H+15$ is safe because extension is monotone and at most 15 entries can carry.

Let the crossing head have length $n$ and take $a$ of its steps before cut one. The available retention is at most $f=15-|A|$. Give the second stage **all** $f$ discounts for the exclusion test. This can only help it. For a fixed catalog row and fixed suffix cost, stage one fits on a prefix of $1,\ldots,n$, since head length and dictionary union are nondecreasing. The same is true for the reversed length $n-a$ on stage two, including zero. Binary search finds the largest such length per side and suffix charge. Maximizing the stage-two lengths over every cost up to the remaining suffix budget allows the two lists to be paired exactly. They fit iff the two reaches sum to at least $n$, with total suffix charge at most $H-345$. When a better cap is found, recheck that case at the next smaller cap. Previously excluded cases remain excluded. The starting cutoff 390 is justified by the eventual explicit solution. Every strict improvement checks that the two required sets really share enough entries.

No choice fits 379 even with this discount. At 380 the winning two sets have 82 and 83 entries, with 11 actually retained. The 606 head steps split 298 and 308. The last stage costs $35+345$. All three stages are full. The actual live widths are 16 and 16. The same graph was reached at horizons six and seven. A global merge saves a gate but forces 17 live wires at cut two for the best cuts under 380. [joint-cuts.ndjson](joint-cuts.ndjson) gives the audits at 380, then 379. Gate count alone rules out the latter for the saved graph.

The earlier [sparse control](sparse.ndjson) selects only one shortest combined head list per total suffix cost before it chooses the order. Its 523,830,016 placements include entire ranges excluded by monotonicity. It attained 387, which shows why head and table prices must be optimized together.

## 3. A lower bound independent of the compiler

Let $y_1,\ldots,y_{19}$ be the fixed signed target integers computed by the independent [row reference](../reuse/rows_check.c) and ordinary integer quotient identities. Let $\mathcal S$ be their nonempty signed sums with coefficients in $\{-1,0,1\}$. The following two finite statements suffice.

1. No such sum is zero.
2. No two distinct natural values available after at most 15 gates from zero and one have difference in $\mathcal S$.

To see the implication, put an edge for each signed output from its negative pointer value to its positive pointer value. Use the **integer values** as vertices, identifying equal labels. Every cycle, even a loop or a parallel pair, would contradict statement 1 by telescoping. These 19 edges form a forest. A path joining two vertices among the early values would contradict statement 2. Thus at most one vertex per component is early. A forest of 19 edges needs at least 19 vertices outside the early set. Each later gate supplies at most one. This proves **at least 34 gates** and hence a stage cap of at least 12, regardless of fan-out, cancellations between large integers, gate order or cut widths.

### Finite certificates

[floor.h](floor.h) splits the target list into nine and ten. Sort the $3^9$ and $3^{10}$ exact signed sums, marking the all-zero coefficient vectors. Symmetry lets us compute a minimum difference between the lists. Check the predecessor and the first value at or above each search point, and its successor in case of the forbidden trivial pair. This accounts for all $3^{19}-1=1,162,261,466$ choices. The minimum absolute sum has 1,479 bits. This alone excludes all differences in the first 11 gates, since gate $g\ge1$ has value at most $2^{2^{g-1}}$.

[bands.h](bands.h) independently enumerates the signed sums in three groups of 5, 11 and 3 targets, by bit length. It checks that each group's minimum spacing exceeds twice the sum of the absolute magnitudes in all lower groups. A candidate value can have at most one choice of the highest group sum within the lower mass. Find it by binary search, subtract it and descend. A preliminary interval check may allow false positives, all of which are checked exactly before exclusion.

For statement 2, remove duplicate-value gates and identities. Each remaining operation strictly exceeds both its positive operands, so sorting the generated distinct integers by magnitude gives a valid increasing program. Enumerate these chains in increasing order, trying all unordered pairs of positive operands, including repetitions. A product by two is covered by doubling. With $s$ positions left to reach depth 15 and current largest value $z\ge2$, no future value exceeds $z^{2^s}$. Thus bit length at most $\lfloor1478/2^s\rfloor$ rules out that branch. The sum of the two operand bit lengths bounds both a sum and a product. The longer operand length plus one suffices for a sum. These bounds skip operations that cannot reach the threshold. No logarithmic rounding enters.

For each newly created large value $z$, every positive difference from an older value lies in $[z-z_{\rm prev},z]$. If the leading bit of $z$ is above the top possible band by more than one bit and the previous value is at least two bit lengths smaller, even the smallest difference is above that band. The next band begins strictly above $z$. Otherwise use the interval check and the exact test. At depth eight every worker traverses the same deterministic prefix order and owns its residue class of the ordinal. The counters for the last level sum over those disjoint shards.

At depth 14 the simple and pruned searches both yielded 1,066,128 final-level prefixes and 1,641,709 large extensions. At depth 15 the corresponding counts were 220,002,288 and 395,016,950. These are search-tree visits and can include repeated numerical values. The 15-gate exclusion took 53.45 seconds wall time on this guest. The last-level prefix count grew by a factor of about 206 in a single step. There is no exclusion claim for depth 16. A machine check over many chains is a finite proof by enumeration subject to the correctness of its implementation, with the exact recurrence and oracle supplied for independent checking.

## 4. The remaining gap

The lower bound concerns a fixed word. The order-sharp bounds in [Rows.md](Rows.md) concern a worst-case batch. A lower bound on a batch says very little about one specially chosen history. Conversely, a circuit for the 19 differences supplies neither complete witnesses nor an accepting history. The [previous crossing estimate](../reuse/Crossing.md) still caps both-false coverage at exponent $0.6465525722\ldots$ under the stated interface and height estimates. At $2G$, reaching exponent 0.6 requires a true endpoint under those assumptions. No row-price optimization alone proves that such an endpoint exists at any external budget.
