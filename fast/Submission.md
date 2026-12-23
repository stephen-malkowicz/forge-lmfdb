# Staged crossing at the scanner's own diagonal

**Result.** A nonuniform construction below gives correctly screened, complete modular lists on every ordered pair for one fixed version of the favorable core. Its two cuts have width $O_F(D)$. Its gate price depends on the number of large signed coordinates. It misses the requested price. There is also an obstruction to compressing this construction, even after dropping the auxiliary scalar equation. No separation or infinite target-budget lower bound follows.

## The fixed problem

All logarithms are binary except $\ln$. Use [the joint budget](../lanes/crossing/README.md), with $T=2^j$, $B\ge j^{A_0}$, $A_0\ge2$ as required by Crossing, $\log B=o(j)$, $N\gg 2^B/B$ distinct $B$-bit primes, $\lambda=\log B$, $\mu=\log\lambda$, $L=B/\lambda$, $D=L/\lambda$, $G=L+\mu D$. In particular $j=o(D)$ and $\mu^2/\lambda=o(1)$. Count distinct ordered pairs, with diagonal pairs included. Every initial label except zero and one is paid. Use one joint gate order. A live value includes any earlier final output still needed.

Use the implementation in [Core.md](Core.md) with the following choice made **before compilation and diagonalization**. Give each active base, exponent and result a dedicated natural slot, a sum of four squares of signed differences. Equate a slot to its original expression by a polynomial equation and retain that equation, all original witnesses, selectors, pins, inequalities encoded by natural slacks, and all branches. Use the slot as the power argument everywhere a literal domain or power test is performed. Keep the elementary zero and unit cases explicit. This fixes a finite list once. The universal printer must see that very list. If a prior encoding instead forces a literal integer comparison on an arbitrary expression with cancellation, the following substitution need not work unchanged. The choice of slots costs genuine witnesses.

The use of the NQ/FP manuscripts is specific. Assume the simulation, honest tag, bounded soundness, short accepting history and native word construction of FP pp. 2–8, MachineAudit §§1–4, and NQ §§4–6. Extra slot aliases leave the exact relation unchanged. Decomposing an integer into four squares needs at most four integers with at most its bit length, so the polynomial-in-$T$ **bit** bound survives. FP's scanner enumerates completed bounded printer lists and accepts precisely if all items can be refuted. A true hit at its own tag projects to a bounded base record of cost at most $T$, forcing acceptance by bounded soundness, contradicting the hit. Consequently at each such diagonal index there is an accepting computation and a complete true core $X_j$ with signed-coordinate bit lengths at most $2^{cj}$, for some fixed $c$. This inference gives no small gate bound. Select one such record once per index. No algorithm for finding it cheaply is presumed.

## A lift without a common scalar

Use distinct signed coordinates for the four-square components. Normalize a signed value to its two nonnegative parts. This convention applies where only its difference is used. If the raw labels have separate occurrences, treat those as separate nonnegative coordinates instead. Fix a constant integer $a>c+3$ large enough to bound by $2^{aj}$ all actual exponents for bases at least two. Such a bound follows from $m\le\log z$ and the short record. Preserve the pins, branch choices, zero helpers and **every** signed coordinate with absolute value at most $2^{aj}$ exactly. This includes every component in a nontrivial exponent slot. In elementary branches with base zero or one freeze the base, the result and the zero/positive exponent case. Large positive elementary exponents may remain positive without retaining their magnitude.

Enumerate the remaining coordinates $x_1,\ldots,x_s$ in the fixed order, with $s\le r$ for a constant $r$ fixed by the arity. Let $K=2^{aj}$ and $P_i=2^{K^i}$ for $1\le i\le s$. At external prime $p$ replace the signed value by the positive integer
$$
 x_{i,p}=P_i+c_{i,p},\qquad
 c_{i,p}=(x_i-P_i)\bmod p\quad(0\le c_{i,p}<p).
$$
Use a zero negative part. All formulas are over paid integers. The residues choose the circuit offline. The circuit is given neither the prime nor a division operation nor an oracle. There is no common decoder equation $W$. For the other endpoint repeat with $q$, sharing the same $P_i$. Reusing the first list when $p=q$ is allowed.

