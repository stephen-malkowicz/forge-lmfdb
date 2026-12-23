# One unit of mass changes the collision series

For the arity-six partition shadow, the mass budget $N=20n$ at modulus $n$ produces a collision series with a squared conductor-three Dirichlet factor. Increasing the mass by one makes every fiber a singleton. Both budgets support every required residue tuple when $(n,30)=1$.

The statements below concern a uniform distribution on **distinct residue moment tuples**. Sampling positive multisets uniformly, weighting them by the number of realizations or charging the circuits that produce them gives different experiments.

## Observable and normalization

Fix $k\ge2$. For a finite multiset of positive integer weights with multiplicities $m_j$, put $x_i=\sum_j j^i m_j$ and fix $x_1=N$. The full homogeneous partition shadow has the same equality relation as

$$
H_{k,N}(x_2,\ldots,x_k)=
  \left(\prod_{i=1}^k x_i^{a_i}\right)_{\sum i a_i=k}
\quad\text{over }\mathbb Z/n.
$$

Indeed, a partition with $a_i$ blocks of size $i$ gives the displayed monomial by allowing different blocks to choose the same item. This sums the counts for exact equality patterns over all coarsenings. Ordered by refinement the transformation has diagonal one and integer inverse. This assumes observations indexed by individual partitions, or by one representative of each shape. Aggregating all coordinates of the same shape can introduce nonunits.

Let $A_{k,N}(n)$ be the number of ordered pairs with equal shadow, divided by $n^{k-1}$. It is the mean fiber size, one for an injection. The coincidence probability for two independent tuples equals $A_{k,N}(n)/n^{k-1}$. At modulus one put $A_{k,N}(1)=1$. CRT gives multiplicativity for fixed $N$.

**Positive realizability.** Write $c_k=k(k+1)/2-1$. If $(n,k!)=1$ and $N\ge c_k(n-1)$, every residue tuple has an exact multiset representative of mass $N$. Prescribe $x_1=N$ and solve for the binomial moments $B_i=\sum_j\binom ji m_j$ using $x_i=\sum_{\ell\le i}S(i,\ell)\ell! B_\ell$ with Stirling numbers of the second kind. The diagonal entries are units. Solve downwards for $m_k,\ldots,m_2$ in $[0,n-1]$ and set $m_1=N-\sum_{j=2}^k j m_j\ge0$. The support statement follows. In particular $c_6=20$.

## Finite dependence at every fixed nonzero offset

For integers $c,b$ with $b\ne0$ the following exact identity holds even at primes dividing $k!$ on the full residue domain.

$$
 A_{k,cn+b}(n)=A_{k,b}(n)=A_{k,b}\!\left(\gcd(n,|b|^{2(k-2)})\right).
$$

The first equality is reduction modulo $n$. To prove the second, consider $n=p^e$, $r=v_p(b)$ and $L=(k-2)r$. The monomials $b^{k-i}x_i$ force equality for all $i$ when $L=0$. Otherwise let $e\ge2L$. Every partner must be of the form $x'=x+p^{e-L}u$, with $u$ unique modulo $p^L$, by those same monomials. For every monomial $f$, the condition on $u$ is exactly

$$
 \nabla f(x)\cdot u\equiv0\pmod {p^L},
$$

because $2(e-L)\ge e$. Thus the number of partners depends only on $x\bmod p^L$. Averaging over $x$ gives the same answer at all $e\ge2L$. CRT finishes the proof.

Consequently the series $\sum_n A_{k,cn+b}(n)n^{-s}$ equals

$$
\zeta(s)\prod_{p\mid b}
\left[1+\sum_{e=1}^{2(k-2)v_p(b)}
  (A_{k,b}(p^e)-A_{k,b}(p^{e-1}))p^{-es}\right]
\qquad(\Re s>1).
$$

In particular $b=1$ gives $A=1$ identically. The proof uses the monomials of the full shadow and does not apply to an arbitrary projection.

**Arity four check.** For odd $p$, $r=v_p(N)$ and $q=p^e$ one has

$$
 A_{4,N}(q)=p^{\min(r,e)}
 [1+(1-1/p)\min(2r,e)].
$$

The observed variables reduce to $x_4,Nx_3,x_2^2,N^2x_2$. The factor for $x_3$ is immediate. For $t=x'_2-x_2$ the constraints are $N^2t=0$ and $t(2x_2+t)=0$. Each permitted nonzero valuation level contributes $1-1/p$ on average, since for given $t$ of valuation $v$ there are $p^v$ possible $x_2$. The zero difference contributes one.

## A singular stratum that recovers SC3

Define $A_3(n)$ using all three moments free and dividing ordered collisions by $n^3$. The SC3 coordinates $(z,xy-z,x^3-3xy+2z)$ are integrally equivalent to $(z,xy,x^3)$. For $q=p^e$, $p>3$, put $h=\lceil e/3\rceil$ and $g=\gcd(3,p-1)=2+\chi_{-3}(p)$.

$$
 A_3(q)=(1+1/p)p^{e-h}-1/p+
 g(1-1/p)\sum_{v=0}^{h-1}p^{2v}.
$$

To check the formula, cancel the equal $z$ coordinate. When $v_p(x)=v<h$, $x'^3=x^3$ requires the same valuation and gives $g p^{2v}$ choices of $x'$ by lifting each simple cube root of unity one digit at a time. For each $y$ there are $p^v$ choices for $y'$. When $x,x'$ are multiples of $p^h$, the number of $(y,y')$ solving $xy=x'y'$ is $q p^{\min(v_p(x),v_p(x'),e)}$. Summing over these two multiples and dividing by $q^2$ yields the first two terms. For example, expand $p^d=1+\sum_{i=1}^d (p^i-p^{i-1})$ and count pairs divisible by $p^{\max(i,h)}$.

