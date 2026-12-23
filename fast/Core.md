# Limits on scalar decoders for native positions and weights

This note concerns the screened semantic core with the native word tests of *Near-quadratic Diophantine witnesses* (NQ). It gives a necessary condition for crossing. The infinite lower bound remains open.

A single **unconstrained** scalar cannot supply even two particular field values by rational functions of modest degree and coefficient length at the requested coverage and stage caps, subject to the menu and counting hypotheses below. No auxiliary polynomial in the scalar is required. The argument also applies to a class of actual circuit cuts even when each circuit uses its own decoder. In that version there is no menu charge.

## Which core and which wires

Fix the full-sweep scanner and height-$a$ recursive computation in *A cheaper diagonal presentation* (FP), pp. 6–8 and `MachineAudit.md` §§3–4, before choosing its own diagonal. The timer sweep ensures at least $T=2^j$ simulated steps on every accepting run. Retain the explicit first-parent single-start inclusion, with the NQ native inclusion test and all its ordinary word data. This is a choice among FP's implementations. For a different implementation the only timing input needed below is an identified active inclusion of width at least $2^j$ on every exact core.

Indeed, write $u=b^a$ for padded time and $b$ for the branching factor. On the first tape at the root the sentinel operand is

$$
A=2^{3u}\sum_{t=0}^{b-1} 2^{6ut}.
$$

The test is inclusion of $A$ in $A+Z-U_0$, with $U_0=\sum_{t=0}^{b-1}2^{6ut}$. Its width $n$ is at least $6ub-3u+1$, hence at least $2^j$. This uses the mask retained by the semantic core. It addresses the scope limitation of *Weaker Conditions*, p. 11, where a different obstruction uses the shared Pell guard.

In the rest of the note $d_w$ is the digit radix of this word test, $r$ its fixed number of digits and $k$ its precision parameter. Write $M$ for its row product and $Q=M^{2k}$. Let $I$ be the position word and $E$ its binary weight. Both are paid or fixed polynomial expressions in paid data. Unreduced representatives work as well. For instance use $I=\sum_{t<r}d_w^t T_t$ from the position digit representatives $T_t$ and the product of the last weight factors from the paid power and reduction results. The number of factors is fixed. No variable-length product is treated as a free circuit gate.

In every **exact** core the row conclusions of NQ §§4–6 give distinct primes $\ell_i>d_w$, indexed by positions $0\le i<n$, with

$$
 k\ge 2n,\qquad
 (I,E)\equiv(i,2^i)\pmod{\ell_i^{2k}},\qquad
 T_t\equiv\big(\lfloor i/d_w^t\rfloor\bmod d_w\big)
 \pmod{\ell_i^{2k}}. \tag{1}
$$

Here the inner remainder in the digit formula is an integer in $[0,d_w)$. The row order and label tests force squarefreeness. The ordinary sum of ones fixes exactly $n$ rows. The $n$ binary weights add to $2^n-1$, so no carrying is possible and every position occurs. These internal row primes are unrelated to the two external test primes. Equation (1) is never assumed for an inexact modular pass.

## A quantitative obstruction

Let $P(X,Y)\in\mathbb Z[X,Y]$ be nonzero of separate degrees at most $A_1,A_2$ and coefficient magnitudes $<2^h$. Set $w=(A_1+1)(A_2+1)$. Choose $w$ distinct row indices in $[0,J)$, with $J\le n$. If

$$
 h+\log w + A_1\log(J+1)+A_2J < 2k, \tag{2}
$$

then $P(I,E)$ cannot vanish modulo all their row powers. In particular it cannot vanish over the integers. Logs are binary throughout.

**Proof.** By (1), divisibility would give $\ell_i^{2k}\mid P(i,2^i)$ in each chosen row. The triangle inequality and (2) give $|P(i,2^i)|<2^{2k}$. Thus all these integers are zero. But a nonzero exponential polynomial

$$
 f(x)=\sum_{t=0}^{A_2} p_t(x) 2^{tx},\qquad \deg p_t\le A_1
$$

has at most $w-1$ distinct real zeros. For a proof, divide by the exponential of the lowest present frequency, differentiate $A_1+1$ times and apply Rolle's theorem. This kills the lowest term. Each other nonzero polynomial stays nonzero because $p\mapsto p'+c p$ preserves its degree when $c\ne0$. Induction on the number of frequencies ends with the ordinary polynomial bound. This proves the assertion even for nonconsecutive positions.