* Every polynomial equality still holds modulo its prime by substitution, including all alias equations, quotients, digit relations, order certificates and natural decompositions. Exact selectors and pins have been retained.
* Every natural slot is genuinely a sum of squares. A slot with a changed component is at least $P_1^2$ and any unaffected slot equals the old one. Bases at least two stay at least two. Elementary results and the zero versus positive exponent cases are preserved.
* For $g\ge2$ the actual exponent is unchanged. Hence $z'\equiv z\equiv g^m\equiv (g')^m\bmod p$ with no exponent reduction. If the result was changed, $\log z'\ge2K>m$. Otherwise its original screen holds. All inactive slots follow the fixed branch convention.

Thus this gives a rule for constructing both full submissions, including the old auxiliary coordinates, given a short accepting history. It is an existence argument in a specified presentation. The finite C checks do not instantiate the exponential scanner.

### Which obstruction was avoided

For the selected history let $I,E$ be the native position and weight in [Core.md](Core.md). For **any** menu of at most $2^{\tau L+o(L)}$ nonzero polynomials in this pair, with separate degrees and coefficient bit lengths at most $2^{o(j)}$ uniformly and fixed $\tau$, all but a $2^{-B+\tau L+o(L)}$ fraction of primes avoid **every** menu equation. Indeed the row lemma there makes each true integer $P(I,E)$ nonzero. Its bit length is $2^{O_F(j)}$ by the short record, so counting distinct prime divisors and taking a union proves the assertion. The lifts respect the same residues. A union over the two endpoints only costs a factor of two. This handles the hidden rational-scalar eliminants in that note, independent of whether a scalar wire occurs. A menu chosen afresh for each prime without a size bound is outside this statement.

### Charging the two cuts

The masks $P_i$ use $1+saj$ gates by successive squaring after forming 2. All frozen outputs together cost $O_F(j+1)$ by binary expansion. To build one arbitrary $B$-bit correction, let $t=\lfloor\lambda-3\mu\rfloor$, $b=2^t$ and $k=\lceil\lambda\rceil$. Only sufficiently large scales matter. Precompute all digits up to $b$ by unit additions. Partition the base-$b$ digits into $k$ consecutive equal-length blocks using high zero padding. Put $w=\lceil B/(tk)\rceil$. Precompute $1,b,\ldots,b^w$. In each block, group local powers of $b$ by nonzero digit, sum each bucket, multiply by that digit, then add the resulting terms. Combine the $k$ blocks by Horner's rule in base $b^w$. Empty blocks are zero.

The price is at most $kw+O(kb+b+w+k)=G+2\mu D+O(D)$. Tables, partial sums and retained block outputs occupy $O(D)$ live labels. Execute the corrections serially. Only fixed many completed outputs, shared masks and pins need to survive between them. Thus the joint price is bounded by
$$
 h_{\rm lift}\le 2s(G+2\mu D)+O_F(D+j+1).
$$
Cut after one third and two thirds of the actual gates, with integer rounding. Both cuts have width $O_F(D)=o(L)$, even if a cut is inside a block. This proves **full distinct-pair coverage at the displayed relaxed price**. Suppressing the factor $s$, or using the fact that an offline circuit description is short as a gate count, would invalidate the argument.

## Why these submissions cannot meet the target

They are deliberately easy to audit. In the chosen active word, NQ's width guard (equation labelled guard in NQ §5) uses $2^n$ with $n\ge T$. Retain that call literally. Its exponent is unchanged. At least one component of its result has magnitude at least $2^{n/2}/2>2^{aj}$ eventually. Its lifted result is at least $2^{2K}>2^n$ because $n\le K$. Hence both endpoints are false as integer cores. This is a specific failed equality, irrespective of the scalar obstruction.

There are two ways to quantify the price of this defect.

1. Under FP's sublinear interface estimate, at $2G$ in equal thirds with $o(L)$ live at both cuts, the lifted lists can cover at most $2^{-(c_*+o(1))L}$ of the ordered pairs, $c_*=2\log 3-2(1+\beta)=0.64655257\ldots$. Indeed the largest raw bit length is $2^{O_F(j)}$, so each false endpoint supports at most $2^{-B+o(L)}$ of the primes. The product bound times the three-stage count proves the claim **without** the tall-output estimate for this construction. With a cap $2G+a'D$ split equally, the exponent becomes $c_*-a'$. Thus even an arbitrary recoding of these output values with the same two cuts needs $a'\ge c_*-0.6$ in the limit for the requested density. This is a necessary condition for this class, never a sufficiency statement.
2. There is a larger, elementary price for keeping width $O(D)$ **throughout**. The following proof does not need the sharp forest estimate, the word lemma or the short history, only the ordinary screened discrepancy bound for false endpoints.

