# Forge experiments in integral recovery

Two finite experiments, one algebraic control and one Forge normalization test. Run **sh check.sh** here on Linux with a 64-bit C17 compiler supporting unsigned 128-bit integers, GMP development headers and sha256sum. The script checks both fixtures, runs native and ASan/UBSan builds, compares transcripts within the host and tests seven malformed files. LeakSanitizer is disabled for sandbox compatibility. No network or Python is required. The histogram of residues is exact. Shannon bits are descriptive binary64 values. All assertions about recovery, ranks, carries and precision use integers.

## 1. What an algebraic L-function coefficient can hide

The fixture uses the [LMFDB newform 23.2.a.a](https://www.lmfdb.org/ModularForm/GL2/Q/holomorphic/23/2/a/a/) and its [underlying data](https://www.lmfdb.org/ModularForm/GL2/Q/holomorphic/data/23.2.a.a). The file **traces** is the first 1,000 integral traces of the newform orbit, one per line starting at 1. **basis** is the independently displayed expansion through 99, expressed as pairs in the basis $(1,u)$ where $u=a_2$ and $u^2=1-u$. These numbers use the arithmetic normalization. Orbit traces are sums of conjugate coefficients. Treating them as coefficients of the product of the conjugate L-functions gives the wrong observable.

Put $a_n=x_n+u y_n$ and $T_n=\mathrm{Tr}(a_n)$. The coprime-to-level Hecke relation at 2 gives $B_n=\mathrm{Tr}(u a_n)=T_{2n}+2T_{n/2}$ with a missing fractional index interpreted as zero. Therefore

$$
\binom{T_n}{B_n}
=\begin{pmatrix}2&-1\\-1&3\end{pmatrix}\binom{x_n}{y_n},
\qquad x_n=(3T_n+B_n)/5,\qquad y_n=(T_n+2B_n)/5.
$$

The first 500 pairs recover integrally and the first 99 agree with the expansion. For $i\le j\le500$, $ij\le1000$, all 3,050 tests pass using

$$
2\sum_{d\mid\gcd(i,j),\ 23\nmid d} d\,T_{ij/d^2}-T_iT_j=5y_iy_j.
$$

Indeed the sum is the trace of the Hecke product. Expanding in the quadratic basis proves the identity. The checks reuse some of the same traces in decoding, so the independent test uses distinct odd primes $p<q$, excluding 23. Keep the 86 products up to 500 as observations and hold out 96 with $500<pq\le1000$. No target index occurs among the individual primes or their even doubles.

| Available inputs | Held-out result |
|---|---|
| $T_p,T_q$ and shortcut $T_p T_q/2$ modulo 5 | 96/96 correct |
| Same shortcut modulo 25 | 29/96 correct |
| Add $T_{2p},T_{2q}$ modulo 25 and recover $y_p,y_q$ modulo 5 | 96/96 correct |
| Three observed corners with a pivot nonzero modulo 5 in the oriented table | 46 exact recoveries, 50 abstentions, 618 qualifying rectangles |

For the last line set $R_{pq}=(2T_{pq}-T_pT_q)/5$. The rank-one factorization $R_{pq}=y_py_q$ gives $R_{pq}R_{ij}=R_{pj}R_{iq}$. The test divides exactly in the integers and verifies the unknown trace. It never uses transpose completion. For example $T_3=0$, $T_{167}=12$, $T_{501}=20$. The naive prediction of zero survives at 5 and fails at 25. These are exact identity checks, with no statistical learning claim.

### Precision and tensor arity

At precision 5 the two-observation map takes 25 occupied coordinate states to five for uniform index $1\le n\le500$. Its empirical entropy loss is 2.30623247 bits. No loss occurs at 2, 3, 7 or 11. Sample sparsity at higher precision can hide an integral defect. The Smith factors are 1 and 5, so the loss for uniform ambient input modulo $5^k$ is exactly $\log_2 5$ bits for every positive $k$.

For the tensor power of this **observation map** the Smith valuations are $j$ with multiplicity $\binom rj$. Indeed tensoring the integral unimodular row and column operations preserves invertibility. For uniform independent ambient coordinates modulo $5^k$ the exact output entropy in bits is

$$
\log_2(5)\sum_{j=0}^r\binom rj(k-j)_+.
$$

Divide by the input entropy $k2^r\log_2(5)$. If $k/r\to\alpha>0$ the ratio tends to $(1-1/(2\alpha))_+$ by concentration of a binomial variable with success probability one half. This is an arity versus precision experiment with a proved answer. A pure tensor input or a sampled Hecke sequence has a different distribution. No tensor decomposition rank or circuit lower bound follows.

The integer map is injective with cokernel $\mathbb Z/5$. Derived reduction modulo 5 gives a one-dimensional kernel and a one-dimensional cokernel. A kernel generator $(1,2)$ maps to $(0,5)$, so dividing by 5 and taking the cokernel after reduction detects the lost direction. In equal characteristic over $\mathbb F_5[t]/t^k$ the same integer matrix kills a free coordinate for every $k$. A separate comparison using diagonal entries $1,t$ retains the valuation profile. This distinguishes a naive reduction from a filtration-preserving model. Neither experiment constructs a perfectoid tilt.

## 2. A finite control for the weighted mask carry

Use the [row construction](../optimum/Rows.md) with nonnegative CRT indicators $e_i$ modulo $Q=\prod p_i^{2k}$. The four-row test uses the existing row primes and $k=36$. The eight-row test extends the same prime selection rule with $k=64$ as an arithmetic stress test. No assertion about the scanner accepting these permutations or scales is needed.

For a position permutation $\pi$ and any subset $S$ put

$$
C(S)=\left\lfloor\sum_{i\in S}2^{\pi(i)}e_i/Q\right\rfloor,
\quad f(S)=C(S)-\sum_{i\in S} C(\{i\}).
$$

This is the weighted mask column carry before and after removing singleton terms. If a fixed lift changes $e_i$ to $e_i-d_iQ$, subtract $\sum_{i\in S}d_i2^{\pi(i)}$ from the raw carry. The mixed part is invariant under these fixed changes. Mask-dependent lift choices require separate accounting.

For the Boolean incidence matrix $Z_{S,A}=[A\subseteq S]$, the matrix $f(S\cap T)$ equals $Z\operatorname{diag}(\mu f)Z^\top$, by inversion on subsets. Since $Z$ is unimodular its rational rank is the number of nonzero mixed coefficients. The program needs $O(n2^n)$ operations per placement for this rank and a single mapped array of $2^n$ integers. Enumerating all placements still costs a factorial factor. Rank concerns the entire mask space. For nested masks the intersection is already the smaller mask.

| Rows | Bits of Q | Placements | Weighted mask cases including empty | Fixed-order rank | All ranks, min to max | Maximum certified prefix | Upward rounding verified against GMP |
|---|---:|---:|---:|---:|---:|---:|---:|
| 4 | 2,974 | 24 | 384 | 10 | 1 to 11 | 13 bits | 9 bits |
| 8 | 11,061 | 40,320 | 10,321,920 | 186 | 24 to 246 | 29 bits | 28 bits |

The first rank-minimizing placement for four rows has positions $(2,1,0,3)$ and $f(S)=[\{0,1,3\}\subseteq S]$. The unique minimizer for eight has positions $(4,1,6,2,0,3,5,7)$. The degree is eight in 34,643 of 40,320 placements. The fixed eight-row order only needs 15 certified bits. Measurements of high rank can coexist with a short formula using a threshold.

### An exact interval test

At $d$ bits let $z_i=\lfloor 2^d e_i/Q\rfloor$. With weights $w_i$ equal to zero or the selected powers of two, define $L=\sum w_i z_i$, $U=L+\sum w_i$. For a nonempty mask, all possible completions yield a sum in $[L,U)/2^d$. If $L$ and $U-1$ have identical high parts after shifting by $d$, the carry is certified without further information. Refining prefixes gives nested intervals. Testing increasing precisions while retaining the largest precision so far gives the minimum common precision for this certificate. The one-sided upper prediction instead uses $U$ and needs comparison with the exact oracle. Keep these results separate.

**Boundary regression.** The full unweighted sum of the indicators is $1+cQ$. At each row the reduced denominator of $e_i/Q$ is $p_i^{2k}$, an odd integer. The truncation loss in that row is at least $1/(2^d p_i^{2k})$. Thus if $2^d<Q/\min_i p_i^{2k}$, lower truncation must cross the integer below. Both tests fail through 52 bits. Use the exact identity on this mask. On the remaining unweighted masks 6 and 15 bits suffice, respectively.

### A general nonuniform bound for the carry table

There is also an existence result independent of the size of $Q$. For any positive $n$, fix all the nonnegative weighted masks and permutations above, including the unweighted masks if desired. Write $c_w=\lfloor w\cdot x\rfloor$ for one vector $x\in[0,1)^n$. The full table is realizable by a single dyadic vector with at most $n(n+1)+n+1$ fractional bits per coordinate.

To see this, maximize $\delta$ on the compact polytope

$$
0\le y_i\le1,\quad 0\le\delta\le1,\quad
c_w\le w\cdot y\le c_w+1-\delta .
$$

Since the family is finite, $x$ admits positive slack. At an optimal vertex each active row has Euclidean norm at most $2^n$, using $1+\sum_{i=0}^{n-1}4^i\le4^n$. The box rows also satisfy the bound. Cramer's rule and the determinant bound give $\delta\ge 2^{-n(n+1)}$. Rounding each $y_i$ up at the displayed precision increases every dot product by at most $(2^n-1)2^{-n(n+1)-n-1}<\delta$. Lower inequalities persist and upper bounds stay strict. If a coordinate rounds to one, its singleton mask of weight one would contradict the strict upper bound, so every coordinate stays below one.

This surrogate may have different leading digits from the true vector. Existence gives an $O(n^3)$-bit encoding of the whole carry table. It gives neither a fast way to find the vector nor a free floor operation. It cannot substitute for the exact $e_i$ in the remaining equations. For a single mask it may be cheaper just to pay for its carry.

## 3. Next tests

1. **Recover an output with a paid description.** Freeze the frame, legal positions, canonical representatives and sign convention. Predict a withheld carry before seeing its output. Compare direct construction against pivot recovery and certified prefix reuse. Charge the anchors, the exact table, all reductions, slack and the live labels at both cuts. Test whole held-out rows as well as cells. Count distinct ordered labels after the full checker. The [conditional crossing bound](../reuse/Crossing.md) remains open at the requested density.
2. **Extend arithmetic ingestion.** Keep a ring table with integral basis, multiplication constants, discriminant and order index. Use offset arrays for exact coefficient vectors, conductor and orbit labels, and local polynomials keyed explicitly by prime. Reject unsupported encodings. For the archived conductor-five character the first raw Euler entry read as the factor at 2 conflicts with the series coefficient $i$. Require $P_p(T)\sum a_{p^j}T^j=1$ through the available degree in a common normalization. A failed convention is not evidence of a mathematical database error.
3. **Test analytic growth separately.** On integers prime to 5, let $\chi$ be the [quartic character](https://www.lmfdb.org/L/Character/Dirichlet/5/2/), assign the artificial additive cost $c(n)=\sum_p p v_p(n)$ and positive mass $e^{-c(n)}$. With labels $(n,c(n),\chi(n))$ the coefficient sum $Z_s$ is $\prod_{p\ne5}(1-e^{-sp})^{-1}$. This converges for every $s>0$ by comparison with the geometric tail. Retaining any fixed number of primes proves growth faster than every polynomial in $1/s$. On labels $(c(n),\chi(n))$ there are at most four states per cost $m$, each of mass at most $Z_{1/2}e^{-m/2}$. Thus the grouped sum is $O(1/s)$ as $s$ decreases to zero. The same bounds hold for suprema over finite reductions of the integer labels. Grouping positive masses decreases $Z_s$ for $0<s\le1$, and sufficiently fine reductions separate any finite subcollection. This separates the liquid and gaseous growth tests of Arithmetic Descent (17) in a model. The grading is engineered. An ordinary special value and a derived analytic descent theorem are separate questions.

Reproduce with the supplied fixtures before changing conductor. Treat the exact identities, the two finite arithmetic samples and any conjectural transfer as three different levels of evidence.
