# Chart replacement for large arithmetic witnesses

This note proves a restricted replacement theorem. Its transfer to a complete favorable verifier remains open. Logs are binary. Count addition and multiplication gates from 0 and 1. Signed values use differences of two natural outputs. An existence bound on circuit size leaves the cost of finding the circuit open.

## A limitation of DB66's small-output approach

In *A cheaper diagonal presentation*, pp. 4–6 (FP), let $T=2^j$. The required guard pair has parameter $C=2Y+5$, $Y\ge4T$, and absolute Pell index at least $Y$. The recurrence gives a coordinate of magnitude at least $2^{Y-1}$. Every full exact record needs $\Omega(T)$ expanded bits. The positive-index guard construction, including congruence quotients, costs only $O(j+1)$ gates by FP's fixed-size matrix powering. A fixed-degree rational chart with $2^{o(j)}$-bit coefficients and a replacement with $2^{o(j)}$-bit seeds would give integral outputs of $2^{o(j)}$ bits. Thus it cannot cover the whole FP record. Target a small circuit for the semantic core on p. 6, followed by the guard construction. Even a core coordinate can have very large expanded length.

## Replacement theorem

Fix the numbers of variables, rows and affine forms. Write

$$
 Q_b(X)=c_b+G_b X,\qquad X\in\mathbb Z^n,
$$

where the stacked integral matrix $G$ has full row rank. Several rows may use the same form. Require $Q_b\ne0$. Give each row $i$ its own scalar $Y_i$. With $b=b(i)$, require

$$
 h_i Q_b^{m_i}\mid P_i(X,Y)=f_i(Y_i)+Q_b R_i(X,Y),\qquad
 f_i(y)=A_i y^2+B_i y+C_i .
$$

Here $h_i,m_i\ge1$, $A_i\ne0$, and $\Delta_i=B_i^2-4A_iC_i\ne0$. Let $H\ge1$ bound bit lengths of the affine and quadratic data and $h_i$. Set $m=\max_i m_i$, and let $t$ be the number of rows. The $R_i$ are outputs of an integral division-free circuit of size $s$ with 0 and 1 as its only free constants. It may use all variables, and its degree is unrestricted.

**Claim.** Given any integral solution, there exists another preserving the signs of all the $Q_b$, with each seed and each denominator of at most

$$
 W=O_{\rm format}((1+m)^{t+1} H)
$$

bits. The seeds, all $P_i$, all exact signed quotients and all $R_i$ can be supplied together in $O_{\rm format}((s+1)W)$ gates. Their expanded lengths may far exceed $W$.

The proof uses quadratic reciprocity and Linnik's theorem that each reduced progression modulo $M\ge2$ contains a prime of size $O(M^C)$ for an absolute $C$. No distribution conjecture is needed. The theorem allows independent affine forms, shared denominators and arbitrary multiplicities. It requires a separable quadratic in a private variable on each row at its pole. These restrictions differ from DB66's general vector result for one simple pole.

### 1. Reserve precision at exceptional primes

Choose a nonsingular square column minor of $G$ with absolute determinant $d$. Put bars on the original solution and its values. Let $S$ consist of the prime divisors of $2d\prod_i h_i A_i\Delta_i$. Fix $p\in S$. Write

$$
 e_b=v_p(\bar Q_b),\quad u_i=v_p(h_i),\quad n_i=v_p(\Delta_i).
$$

Choose $K=K_p$ so that for each row either

$$
 u_i+m_i e_b\le K \quad\text{or}\quad e_b>2K.
$$

Start with $K_0=2+\sum_i(u_i+n_i)$. Whenever a row violates the dichotomy, increase $K$ to $u_i+m_i e_b$. This row remains in the first class forever. There are at most $t$ increases, each by a factor at most $1+2m$. Thus

$$
 L=\prod_{p\in S}p^{2K_p+1},\qquad M=dL,\qquad
 \log M=O_{\rm format}((1+m)^t H).
$$

The estimate follows by summing the logarithms of the original integer data. Use of the original valuations is existential.

### 2. Replace each affine value by a signed small product

For each $b$ separately write