### Space cost for all-false coverage

Fix constant arity, a constant $C_0$ and a limit of $C_0D$ live values at every cut. For **any** family of pairs witnessed by two false screened endpoints at this width, density $2^{-O(L)}$ forces
$$
 h\ \ge\ 2G+2\mu D-O_{F,C_0,\text{density}}(D). \tag{5}
$$
It suffices to consider $h\le 2G+2\mu D=O(L)$. Split at intervals of $\lfloor D\rfloor$ gates. For each interval of length $v$ the number of possible outgoing sets of size $s$ from $b_0$ known incoming values is at most
$$
 2^{2v+s}\frac{(b_0+v+s)!}{b_0!\,s!}.
$$
Here one may use a minimum conditional circuit of size $u\le v$ and sum over $u$ at a cost of $v+1$. To verify the count, take distinct computed values without dead gates. Expand the $s$ roots in every order by depth-first first occurrence. There are $u$ internal nodes and $u+s$ reference leaves. At leaf $i$ at most $i-1$ gates have completed. Reserve $b_0+i$ address choices, including a duplicate for the equal sibling at a right leaf. An equal-operand gate always has such a right leaf. Operations give $2^u$ choices, canceled by two orientations per gate including that bonus. Root permutations contribute $s!$ distinct words because values are distinct. The bound also allows carried inputs. The next block uses values in sorted order with no extra free permutation. Final output ordering costs only $O_F(\log L)$ bits.

Since $v,b_0,s=O(D)$ the factorial quotient is $v!$ times a multinomial with logarithm $O(D)$. Including choices of $s,u$ and summing the last partial block gives log tuple count at most
$$
 h\log D+O_{C_0,F}(L)=h(\lambda-2\mu)+O_{C_0,F}(L).
$$
For $h=O(L)$ raw integer bit lengths are at most $2^{h+O(1)}$. The screen bounds $m$ by the bit length of the result. A nonzero polynomial or power discrepancy therefore has bit length at most $2^{2h+O_F(\log B)}$. Each false endpoint supports fraction at most $2^{-B+O_F(L)}$. Multiply for two endpoints and sum over tuples. Density $2^{-O(L)}$ implies $h(\lambda-2\mu)\ge2B-O(L)$, giving (5). A larger hidden constant in $O(D)$ cannot cancel the divergent $\mu$.

### A necessary condition on any attempt to repair the lift

Fix one short history per scale. If both submitted lists are coordinatewise congruent to this history at their assigned primes, use **differences from the history** as the discrepancies, comparing signed coordinates and selectors. For outputs of bit length $2^{o(L)}$, every nonidentical endpoint supports only $2^{-B+o(L)}$ of the primes even if that endpoint happens to be some *other* exact solution. At the target with the FP interface bound, all but at most $2^{-(c_*+o(1))L}$ of the ambient pairs must therefore either be absent or have a submitted endpoint reproducing the selected history exactly. Prime-dependent recoding of the very same history cannot avoid reconstructing it. The same argument works with $2^{\tau L+o(L)}$ possible history pairs when $\tau<c_*-0.6$.

In particular the first third, of length at most $2G/3+O(1)$, can output a fixed history coordinate modulo one assigned prime **incorrectly over the integers** for only $2^{-B/3+O_F(L)}$ of the ambient pairs. Use the elementary bound with one marked output, and the same divisor count. Take a union over the fixed coordinates. This rules out depositing a nontrivial correction to a fixed coordinate early on a significant part of the population. It says nothing about an unlabelled intermediate value that acquires meaning only after the cut.

**Remaining problem.** Allow unrelated modular histories, or compute enough of a true history by arithmetic circuits. A construction must reconcile all word equations while paying for every helper. For instance the width power alone is cheap to repair exactly using $O(j)$ gates and the square decomposition of $2^n$ (one square for even $n$, two equal squares for odd $n$). That repair leaves the linked word products, reductions and quotients to be satisfied together. Neither a missing local scalar equation nor a low cost for this single power implies the joint bound. The gap to $2^{-0.6L}$ at $2G$ remains open.