Taking $J=w$, every degree and coefficient **bit length** bounded by $2^{o(j)}$ meets (2) eventually. This is a height-restricted assertion for integers. For example the unrestricted relation $X-I=0$ is perfectly possible.

## Eliminating a free scalar

Suppose the external residues of $I,E$ are

$$
 F_1(z)/G_1(z),\qquad F_2(z)/G_2(z)
$$

for some field element $z$, with nonzero denominator values. The scalar may change at every endpoint of every demand. The four integer polynomials have degrees and coefficient bit lengths at most $2^{o(j)}$. They may be constant, dependent, or have common factors. No equation $W(z)=0$ is needed.

The following elementary elimination argument will also be useful for more than one parameter. For fixed $s\ge1$, take $s+1$ rational functions in $s$ indeterminates of total degrees at most $D_0\ge1$, with coefficient 1-norms at most $2^{h_0}$ for numerators and denominators. There is a nonzero integral polynomial in the $s+1$ outputs of separate degrees at most $m=C_s D_0^s$, where $C_s$ is a sufficiently large integer depending only on $s$. Its coefficient bit lengths are

$$
 O_s(m h_0 + \log(m+2)). \tag{3}
$$

Indeed, clear the common denominator $\prod_t G_t^m$ in all $V=(m+1)^{s+1}$ monomials. Their coefficient columns have entries bounded by $H=2^{(s+1)mh_0}$ and at most $R=((s+1)mD_0+1)^s$ rows. Choose $C_s$ so $V>2R$. Integer linear combinations with weights in $[0,K]$ yield at most $(2VKH+1)^R$ vectors. For integral $K\ge 4VH$ this is fewer than $(K+1)^V$. Use the difference of a collision at the least such $K$. The identity holds integrally after clearing denominators and hence after reduction at any prime with invertible denominators. This proof works for polynomial maps over the internal prime-power rings too.

Apply this with $s=1$. The resulting $P$ meets (2), so every exact core violates $P(I,E)=0$ over the integers. Every external pass on the specified image satisfies it modulo the test prime.

## Price of the image restriction

Use legal scales $j\to\infty,\ B\ge j^{A_0}$ for the prescribed $A_0\ge2$, $\log B=o(j)$, and a pool of $N\gg 2^B/B$ distinct $B$-bit primes. Use the complete paid raw outputs, exact branch and domain checks, and for each active $z=g^m$ with $g\ge2$ require $z\ge1,\ m\le\lfloor\log z\rfloor$ as well as the modular power test using the actual integer exponent. Handle bases zero and one separately. Assume the full-cap height count X.10 and FP's unweighted interface count as in `lanes/crossing/README.md`. Each joint DAG starts from zero and one and has three consecutive stages of at most $2G/3+O(1)$ gates, with both live sets $o(L)$ including earlier outputs. Write

$$
 c_* = 2\log 3 - 2(1+\beta) = 0.646552\ldots,\qquad
 \beta=-\log(e(1-\ln 2)), \qquad L=B/\log B.
$$

Set $D=L/\log B$ and $G=L+D\log\log B$.

Allow a menu of at most $2^{(\tau+o(1))L}$ **pairs** of rational maps at the scale. Require both endpoints to lie on their selected images. Then the fraction of distinct ordered pairs served satisfies

$$
 \boxed{\quad M_{\rm image}/N^2\le
 2^{-(c_*-\tau-o(1))L}.\quad} \tag{4}
$$

In particular a single map, or any menu with $\tau<c_*-0.6$, cannot serve the requested $2^{-0.6L}$ fraction for all sufficiently large legal scales. The same bound holds when the menu is determined separately for each *fixed joint raw output tuple*, independently of the external primes. All asymptotic bounds must be uniform. Counting maps after inspecting the primes without paying for that choice would be unsound.

To verify (4), fix the joint outputs and both maps. An inexact endpoint has a nonzero original discrepancy. An exact one has the nonzero new discrepancy. Every served prime divides the applicable discrepancy. For raw height $H=\log\max(1,\log\max(1,\max Y_{\rm raw}))$, the added discrepancy has bit length at most $2^{H+o(L)}$ by (3), fixed polynomial readout and $j=o(L)$. The screened original bound is $2^{2H+o(L)}$. Thus the two supports have product fraction at most $2^{-2B+4H+o(L)}$. Below $H=K D$, where $D=L/\log B$, multiply this by the staged count $2^{2B-c_* L+o(L)}$. Above that cutoff use X.10 with its residual height penalty $(\rho-4)KD=(K+o(1))L$, choosing $K>2\log3$. Sum over the menu. The proof counts prime pairs, even if many submissions produce the same pair.

