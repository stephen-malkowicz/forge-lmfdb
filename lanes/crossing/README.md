# A single budget for two-prime coverage

**Research objective.** For one fixed favorable presentation at its own diagonal, exhibit an unbounded legal sequence with a positive, scale-independent margin at one budget per scale. A partial catalog suffices if every submission is genuine as a modular pass and all costs are charged. This note gives a reduction and two ways to weaken the search. It supplies no such sequence.

## Experiment and exact finite identity

Use the constants of *Crossing*, pp. 12–19 (X.10 and X.11). Logs are binary, except for ln.

$$
\lambda=\log B,\quad \mu=\log\lambda,\quad
L=B/\lambda,\quad D=L/\lambda,\quad G=L+\mu D,
\quad\beta=-\log(e(1-\ln 2)),\quad R=\lambda-\mu+1+\beta,
\quad C=2(1+\beta).
$$

Take $N$ distinct $B$-bit primes. The population is the $N^2$ ordered pairs, with replacement. $U(p,q)$ is the minimum number of gates from 0 and 1 producing **both complete lists** in one DAG. Each list passes its own prime at depth one. The lists may differ. Two independent optimizers can be concatenated to obtain an upper bound. Requiring one list to serve both sides gives another upper bound. Neither restriction defines $U$. Missing rows have cost infinity.

Set $M_h=\#\{(p,q):U(p,q)\le h\}$ and $w_h=2^{R(2G-h)_+}$. For $J=\lceil2G\rceil$,

$$
 Z=\mathbb E w_U=1+\sum_{h=0}^{J-1}(w_h-w_{h+1})M_h/N^2 .
$$

Indeed each pair of finite cost contributes a telescoping tail, and all others receive baseline one. Thus for $T=\max(0,\max_{h<J}[R(2G-h)+\log(M_h/N^2)])$, ignoring empty layers,

$$
 T\le\log Z\le T+\log(1+J).
$$

The lower bound takes a single covered layer. The upper bound uses at most $J+1$ terms each bounded by $2^T$. The upper estimate for a partial catalog only concerns its own score. Its lower bound transfers to the true optimum. A new maximum occurs only on a change of $M_h$. Increasing the budget by $d$ gates is beneficial only if coverage grows by a factor greater than $2^{Rd}$ relative to the starting layer. A myopic stop on the first loss is unsound.

[Layer.lean](Layer.lean) verifies the finite telescoping identity, the monotone lower bound and extraction of a single budget from excessive total mass for natural weights and arbitrary lists. Use one minimum per distinct ordered pair, assigning misses a cost above every active threshold. The natural formulation also applies to integer-scaled rational weights. The real exponential specialization, arithmetic count, scanner and cofinal statement remain paper arguments.

## A dichotomy at the submitted budget

Use $j\to\infty$, $B\ge j^{A_0}$ with the fixed exponent required by the reduction, $\log B=o(j)$ and $N\gg 2^B/B$. Then $\log(1+J)=o(L)$. Under X.10, for every $h\le2G$ the fraction of pairs attainable by two false endpoints satisfies

$$
 M_h^{ff}/N^2\le 2^{-2B+Rh+o(L)}. \tag{1}
$$

For each distinct joint tuple $Y$ of minimum cost $m(Y)\le h$, let $H=\log\max(1,\log\max(1,\max Y))$. A nonzero discrepancy at either endpoint has bit length $O_F(2^H+\log(j+2))$. Multiplying distinct prime divisors bounds the fraction of passing primes by $2^{-B+H+O_F(\log B)}$. Supports form a rectangle even when both lists depend on the original pair. Sum their areas, use $2H\le\rho H$ and $m\le h$ in X.10. The error can be taken uniform in $h$ by bounding with the same full-cap weighted sum.

If even a partial catalog exceeds (1) by fixed slack $\eta L$ in the exponent, some submitted endpoint is exact. **Project its circuit and reuse its list at both ends.** Its cost is at most the very same $h$ and hence the full $M_h=N^2$. Full coverage at a finite budget in isolation does not imply exactness. The argument requires a sufficiently large legal scale and the uniform bound.

