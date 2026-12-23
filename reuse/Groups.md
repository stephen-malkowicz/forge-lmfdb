# Joint reconstruction of normalized word products and quotients

This alternative to [the ternary selector](Selector.md) handles canonical wires directly. It uses one common partition of the true rows. The observation is that **the same three cofactor lists pay for every cross-term**, even though the weight products and rounded values have different precision. It applies independently of the conic construction.

Use the notation $P=M^k,\ Q=P^2,\ X_*+Y_*=PK$ of Selector. For an honest inclusion $x\sqsubseteq y$, partition the row primes by bit pair in the order $(1,1),(0,1),(0,0)$. Let $a_i$ be the $k$th power of each group's prime product, with empty product one. Put $p_i=\prod_{j\ne i}a_j$, so $P=a_1a_2a_3$. The individual factors $p_i$ are built by multiplication. This is a partition by position in one actual word call, unrelated to the two external test primes.

## Inputs to the reconstruction

Take the canonical selectors $S,T$, their canonical selected products $U=SE\bmod Q,\ V=TE\bmod Q$, and canonical $Z_x,Z_y,\rho=Z_R$ in the honest call. Use $0\le E<Q$. Define three vectors by the following table. The rightmost column gives their signed readings.

| Vector | Precision $d$ | Entries in order |
|---|---:|---|
| $e$ | 2 | $S,\ T-S,\ 1-T$ |
| $v$ | 2 | $U,\ V-U,\ E-V$ |
| $z$ | 1 | $Z_x,\ Z_y-Z_x,\ \rho-Z_y$ |

Each entry is zero on every other group at its stated precision. For the last line this follows by canceling $PK$ in the sense of Selector, namely dividing by $P$ and using $K$ as a unit modulo $P$. Hence

$$
 e_i=p_i^2 b_i,\qquad v_i=p_i^2 c_i,\qquad z_i=p_i f_i.
$$

The paid data are the three group products (before or after powering), the nine signed cofactors $b_i,c_i,f_i$, and the common base data including $K,C,H_R=(K\rho-EC)/P$. The table defines what must be synthesized. It gives no permission to read a preexisting $S$ for free. In the forward circuit reconstruct the entries by multiplication, then sum the first one or two entries for each selected value. The three totals are $1,E,\rho$.

The cofactors obey $|b_i|,|c_i|<a_i^2$ and $|f_i|<a_i$ since the differences are of canonical values. In particular an empty group has zero cofactors. Total unsigned magnitude lengths across the nine numbers are bounded by $5\log P+O(1)$, with a bounded number of sign choices. The three unpowered group products use $\log M+O(1)$ bits. Exponentiation to $k$ costs $O(\log k)$ gates. The point is the **joint** size bound and the gate identities below. At native sizes even $\log P$ may be far too large to pay by binary construction.

## Cross-terms without division

Take a vector $r$ of precision $d$ with $r_i=p_i^d t_i$. Write $r_J$ for its sum over $J$, and $r_\Sigma$ for the total. For disjoint $I,J$ the quotient $e_I r_J/P^d$ is built directly as

$$
 B_d(I,J;t)=\sum_{i\in I,\ j\in J} a_\ell^d p_i^{2-d} b_i t_j ,
 \qquad \{\ell\}=\{1,2,3\}\setminus\{i,j\}.
$$

Indeed $p_i p_j=P a_\ell$ for $i\ne j$. Precompute the six ordered coefficients at each precision. Since $e_\Sigma=1$,

$$
 D_d(J;t)=B_d(J^c,J;t)-B_d(J,J^c;t)
        =\frac{r_J-e_Jr_\Sigma}{P^d}.
$$

No variable-length loop or division is meant here. Each index set lies inside a fixed set of size three. Let $J=\{1\}$ or $\{1,2\}$, and abbreviate $A=e_J,\ U_J=v_J,\ Z_J=z_J$.

* The idempotence quotient $(A^2-A)/Q$ is $-B_2(J,J^c;b)$. The inclusion quotient $(ST-S)/Q$ is $-B_2(\{1\},\{3\};b)$.
* The actual product reduction quotient $(AE-U_J)/Q$ is $-D_2(J;c)$. Call this nonnegative number $g_J$.
* The intermediate quotient $(Z_J-A\rho)/P$ is $D_1(J;f)$. Consequently the required terminal quotient with **reduced** input is

$$
\frac{Z_J(X_*+Y_*)-U_J CP}{Q}
 = K D_1(J;f)+ A H_R+ P C g_J .
$$

This supplies two normalized selectors, two normalized products, two selected representatives, three Boolean quotients, two product reductions and two terminal quotients in a bounded number of signed operations from the listed data. Negative intermediate readings can be carried as differences. If a checker needs raw natural decompositions or comparison slacks, those are further obligations. All reusable entries can be generated in the final stage given their fixed number of inputs at the cut. No internal live-width restriction is used.

## What remains to be charged

For a genuine terminal pair the weighted group representatives can also be formed from the NQ recurrence by summing the terms for precisely those positions in the group. That formula is an exponentially long sum at the scales of interest. Nothing above makes those cofactor lists cheap on the diagonal. A further theorem must generate them jointly with the base data, and with the other calls, without listing the rows. Deriving them by division from the unknown complete history would assume the missing step.

The independent control in [rows_check.c](rows_check.c) uses eligible NQ primes, the homogeneous tail recurrence, CRT position weights and all honest inclusions of widths one through four. It checks these formulas against canonical modular arithmetic and the original ceilings. It does not encode the full scanner, order certificates or polynomial slack witnesses.