$$
 \bar Q_b=\epsilon D a,\qquad D=\prod_{p\in S}p^{e_b(p)},\quad (a,M)=1,\quad a>0,\quad \epsilon\in\{-1,1\}.
$$

For every prime $q\mid a$, every row at this pole has $f_i(\bar Y_i)=0\bmod q$. Hence $\Delta_i$ is a nonzero square modulo $q$. The quadratic character $\chi_i$ of the squarefree part of $\Delta_i$ therefore satisfies $\chi_i(a)=1$. A square discriminant uses the trivial character. Its conductor divides $4|\Delta_i|$, which divides $M$ by the precision reserved above.

For $r_p=v_p(M)$, leave $e_b(p)<r_p$ unchanged. Otherwise replace it by $r_p$ or $r_p+1$ of matching parity. Write $D'$ for the resulting product. Then $D/D'$ is a square, and $\log D'\le2\log M$. Define a reduced progression $\alpha\bmod M$ locally by

$$
 \alpha\equiv
 \begin{cases}
 a(D/D')& e_b(p)<r_p,\\
 a &e_b(p)\ge r_p
 \end{cases}
 \pmod {p^{r_p}} .
$$

In the first case the ratio is a unit at $p$. Thus $\alpha/a$ is a square in $(\mathbb Z/M)^\times$ by CRT. Every $\chi_i(\alpha)=1$ at this pole regardless of dependencies among the characters.

Choose a prime $\ell\equiv\alpha\bmod M$ by Linnik. Set $Q_b'=\epsilon D'\ell$. This preserves the original value modulo $M$ and its sign, costs $O(\log M)$ bits and has only one prime factor outside $S$. At that prime all required quadratic roots exist. Different poles may receive the same prime.

For the columns outside the chosen minor, reduce the old $X$ entries modulo $M$. Solve the square system on the remaining columns for the prescribed $Q'$. The adjugate formula shows that the change from the old vector is integral and divisible by $L$ since every change on the right is divisible by $dL$. It gives $O_{\rm format}(H+\log M)$-bit entries of $X'$. This is the only place full row rank is used.

### 3. Lift coupled rows

At $p\in S$, set $K=K_p$. In the first class of step 1 the valuation $e_b$ is unchanged, and preserving $Y\bmod p^K$ suffices for every such row. Freeze those entries at their old local values. In the second class both old and new $Q_b$ vanish modulo $p^{2K+1}$. For any row in this class,

$$
 (2A_i\bar Y_i+B_i)^2=\Delta_i+4A_i f_i(\bar Y_i)\equiv \Delta_i\pmod{p^{2K+1}}.
$$

Thus $d_i=v_p(2A_i\bar Y_i+B_i)=n_i/2<K$, including at 2. For these entries set $Y_i=\bar Y_i+p^K Z_i$. The polynomial

$$
 P_i(X',Y)/p^{K+d_i}
$$

has integral coefficients in the $Z$'s and reduces modulo $p$ to a nonzero multiple of $Z_i$. Indeed the constant term before scaling is divisible by $p^{2K+1}$, the pure quadratic term by $p^{2K}$, and the entire perturbation by $p^{2K+1}$. Thus the normalized system starts at zero modulo $p$ with an invertible diagonal Jacobian. From a root modulo $p^a$, add $p^a$ times a correction vector. Reduction modulo $p^{a+1}$ gives an invertible linear system for that correction. Iteration supplies all required digits while preserving the first class.

At $p\notin S$ dividing a new denominator, take all rows requiring this prime at once. They reduce to separate quadratic equations, each with a simple root by step 2. Their Jacobian in the affected coordinates is again diagonal and invertible modulo $p$. Freeze unused entries at zero and lift digits. Finally combine the local vectors by CRT with modulus $\operatorname{lcm}_i(h_i|Q_{b(i)}'|^{m_i})$. Its bit length is $O_{\rm format}(H+m\log M)$. This proves the seed bound.

### 4. Synthesize large exact quotients

For one positive denominator $D$ of at most $W$ bits, represent each signed gate value as $u=Dq_u+r_u$, $0\le r_u<D$. For addition or subtraction use

$$
 q_{u\pm v}=q_u\pm q_v+\lfloor(r_u\pm r_v)/D\rfloor .
$$

For multiplication use

$$
 q_{uv}=Dq_uq_v+r_uq_v+r_vq_u+\lfloor r_ur_v/D\rfloor .
$$

All residues and correction terms can be hardwired and paid by binary expansion in $O(W)$ gates each. Negative values use ordinary Euclidean division. Initial seeds and their quotients have $O(W)$ bits. Simulate each signed operation with a constant number of natural gates. The transformation needs $O((s+1)W)$ gates per denominator including construction of the small quadratic data. Use the absolute denominator and restore its sign at the end. These nonuniform circuits have no division instruction. Zero final residue is guaranteed by steps 1–3.

## Consequences and limits for FP

* A sufficient certificate along an unbounded sequence of indices is a chart as above with $s,H,m=2^{o(j)}$ together with a signed decoder of size $2^{o(j)}$ that maps **every admissible integral seed** to a genuine semantic core record. It suffices to cover the preserved signs. All natural decomposition witnesses, pins, selector branches and exponents must be supplied, and at least one admissible seed must exist. Then the replacement costs $2^{o(j)}$ gates and FP pp. 5–6 pay for the remaining guard and Pell helpers. No such complete decoder has been established.
* For a fixed pole the map from progression units to the simultaneous quadratic signs is a homomorphism. If the sign map has rank $r$ over $\mathbb F_2$ after coding $+1,-1$ as $0,1$, its kernel has fraction $2^{-r}$ of units. Step 2 moves a possibly long product of good primes to a single prime in that kernel while preserving the required local units. This statement about classes does not count affordable circuits.
* Separability matters. For $Q^2\mid Y^2-Q$, any prime dividing $Q$ exactly once makes the condition impossible modulo its square. Yet $Q=r^2,Y=r$ works. A shared scalar across two rows is also outside the theorem. Even individually solvable quadratics can have disjoint roots modulo a prime.
* FP pp. 8–9 allow exact domain checks in the semantic experiment. One may additionally require $m\le\lfloor\log_2 z\rfloor$ for each active $z=g^m$ with $g\ge2$, and $z\ge1$. This holds for every true tuple. With $H_Y=\log_2\max(1,\log_2\max(1,\max Y))$ on the paid tuple and fixed polynomial output expressions, it gives $\nu=\log_2(1+\max m)\le H_Y+O_F(\log B)$ on legal scales. FP's support cost becomes $2^{-B+2H_Y+O_F(\log B)}$. In its weighted extraction criterion replace $(\rho-1)H_Y-\nu$ by $(\rho-2)H_Y$, absorbing logarithms. At the strict cap no separate bound $\nu=o(L)$ is required for the screened population. This restricts the allowed false submissions. Determining this comparison on compressed signed data is a separate computational issue.

## Sources and verification

The FP references are to *A cheaper diagonal presentation*, 23 December 2026, pp. 4–9. DB66 refers to *The last joint bit*, pp. 14–15. The two external inputs are [quadratic reciprocity](https://dlmf.nist.gov/27.9) and [Linnik's least-prime bound](https://arxiv.org/pdf/0906.2749#page=4). The argument has no proof assistant verification.

From this directory run the following.

```sh
cc -std=gnu11 -O3 -Wall -Wextra -Werror check.c -o /tmp/lfcharts
/tmp/lfcharts | cmp expected.txt -
```

The deterministic C checks cover 667 good primes for the character identity with radicands −1 and −5, 3,000 coupled two-row lifts at 2, 3 and 5 with squared denominators and 300,000 signed quotient identities. The lift test isolates step 3 by generating local inputs that satisfy its high-valuation hypotheses. It does not search for a global chart, implement the prime bound or test the whole verifier. The optimized and address/undefined-behavior instrumented builds matched.

## A no-hit obstruction to finding the chart

There is a constraint on this route even assuming a perfect decoder. Here is a deterministic consequence of FP's no-hit property, independent of the forest count.

**Uniform completion lemma.** From a circuit of size $h$ supplying a valid semantic core at the diagonal, one can *write down* a complete polynomial certificate circuit in time polynomial in $j+h+1$, under FP's fixed representation and guard synthesis. The writer need not test core validity. For every active nontrivial power the true exponent satisfies $m\le\log_2 z\le C_F2^h+O_F(\log(j+2))$. Choose $w=h+O_F(\log(j+2)+1)$ large enough. Evaluate the paid DAG and the fixed exponent expressions modulo $2^w$, including all signs. The residues give the actual binary exponents on true inputs. The branch selectors are similarly recoverable. For the guard one may take the transparent $Y=2^{j+2}$ construction of FP p. 5, whose initial honest power helpers have polynomial total bit length and are given by the explicit recurrence construction. The subsequent matrix powers require only the binary digits of the indices. Append their signed circuits, inactive zeros and the fixed tag data. If a branch classification is not supplied, try every branch of the fixed finite disjunction and output a list. Correctness is required only on true inputs. This avoids the assumption that an arbitrary enormous signed circuit value can be read efficiently.

**Printer test.** Fix a total uniform candidate generator, with a time cutoff, which takes a string of $b$ bits of advice and $1^j$ and emits candidate core circuits. Suppose for infinitely many $j$ some advice yields a genuine core, and enumerating all advice and completing all emitted items takes at most $2^{(1-\epsilon)j}$ time for a fixed $\epsilon>0$. This contradicts FP. A single fixed printer runs that enumeration and frames every syntactically well-formed item on one list. Its code eventually fits. Variable advice lengths and cutoff bounds can be swept with polynomial overhead by enumerating pairs of nonnegative integer exponents with sum at most $(1-\epsilon/2)j$ and budgeting a generation-and-completion clock per string. In particular $b=o(j)$ and per-string cost $2^{o(j)}$ are impossible on an infinite successful sequence. The writer does not have to recognize the correct candidate.

**Consequence for the theorem above.** Suppose a fixed algorithm in $2^{o(j)}$ time, possibly with $o(j)$ advice, supplies the charts and a total decoder, with fixed dimensions and $s,m=2^{o(j)}$. Suppose the decoder emits genuine core circuits from all admissible seeds of the required signs. It may be a circuit template, or an algorithm writing circuits in $2^{o(j)}$ time from the seed data and synthesized quotients. If $W=o(j)$, enumerate the signed seeds of the replacement bound. Their total enumeration costs $2^{o(j)}$. Check divisibility by evaluating the perturbations modulo the small denominators and synthesize the quotient circuits by the signed carry identities. All carries can be computed from the residues in time polynomial in the circuit size and modulus length. The printer test excludes this situation. A mere $W=2^{o(j)}$ bound does not allow the same enumeration.

**Stronger exclusion at good primes.** Suppose $h_i=1$ for every row and a solution has every affine value coprime to $2d\prod A_i\Delta_i$. Then $H=o(j)$ already suffices for the exclusion, even when the powers make $W$ much larger than $j$. Take a modulus divisible by $d$, all the character conductors and all exceptional primes, for example $8d\prod_i |A_i\Delta_i|$. Its length is $O(H)$ in fixed format. Enumerate sign patterns and unit residue classes of all absolute affine values, and the free coordinates of $X$ modulo that modulus. The correct choice occurs among $2^{O(H)}$ candidates. Replace each absolute affine value by a prime in that progression. The proof of step 2 works with $D=D'=1$. Brute force up to Linnik's polynomial bound in the modulus, including trial division and the search for simple roots, costs $2^{O(H)}$ time. Unknown absolute constants can be absorbed by the clocks in the printer test. Solve for $X$, lift simultaneously one digit at a time, and use CRT. This costs at most $2^{O(H)}\operatorname{poly}(s,m,H)$ including the perturbations. All local simple root choices work by step 3. Thus no uniformly cheap total decoder on this good-prime family can succeed infinitely often under those hypotheses.

This is a restriction on a proof strategy. It leaves room for larger coefficient data, nonuniform descriptions, hard seed selection, exceptional primes, or a route giving only existence. It is consistent with DB67's distinction between writing an integer and extracting one of its remote digits. Here the low-bit extraction succeeds because a true exponent has an independent length bound.