In particular a sufficient target is

$$
 h=\lfloor2G-aD\rfloor,\qquad
 M_h/N^2\ge2^{-(\sigma+o(1))L},\qquad
 a>C+\sigma .
$$

This uses $2GR-2B=(C+o(1))L$ and $RD=(1+o(1))L$. More generally maximize the normalized margin in the scanner. A fixed positive limsup suffices. One may select a different budget at every scale. There is no need for a common optimizing circuit across different pairs. An infinite sequence of these successes gives $g_F(j)\le2G=2^{o(j)}$ there, conditional on the fixed presentation, encoding, clock and printer reductions of *Crossing Reduction* §§4–5 and 10–11. Conversely on such a cheap exact subsequence one can increase $B$ to at least $(g_F+j+2)^2$ while keeping it legal and copy the solution. Optimizing the scale this way gives an equivalence to the cheap-witness target, not a procedure for attaining it.

## Extension A · screened semantic core

Take the reduced core of *A cheaper diagonal presentation* (FP), pp. 6–9. Keep one fixed output list including all domains and branch requirements. For active $z=g^m$, $g\ge2$, require $z\ge1$ and the exact side condition $m\le\lfloor\log z\rfloor$. Use the actual integer exponent to evaluate the power modulo the requested prime. Handle bases zero and one separately. This removes no true records. For polynomial output expressions the screen implies $\nu=\log(1+\max m)\le H+O_F(\log B)$ as in [the chart analysis](../charts/README.md). For two false endpoints the support fraction is then at most $2^{-2B+4H+O_F(\log B)}$. X.10 has $\rho>4$ eventually, so (1) holds unchanged. This uses the forest count on the *core* natural outputs, with no free parameters. It does not grant the semantic comparison a polynomial-time algorithm.

Projection now produces a core at cost at most $h$. FP's completion gives a full record at cost $O_F(h+j+1)$, sufficient on a legal sequence. Only the core inherits the same cap. Unscreened polynomial passes through the guard cannot be substituted for semantic passes.

## Extension B · using few live values

Assume the **unweighted interface estimate** of FP, CutAudit §1, as an additional hypothesis. It bounds the log of the number of possible outgoing sets from fixed inputs by $v\log v+\beta v+o(L)$ for $v=O(L)$ gates, $o(L)$ incoming and outgoing live values and fixed ordered final arity. Use a fixed number $k$ of stages, shares $\pi_i>0$ summing to one, stage caps $v_i=2\pi_i G-a_iD$, and $a=\sum a_i$. Earlier final outputs must be carried. The dependency order and cuts may vary by circuit. Count only pairs admitting this form. The same full-cap height count is required, extended to $2G+AD$ for a fixed $A$ if needed.

For $H<KD$ multiply the successive bounds, sorting boundary values without a free permutation. The log count is at most

$$
 \sum_i(v_i\log v_i+\beta v_i)+o(L)
 =2B+(C-a-2\mathcal H(\pi)+o(1))L.
$$

Here $\mathcal H(\pi)=-\sum_i\pi_i\log\pi_i$. Each false rectangle has fraction at most $2^{-2B+o(L)}$. For $H\ge KD$ ignore all cuts and repeat (1), keeping the extra penalty $(\rho-4)KD=(K+o(1))L$ for screened cores, or $(\rho-2)KD$ for ordinary outputs. Choose fixed $K>2\mathcal H(\pi)$. Thus a sufficient criterion is

$$
 \boxed{a+2\mathcal H(\pi)>C+\sigma.}
$$

If stages can overlap, impose consecutive cuts in a valid topological order. A small graph separator alone does not meet the hypothesis. Never add this entropy credit again as a height credit without a joint count.

| Live cuts | Needed $a$ above $\sigma$ | Example |
|---|---:|---|
| None | 2.523372… | General two-list budget |
| Balanced midpoint | 0.523372… | Nearly all pairs may still be missing |
| Two equal-third cuts | −0.646552… | At $h\le2G$ any $\sigma<0.646552…$ with the exact limiting inequality works |

