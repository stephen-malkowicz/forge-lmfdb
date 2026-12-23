# Exact selector reuse and a lower bound on the rounding errors

Here the word sum is NQ §5. All identities in this note are integer statements. They do not require the prime-density or counting estimates of [Crossing.md](Crossing.md). They describe a single native call and make no assumption that its inputs are cheap.

## A necessary condition that rules out patching only the selectors

Write $P=M^k$, $Q=P^2$, $W=2^{2n}$, $R=2^n-1$. Assume $X_*+Y_*=PK$ and $\gcd(K,P)=1$. For the artificial terminal pair in [Native.md](Native.md) we have $K=1+P$. In a true NQ call the row sum at prime $p\mid M$ is $p^k\bmod p^{2k}$ by the homogeneous recurrence. Since $M$ is squarefree, the valuation is exactly $k$ at every such $p$. This proves the hypothesis there too. In general $K$ need not be one modulo $P$.

For $f=R,x,y$ take $G_f=E,SE,TE$ respectively. The terminal constraints give

$$
 Z_f PK\equiv G_f CP\pmod Q,\quad 0\le Z_f<P,\quad
 e_f=Pf-WZ_f\in[0,P).
$$

Reduction of the selected products modulo $Q$ has no effect on these congruences. Put $\rho=Z_R$. Cancel $P$ and use the unit $K$ to get $Z_x\equiv S\rho,\ Z_y\equiv T\rho\bmod P$. Consequently

$$
(d_1,d_2,d_3)=(e_x,e_y-e_x,e_R-e_y)
\equiv e_R(S,T-S,1-T)\pmod P.
$$

If $S^2=S,\ T^2=T,\ ST=S\bmod Q$, then modulo **each full prime power** of $P$ the triple on the right before scaling consists of a one and two zeros in some order. This follows from coprimality of consecutive integers and the ordered idempotent relation. Two of the three errors are divisible by that whole prime power. Multiplying over primes proves

$$
 P^2\mid d_1d_2d_3 .
$$

For $0<x<y<R<W$, no difference vanishes, because the three differences modulo $W$ are $P$ times $x,y-x,R-y$ respectively and $P$ is odd. Thus $\max(e_x,e_y,e_R)\ge P^{2/3}$. In Native all three $e_f=f$ and $P^{2/3}>W$ eventually. Changing selectors, their reductions, or any of their congruence quotients while retaining these terminal readings cannot work. The obstruction appears before inspecting the auxiliary conic.

**Nearly full length for the first sentinel.** In a genuine call each position occurs exactly once. The rows where the bit of $x$ vanishes contribute their entire prime powers to $e_x$. If $b_x$ is its Hamming weight, every NQ row prime is between $m$ and $m^3$, so

$$
 e_x\ \ge\ \prod_{i:x_i=0}p_i^k\ \ge\ P^{1-3 b_x/n}.
$$

Indeed $P\ge m^{kn}$ and the complementary product is at most $m^{3kb_x}$. At the first parent $x=2^{3u}\sum_{i<b}2^{6ui}$, $b_x=b$ and $n=6u(b-1)+3u+1$. Thus $\log e_x\ge(1-O(1/u))\log P$. The same support bound applies to each nonempty difference class with its own size. Large bit length alone gives no gate lower bound.

## Three selector quotients from one

Assume the common terminal data are paid, including $K$ if used, and work with signed representatives for polynomial expressions. Pay for a row code $0\le u<P$ and the exact signed quotient

$$
 d=u(u-1)(2u-1)/P .
$$

Here $u$ is local notation independent of the time parameter above. The three factors are pairwise coprime. Modulo each prime power of odd $P$, choose $u=0,1/2,1$ for the ordered bit pairs $(1,1),(0,1),(0,0)$ respectively. The inverse of two only describes the local choice. CRT supplies such a code for an honest instance. Conversely integrality of $d$ forces those alternatives.

Set $s=(u-1)(2u-1)$ and $t=1-u(2u-1)$. The following are the three quotients of $s^2-s,t^2-t,st-s$ by $P$, as direct factorization verifies,

$$
 q_s=(2u-3)d,\quad q_t=(2u+1)d,\quad q_c=-(2u-1)d .
$$

Use $F(z)=z^2(3-2z)=z-(2z-1)(z^2-z)$, $S=F(s),\ T=F(t)$. Since $1-F(z)=(1-z)^2(1+2z)$ the three full quotients now cost only a bounded number of additions and multiplications,

$$
\begin{aligned}
 (S^2-S)/Q &=-q_s^2(3-2s)(1+2s),\\
 (T^2-T)/Q &=-q_t^2(3-2t)(1+2t),\\
 (ST-S)/Q &=-q_c^2(3-2s)(1+2t).
\end{aligned}
$$

The lifted selectors agree with the true row selectors modulo $Q$, since the factors vanishing on each local zero or one have been squared.

## Two selected products and terminal quotients

Use the existing $E$ line's full congruence quotient $H_R=(K\rho-EC)/P$. Pay for two Euclidean quotients $b_1,b_2$ defining

$$
 a=u\rho-P b_1,\quad b=u a-P b_2,\qquad 0\le a,b<P.
$$

With $B'=u b_1+b_2$, we have $u^2\rho=b+P B'$. Compute

$$
\begin{aligned}
 Z_x&=2b-3a+\rho-c_xP,& h_x&=-2B'+3b_1-c_x,\\
 Z_y&=a-2b+\rho-c_yP,& h_y&=2B'-b_1-c_y .
\end{aligned}
$$

The two small integers $c_x,c_y$ are chosen in $[-3,2]$ to give canonical representatives. Thus $Z_x-s\rho=P h_x$ and $Z_y-t\rho=P h_y$. These $Z$ are forced by the congruences and the unit $K$, so any true underlying sum keeps its genuine ceiling. The full terminal quotient for $x$ is

$$
\frac{Z_x(X_*+Y_*)-SECP}{Q}
=K\big(h_x+(2s-1)q_s\rho\big)+S H_R.
$$

Replace $(x,s,S,q_s)$ by $(y,t,T,q_t)$ for the other line. This follows by adding and subtracting $KS\rho$ after canceling $P$. If a paid product reduction uses $SE-Qv$, add $vCP$ to the displayed quotient. If a selector is replaced by $S-Qw$, add $wECP$ for that change. The selector and product quotient corrections propagate by expanding the same polynomial identities.

**Scope.** Given $u,d,b_1,b_2$ and the stated common data, all five displayed full congruence quotients, the selected products and the two canonical $Z$ readings use $O(1)$ extra gates for signed differences. Computing with differences uses two natural wires per value. These identities do not deliver free CRT synthesis, division, reduced representatives of $S,T,SE,TE$, four-square decompositions or bounds on the cost of $K$. If normalized wires are required, their quotient witnesses must still be charged. The unresolved construction is a simultaneous cheap realization of these data, the genuine rows, and the rest of one accepting history under the two cut limits. The exact reuse here cannot by itself improve the all-false exponent.

[selector_check.c](selector_check.c) recomputes the identities with GMP. It varies the unit $K$ and checks canonical residues, ordered idempotents, product divisibility and the reduction corrections against direct arithmetic. This checks algebra on finite data, without assuming the existence of short circuits for the paid inputs.