At arity six with $N=20n$, any monomial containing $x_1$ vanishes. The remaining list is

$$
 x_6,\quad x_2x_4,\quad x_2^3,\quad x_3^2.
$$

The first three coordinates give exactly the free SC3 shadow. The variable $x_5$ is free. For odd $n$, the normalized collision count for squaring alone is $\sum_{d\mid n}\varphi(d)/d$ by the same difference calculation as at arity four. Therefore

$$
 \boxed{\displaystyle
 A_{6,20n}(n)=n A_3(n)\sum_{d\mid n}\frac{\varphi(d)}{d}
 \qquad(n\text{ odd}).}
$$

The factor $n$ comes from the free coordinate. In particular $A_{6,20p}(p)/p=(2-1/p)[1+(1-1/p)(2+\chi_{-3}(p))]$ for $p>3$. This yields a directly testable character coefficient. The corresponding LMFDB label is [1-3-3.2-r1-0-0](https://www.lmfdb.org/L/1/3/3.2/r1/0/0).

## Euler factors and a quantitative comparison

Set $B(n)=A_{6,20n}(n)/n$ and omit primes $2,3,5$ in all products, denoted by a subscript $30$. With $T=p^{-s}$, summing the displayed formula for $A_3$ in blocks of three gives

$$
 F_p(T)=\sum_{e\ge0}A_3(p^e)T^e
 =\frac{1+g(1-1/p)T+(p-1/p)T^2-T^3}
 {(1-T)(1-p^2T^3)}.
$$

The factor of the $B$ series is $B_p=F_p+(1-1/p)TF'_p$ because the square count at $p^e$ is $1+e(1-1/p)$. Hence for $\Re s>1$,

$$
 \sum_{(n,30)=1}\frac{B(n)}{n^s}
 =\zeta_{30}(s)^6 L_{30}(s,\chi_{-3})^2
   \zeta_{30}(2s-1)^3 \zeta_{30}(3s-2)^4 G(s).
$$

Here $G$ is the product of $B_p$ multiplied locally by $(1-T)^6(1-\chi_{-3}(p)T)^2(1-pT^2)^3(1-p^2T^3)^4$. For $D=|T|+p|T|^2+p^2|T|^3$ direct expansion gives

$$
 B_p=1+(6+2\chi_{-3}(p))T+3pT^2+4p^2T^3+O(D^2+D/p).
$$

Thus each remaining factor is $1+O(D^2+D/p)$, summably and locally uniformly in $\Re s>5/6$. Every local remainder at $s=1$ is positive, so $G(1)>0$. The Dirichlet character takes values $1,-1,0$ on residues $1,2,0$ modulo three. Its value $L(1,\chi_{-3})$ is positive by grouping consecutive terms. Bounded character partial sums give convergence locally uniformly for $\Re s>0$. The series for $B$ has pole order 13 at one, with leading coefficient

$$
 K=\frac{\big(\varphi(30)/30\big)^{13}
 L_{30}(1,\chi_{-3})^2 G(1)}{2^3 3^4}>0.
$$

In particular the following budgets give different orders of growth under **the same normalization**.

$$
 \sum_{\substack{n\le X\\(n,30)=1}}
 \frac{A_{6,20n}(n)}{n^2}
 \sim \frac{K}{13!}(\log X)^{13},
 \qquad
 \sum_{\substack{n\le X\\(n,30)=1}}
 \frac{A_{6,20n+1}(n)}{n^2}\ \le\ \zeta(2).
$$

For a direct proof, put mass $t^{13}B(n)n^{-1-t}$ at $n^{-t}$ for each $(n,30)=1$. As $t\downarrow0$ the moment of degree $j\ge0$ tends to $K/(j+1)^{13}$. These are exactly the moments of $K(-\log u)^{12}du/12!$ on $[0,1]$. Uniform polynomial approximation and the bounded total masses give weak convergence. Integrate $\mathbf1_{[1/e,1]}(u)/u$ by continuous upper and lower approximations, since the limit has no atom at $1/e$. Taking $t=1/\log X$ gives the claimed constant.

## Limit for the two-prime application

A nontrivial fixed-mass collision at both primes forces both to divide $N$, since a unit first moment makes the map injective. Each positive mass of at most $H$ bits can therefore contribute at most $\lfloor H/(B-1)\rfloor^2$ ordered pairs of $B$-bit primes, including repeats. For a catalog of $M$ such masses multiply by $M$ before deduplication. This bound concerns the same mass at both primes. It imposes no analogous bound on two different output lists sharing gates in the crossing reduction.

The exceptional family chooses the mass **after** choosing the modulus. No affordable verifier construction, lower bound for unrestricted circuits or infinite crossing follows.

## Reproduction

Run `sh check.sh` on Linux with GCC. It compares optimized and ASan/UBSan builds to `expected.txt`. The tests use exact counts, anonymous memory maps and no floating-point thresholds. They cover 44 prime powers, direct arity-six tuple enumeration through modulus 13 on selected primes and composites, 400 deterministic randomized gcd reductions, three deeper dyadic checks, 5,000 positive realizations and 20,000 termwise Taylor checks. Tests over moduli sharing factors with $6!$ apply to the residue model only. The large-depth cases compare derivative identities on sampled pairs. They do not enumerate exponentially many tuples. Leak detection is disabled under the sandbox tracer and mappings are explicitly released.

