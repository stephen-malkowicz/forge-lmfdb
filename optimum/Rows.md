# A single coefficient list for a true row table

[Groups.md](../reuse/Groups.md) paid nine group cofactors and common terminal data. Here a row contributes just one large coefficient. Its cost is charged. Products, rounding data, the common terminal quotient and the seven mask quotients are then recoverable with linear additional combining work. This gives an order-optimal bound in an amortized problem with arbitrary honest masks. The size of the shared table is still the obstacle for a single accepting computation.

This is about the signed integer readings of the NQ §§4–5 terminal system. The small compiler targets the same 19 readings as [the earlier word control](../reuse/README.md), including both selected product reductions and the three terminal quotients. Natural slack witnesses are a further expense, considered separately in [Bounds.md](Bounds.md). The full power, order, digit, leaf and scanner constraints are not included in the terminal claim.

## Honest data

Use $n$ row primes $p_i$ and positions $i=0,\ldots,n-1$ in the fixed honest frame. Write

$$
 r_i=p_i^k,\quad P=\prod_i r_i,\quad Q=P^2,\quad
 L_i=\prod_{h\ne i}r_h,\quad L_{ij}=\prod_{h\ne i,j}r_h,\quad W=2^{2n}.
$$

Let $X_i+Y_i=r_i$ be the ordinary homogeneous tail for row $i$, $t_i=X_i/W$ integral, $w_i=2^i$. The true reduced recurrence gives $X_*,Y_*$ modulo $Q$. Thus $K=(X_*+Y_*)/P$ is an integer in $[0,2P)$, a unit modulo $P$ since the valuation on each row is exactly $k$. Take the canonical $C$ satisfying $WC\equiv X_*\pmod Q$.

Pay a scalar $b_i$ with $0\le b_i<r_i^2$ and $L_i^2 b_i\equiv1\pmod{r_i^2}$. The nonuniform choice is possible by coprimality. Set $e_i=L_i^2 b_i$. One may replace any $b_i$ by $b_i-r_i^2$ without changing any residue. Charge the signs as well. Always arrange $\sum e_i=1$ by subtracting $Q$ from as many indicators as the integral excess requires. In the single-inclusion control the indicators in the three bit classes are adjusted separately so their sums are exactly $S,T-S,1-T$. The adjustment counts in a nonempty class of size $m$ lie between zero and $m$ by the canonical ranges. For a shared table use a single mask-independent adjustment and the general normalization formulas below.

The total magnitude description costs at most $2\log P+O(n)$ bits. The row powers and products are built separately. No division or modular inverse gate occurs in the resulting circuit.

## Two carries instead of large terminal readings

Write $b_i=W r_i h_i+v_i$ by truncation toward zero. Build $h_i,v_i$ as signed scalars **in place of** $b_i$. As long as $r_i\ge W$, which holds here, their joint length is at most $2\log r_i+O(1)$ per row. Put $A=\sum h_i$. There are integers $\ell_K,\ell_C$ with

$$
 K=\sum L_i b_i-\ell_K P,\qquad C=\sum e_i t_i-\ell_C Q.
$$

Indeed, multiplying the first equality by $P$ gives a congruence on the prescribed $X_*+Y_*$, since $P L_i b_i=r_i e_i$. The second follows from the row values of $C$. The cost of these carries is smaller than the expense of either native reading. The circuit uses

$$
 j_K=\ell_K-WA,\quad j_C=\ell_C-A,\quad
 K=\sum L_i v_i-j_K P,\qquad C=\sum e_i t_i-(A+j_C)Q .
$$

We have $|j_K|<nW+2$ by division of the first expression for $K$ by $P$. Using $Wt_i=r_i-Y_i$ gives

$$
 j_C=\sum_i\left(\frac{v_i}{W r_i}-\frac{b_iY_i}{W r_i^2}\right)-C/Q,
\quad |j_C|<n+1+\sum_i Y_i/W .
$$

Thus writing both carries costs $O(n+\log n+k\log\max p_i)$ bits. The displayed fractions justify the design-time choices only.

## All products and their quotients

For any column $a$ write $A_0=\sum a_i e_i$, $A=A_0-\ell_a Q$ canonical. Use analogous notation $B$ and $D$ for $b$ and the componentwise product $a b$, where $b$ in this paragraph denotes an arbitrary column. Set $q_{ij}=L_{ij}^2 b_i^{\rm row} b_j^{\rm row}=e_i e_j/Q$ for $i\ne j$, using the paid indicators above. Because their total is one, direct expansion gives

$$
 \frac{AB-D}{Q}
 =\ell_{ab}-\ell_a B-\ell_b A_0
   -\sum_{i<j}(a_i-a_j)(b_i-b_j)q_{ij}. \tag{1}
$$

For a mask against itself this yields its idempotence quotient. For nested masks the pointwise product is the smaller mask, giving the inclusion quotient. For each mask against $w$ this yields the actual normalized product quotient. The magnitudes of the column carries are at most $1+\sum |a_i|$ so they require $O(n+\log n)$ bits for these columns. The finite control specializes (1) to $\ell_S=\ell_T=0$.