## A test on the actual arithmetic DAG

Here the decoder can vary arbitrarily from one circuit to another. For each endpoint, consider an actual cut feeding the computation of the two fixed readouts $I,E$. Include all previously computed outputs used by these readouts among the cut inputs. Append the fixed readout polynomials only for analysis, with signed operations allowed there. Suppose the following hold on any exact endpoint in the family.

* There is at most one unrestricted incoming integer. The remaining incoming values have bit lengths $2^{o(j)}$.
* The suffix contributing to these readouts has multiplication depth at most $\delta j+O(1)$ for a fixed $\delta<1/3$. Multiplication depth counts multiplication gates along a path. The entire circuit size is $2^{o(j)}$, automatic under the legal caps.

Then such an exact endpoint is impossible eventually. Thus if both endpoints have the indicated structure, (4) holds with $\tau=0$ and **no restriction on the number of suffix programs**. This time the original inexact support bound suffices.

For the proof, replace the unrestricted input by an indeterminate. A suffix of size $v$, multiplication depth $t$, and other inputs of bit length at most $b_0$ gives polynomials of degree $\le2^t$ and log coefficient 1-norm at most $2^t(b_0+v+O(1))$, using the norm truncated below at one. Addition costs at most one extra bit and multiplication adds log norms. By (3), the relation has separate degrees at most $2^{\delta j+o(j)}$ and coefficient bit lengths at most $2^{2\delta j+o(j)}$. With $J=w$ the left side of (2) is at most $2^{3\delta j+o(j)}$, too small.

The other inputs may even be enormous if across the internal rows their residues modulo $\ell_i^{2k}$ are represented by a list of at most $2^{o(j)}$ jointly possible tuples of $2^{o(j)}$-bit signed integers. For example this permits multiples of $Q$, NQ extraction radices congruent to one modulo $Q$, and a fixed number of row idempotents. For a list of size $C$, take the first $J=C w$ positions using the uniform degree bound. At least $w$ have the same tuple. Substitute those representatives in the suffix and use the same polynomial identity modulo each of those row powers. The proof of (2) on that subset still applies.

## More free parameters when the word radix is normalized

Suppose additionally $d_w^r=O(n\log(n+2))$ on every exact endpoint being considered. This holds for the particular NQ completeness choice and is **not** guaranteed for arbitrary exact cores. Then no polynomial in $T_0,\ldots,T_{r-1},E$ with separate degrees and coefficient bit lengths $2^{o(j)}$ can vanish there, unless the polynomial is zero.

For maximum separate degree $m$ take a rectangular grid of digit values

$$
 0\le x_0<(m+1)^2,\qquad 0\le x_t\le m \quad(1\le t<r).
$$

Since $n\le d_w^r$ the digits fit eventually. The largest index $i=\sum_t d_w^t x_t$ is $O_r((m+1)^2+(m+1)d_w^{r-1})$, which even after multiplication by $m+1$ is $o(n)$. Evaluating the alleged relation at each grid point with weight $2^i$ gives an integer of magnitude below $2^{2k}$, so it vanishes by (1). Freeze all digits except the lowest. As a function of that digit the weight is a positive constant times $2^{x_0}$, so the zero bound above forces every coefficient in the lowest digit and the weight to vanish. Ordinary interpolation on the remaining product grid finishes the proof.

Use (3) with $s=r$. This excludes a rational image with up to $r$ free parameters for these $r+1$ fields, with the same menu accounting, if submitted endpoints obey the normalization as an integer condition. It also excludes a suffix of multiplication depth $o(j)$ with at most $r$ unrestricted inputs and all other inputs of bit length $2^{o(j)}$ for these readouts. FP's example has $r=128$.

These are restrictions on possible constructions. Two cuts of live size $o(L)$ can pass many more independent values, and a legal circuit can have large multiplication depth. Nothing here forces a large union of passes for such circuits.

## Exact finite checks

`core_check.c` checks the row and interpolation parts with integer arithmetic using GMP. Build and run with `cc -std=c17 -O2 core_check.c -lgmp -o core_check && ./core_check`. These are synthetic row data, without the scanner, all the NQ helpers or external coverage. The rank and arithmetic controls do not test the asymptotic counting assumptions.

The finite run used 34 eligible rows for the two-digit radix 17 example and a 277,066-bit modulus. All 10,000 rank trials passed, including repeated-row controls. The run passed under AddressSanitizer and UndefinedBehaviorSanitizer with leak checking disabled. LeakSanitizer reported that it could not run under the sandbox's tracing setup.