A useful structural weakening at the midpoint follows by pruning the DAG to ancestors of the two lists. Let $s$ be the number of gates common to both ancestry sets. If $s=o(L)$ and the two private sizes differ by $o(L)$, order the shared prefix, left private gates, then right private gates. At the cut after the left side, only shared values and the fixed left outputs are live. The actual stage shares converge to halves when total cost is asymptotic to $2G$. Use the actual lengths inside $v\log v$ so their sum keeps the full discount. For total cost below $(2-\delta)G$ with fixed $\delta>0$, (1) alone wins at density $2^{-O(L)}$. This gives the same midpoint criterion without assuming a narrow internal cut within either private calculation.

FP's scalar decoder with the auxiliary false polynomial still cannot pass the strict criterion by this argument. Cutting an arbitrary number into equal chunks spends the same leading entropy credit. The missing step is to generate or force a large enough union of complete passes for the *actual* core.

**Balance is automatic for the shared-ancestor version.** In fact assume only $s=o(L)$ uniformly across the submitted DAGs, along with the budget and density. Under all-false, remove pairs where either endpoint has an ancestor circuit of size at most $(1-1/\sqrt\lambda)G$. For one side, X.10 and the single-endpoint support estimate bound this fraction by $2^{-B+R(1-1/\sqrt\lambda)G+o(L)}=2^{-\omega(L)}$. The unused output may be duplicated with no gates for a fixed joint arity. A small projection times the entire other pool still has that same density bound. Removing both exceptional sets is negligible compared to $2^{-O(L)}$. Among survivors each private size exceeds $(1-1/\sqrt\lambda)G-s=(1-o(1))G$ and their sum plus $s$ is at most $2G-aD$. They are therefore balanced. The midpoint criterion applies, so **sublinear shared ancestry alone buys two units in the discount coefficient**, conditionally on the interface estimate. This is a counting statement about restricted false coverage. It gives no construction forcing the large union.

## Reproducible measurement

Build with `cc -O3 -std=gnu11 cover.c -o cover`. Run `./cover B N rows.txt`. Each line contains exactly three nonnegative decimal integers separated by single spaces, `h i j`, with zero-based, ordered label IDs below $N$. The last newline is optional. Repeats are merged at minimum cost. Include both orders when both have been established, and keep diagonal pairs. A permanent miss contributes the baseline only. Input limits are 256 MiB of immutable regular file, 16 million lines, $4\le B\le2^{30}$ and uint32 costs and counts. These explicit catalogs do not represent the exponentially large pools required for an asymptotic argument.

The mmap reader checks framing and ranges. It cannot check primality, DAG semantics, source charges, full witnesses, legality of a scale or validity of the asymptotic bound. Never mix experiments, presentations or pools. The catalog is sorted by pair then minimum cost in $O(m\log m)$ time and $O(m)$ space. The CSV reports the term defining $T$ and the normalized margin $\text{term}/L-C$. Negative terms cannot improve the zero baseline. The selected budget maximizes the certified lower endpoint. Overlapping intervals do not prove uniqueness. The coded price is the unrestricted joint price. The interface credit must be justified separately.

The pricing code uses outward interval arithmetic in signed 128-bit integers with 44 fractional bits. For the reduced mantissa $x\in[1,2]$ it sums 18 odd terms of $2\operatorname{atanh}((x-1)/(x+1))$. The omitted tail is at most $2\cdot3^{-37}/(37(1-1/9))<2^{-44}$. Integer scaling and division round outward, including negative values. Range reduction handles up to 64-bit counts before the series. The largest products in these domains are below $2^{127}$ (the price is under 32 and the cost magnitude at most $2^{32}$ before scaling). The printed endpoints round outward again. `fuzz.c` tests malformed lines, compares deduplication to a dense matrix, and checks price intervals against long double. These intervals enclose the finite expression only. There is no finite numerical upper bound supplied here for the asymptotic remainder.