## All terminal quotients

For a weighted mask $u_i=w_i s_i$ let $U=\sum u_i e_i-\ell_u Q$, with $s_i=1$ for the full sum. Then

$$
 Z_u=\sum u_i L_i t_i,\qquad
 H_u=\frac{K Z_u-U C}{P}.
$$

The $Z_u$ are canonical by the NQ tail estimate. Specifically $W Z_u/P=\sum u_i(1-Y_i/r_i)$, the total error is below one, and $\sum u_i<W$. They give exactly the claimed ceilings. To compute $H_u$ cancel the diagonal terms $e_i u_i t_i$ between $K Z_u$ and $U C$. The off-diagonal terms use $L_i L_j=P L_{ij}$ and (1). The division-free result is

$$
 H_u=\sum_{i\ne j}L_{ij} b_i u_j t_j-\ell_K Z_u+
 P\left(\ell_u C+\ell_C U_0+
 \sum_{i<j}(u_i-u_j)(t_i-t_j)q_{ij}\right). \tag{2}
$$

This is the quotient of the original terminal equation after cancellation of a common $P$. It also equals $(Z_u(X_*+Y_*)-UCP)/Q$. The control computes the per-row coefficients of this linear form in $u$, shares them among the three sums and adds their respective normalization corrections. All labels are natural addition and multiplication gates. Signed outputs use two labels. Correctness refers to each prescribed integer difference, while any optimization of an already emitted graph is checked on the individual labels too.

## Linear aggregation without enumerating pairs

The four-row implementation expands the six pairs directly. For growing $n$ use summaries for disjoint blocks $I$. For each of a bounded list of columns keep the product $P_I$, and the sums

$$
 B_d(I;x)=\sum_{i\in I} x_i \prod_{h\in I-\{i\}}r_h^d,\qquad
 F_d(I;x,y)=\sum_{i\ne j\in I} x_i y_j\prod_{h\in I-\{i,j\}}r_h^d
$$

for $d=1,2$. A singleton has $B=x_i,F=0$. To join $I,J$ add their two $B$ values scaled by the opposite product to power $d$. The $F$ update is

$$
 F(I)P_J^d+F(J)P_I^d+B(I;x)B(J;y)+B(I;y)B(J;x).
$$

Each ordered pair is accounted for exactly once. The last sum in (1) before its negative sign is $F_2(b^{\rm row}a b,b^{\rm row})-F_2(b^{\rm row}a,b^{\rm row}b)$, using componentwise products and symmetric weights. Equation (2) uses this same pattern and $F_1(b^{\rm row},ut)$. Thus a fixed number of signed scalar operations per join suffices. There is no $n^2$ cross-term loop in the growing-width bound.

## Price with just two designated cuts

Assume PCB 2.3's polynomial row size, $k=(2a)^r=\Theta_F(n)$, fixed $r>2$, and $a^r\ge2n$. The row primes have $O_F(\log n)$ bits. Instead of dividing $X_i$ by $W$, start with $(p_i-1)/2$ as a paid small integer. In each tail step factor $X^a$ out of the high polynomial. If $X=2^b X'$ this gives $2^{ab}(X')^a$ times that remaining polynomial. Track both unscaled and scaled values. At the end multiply the scaled value by $2^{a^r-2n}$. Ordinary powering and Horner evaluation of the two homogeneous polynomials suffice. Even paying every binomial coefficient afresh costs $O_F(a^2)$ gates per row. The four-row check uses $r=2,a=3$ for finite verification only.

Put $T=2\log P=\Theta_F(n^2\log n)$. The decoded data outside the coefficient fields cost $O_F(n a^2+n\log n)$ gates, which is $o(T/\log^2 T)$ for fixed $r>2$. Partition the list of $b_i$ fields or their split replacements into **three whole-row blocks** of nearly equal total bit capacity. Overshoot is at most one row of $O_F(n\log n)$ bits. Each stage constructs and collapses its own block. Only the running summaries and a fixed number of small totals survive the cuts. The last stage completes the joins, normalizations and outputs.

Under the adaptive mixed-radix assumptions of [the preceding scalar construction](../reuse/Crossing.md), each stage costs at most

$$
 \frac{T}{3\log T}
 +(\log\log T+\log 3-\beta+o(1))\frac{T}{3\log^2 T}.
$$

The earlier bounded-vector proof extends here to $O(n)$ fields at this scale. For stage length $t$ the extra log-radix overshoot is $O(n\log^3 t)$, smaller than the plan slack of order $t/\log t$. Binary tails and short fields together add $O(n t^{0.04})=o(t/\log^2 t)$ gates. All other per-digit work and the stopping argument are unchanged. Without the sharp scalar estimate, a dictionary of $O(n)$ digits per stage and ordinary Horner evaluation gives $O_F(n^2)$ gates total. A special table could admit a smaller construction.

## A matching order for a batch of genuine masks

Fix the labeled table and position assignment before the masks. The highest bit of $y$ is set and leading zeros in $x$ are permitted. Take $m$ ordered honest inclusions of width $n$ on that table, where $n\log n\le m\le n^C$ for fixed $C>1$. Charge the table and all output pointers under the usual zero/one gate model. The worst-case joint straight-line size for these terminal integer readings is

$$
 \Theta_{F,C}(m n/\log n).
$$

**Upper bound.** Use the elementary $O_F(n^2)$ setup above. Break the positions into consecutive blocks of $b=\lfloor(\log_3 n)/2\rfloor$ positions, plus a possible shorter end block. Precompute the summaries for each local pattern of the three permitted bit pairs on each block. Even recomputing each block from its rows costs $O_F(n3^b)$ gates in total. A particular mask pair reads one precomputed summary per block by wiring. Join them with $O_F(n/\log n)$ more gates by the identities above. Pay the bounded number of normalization carries of $O(n+\log n)$ bits each using the shared $O(n)$ dictionary and $O(n/\log n)$ Horner gates. Output the required signed readings. At all times the dictionary, row data, block catalog, current partial values and earlier outputs need $O_F(n+n3^b+m)=o(mn/\log n)$ live labels. Row processing can stream and reuse the dictionary. Three nearly equal consecutive stages therefore work with narrow cuts. A nonuniform choice of gate addresses is built into this model. This does not assert cheap online recovery of an unknown mask.

**Lower bound with explicit constant.** The allowed bit pairs are $(0,0),(0,1),(1,1)$ with only the last two choices at the highest position. The prescribed ceilings recover both words from the selected readings and the common denominator. Hence the ordered output tuples distinguish $(2\cdot3^{n-1})^m$ possibilities.

Delete unreachable gates. Traverse the $38m$ ordered output pointers in depth-first order, numbering each gate at its first visit. A visit to a new gate records the operator and generates two child visits in order. A visit to a constant or previously numbered gate records a reference. For $g$ gates this gives $2g+38m$ tokens, of which exactly $g+38m$ are references. Two tag bits per token plus $\lceil\log(g+2)\rceil$ bits per reference suffice, even if many gates are shared between unrelated outputs. Consequently the logarithm of the number of tuples of price at most $g$ is at most

$$
 (g+38m)\log(g+2)+O(g+m).
$$

Summing over smaller sizes fits the error. For any fixed $\epsilon>0$, at price $(\log 3-\epsilon)mn/\log(mn)$ the covered fraction is at most $2^{-(\epsilon-o(1))mn}$. In particular the worst-case and typical price is at least $(\log 3-o(1))mn/\log(mn)$. This is a bound on the family. A particular tuple may be cheaper.

## The cost of varying the positions

Keep the same labeled row primes. Partition positions into fixed groups of $h$ consecutive positions with $h\mid n$. For each inclusion separately, allow a permutation of the rows assigned to each group, independently between groups. Keep only the terminal equations in this model. These permissions define a counting experiment and need not coincide with the assignments allowed by the complete scanner. In the same range of $m$, the worst-case price becomes

$$
 \Theta_{F,C}\!\left(\frac{mn\log(3h)}{\log n}\right).
$$

Indeed the full weighted reading $E$ modulo $r_i^2$ gives the assigned $2^{I_i}$ exactly because $2^n<r_i^2$. This recovers the permutations. The ceilings still recover both masks. Thus there are $((h!)^{n/h}\,2\cdot3^{n-1})^m$ distinct tuples. Applying the same traversal bound gives a worst-case lower bound of

$$
 (1-o(1))\left(\log3+\frac{\log(h!)}h\right)\frac{mn}{\log(mn)} .
$$

Taking a fixed relative discount below this expression covers only an exponentially small fraction. The estimate is uniform over the allowed $h$ by the elementary bounds on $h!$ and $m$. The $h=1$ case recovers the common position bound.

For the upper bound use one mask-independent table and the $n$ powers of two. Break the **rows** into blocks of length $b=\lfloor\log_{3h}(m/\log^2 m)\rfloor$. Each row has at most $3h$ choices of a position and two mask bits. When $b\ge1$ compute every block summary, allowing even locally inconsistent choices in the catalog. Only valid choices are used by the outputs. This costs $O_F(n(3h)^b)=O_F(nm/\log^2 m)$ gates. Each query joins $O(n/b)$ summaries, using precisely the columns in (1) and (2). Its carries cost $O(n/\log n)$ gates. When $b<1$, compute the $O_F(n)$ joins directly, since $\log(3h)$ is then of order $\log m$. In either case the setup of $O_F(n^2)$ gates fits, and the stored catalog, table and output wires are lower order in the total budget. Three nearly equal stages still have narrow designated cuts. When $h=n$ the direct argument already works for $m\ge n$, and yields $\Theta_{F,C}(mn)$.

**Boundary of the result.** Different widths and unrelated tables cannot share this catalog automatically. Replay Transport's three AND inclusions can have distinct widths. The actual fixed-history problem requires one special cheap tuple, including additional witnesses. With $n\ge2^j$ this setup estimate greatly exceeds the external legal $2G$. Neither the batch result nor the tests prove the infinite crossing.
