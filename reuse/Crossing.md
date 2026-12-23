# Paid reuse across two narrow cuts

**Conditional result.** On the slotted, screened positive expansion specified in [Native.md](Native.md), the leading factor counting large coordinates can be removed. At the actual cap of three stages of $\lfloor 2G/3\rfloor$ gates I obtain a distinct ordered-pair fraction at least

$$
2^{-(c_*+o(1))L},\qquad
c_*=2(\log_2(3/2)-\beta)=0.6465525722\ldots,\quad
\beta=-\log_2(e(1-\ln2)).
$$

The records produced here have false integer equations at both endpoints. Under the matching interface count this is optimal at exponential order for such records of the stated heights. The requested $2^{-0.6L}$ at this cap remains open. At that density the construction gives a total price of $2G+(0.0465525722\ldots+o(1))D$, split equally up to rounding. This is a price for these modular records, not a lower bound on the price of a true record.

## Model and dependencies

Use [the crossing convention](../lanes/crossing/README.md) and [the slotted implementation](../fast/Submission.md). Logs are binary. Take integer $j\to\infty$, $B=\lceil j^{A_0+3}\rceil$ with the prescribed fixed $A_0\ge2$, $\lambda=\log B,\ \mu=\log\lambda,\ L=B/\lambda,\ D=L/\lambda,\ G=L+\mu D$. Then $\log B=o(j)$ and $j^2=o(D)$. There are $N\gg2^B/B$ distinct $B$-bit primes in the pool. Each pair can choose a different straight-line program from zero and one using ordinary additions and multiplications. Both output lists count. Only the two designated live sets need to be narrow. Choices in program design are nonuniform. No planning integer is an extra input.

The lower bound uses the FP/NQ positive macros and stationary computation as specified in Native, and the adaptive mixed-radix construction in *Variance at Prime Arity* (PA), pp. 15–18. These are manuscript dependencies. No serialized diagonal checker has been recovered here. If the checker has extra literal integer tests on the signed readings, or if its power slots differ, the modular lifting step needs a fresh proof. Fix this choice before assigning the scanner's own code. The height and interface counts enter only the converse.

## One seed per endpoint

Use the interior, masks and terminal calculation of Native with internal $M$ fixed before seeing the external primes. Write $C_0=2M$. For each served prime $p$ fix one slope $t_p$ and one representative $0\le\alpha_p<p$ with

$$
1+(1+t_p^2)C_0^2\alpha_p^2\equiv0\pmod p .
$$

This is the one-prime version of the joint substitution there. Ignore prime divisors of $C_0$. There are at most $2^{O_F(j)}$ of them. On the full dyadic pool $t=0$ suffices on primes $1\bmod4$. For an arbitrary positive-density subpool, take the first $k$ values of $t_1=2,\ t_{i+1}=t_i(1+t_i^2)$. The odd numbers $1+t_i^2$ are pairwise coprime and strictly between successive squares. For each fixed residue class modulo four, the signs of the $k$ quadratic characters of $-(1+t_i^2)$ can be prescribed independently on reduced residues modulo $4\prod(1+t_i^2)$. This follows by quadratic reciprocity and the Chinese remainder theorem, varying an odd prime factor of odd multiplicity in each disjoint block. Exactly a fraction $2^{-k}$ of reduced residues misses all slopes. The prime number theorem for fixed progressions gives that fraction plus $o(1)$ among all dyadic primes. Fix $k$ large enough relative to the pool density. Thus $m\ge\eta N$ primes are served for a fixed $\eta>0$. Slopes can differ between endpoints and their gate costs are bounded constants.

Given the two seeds, the joint circuit builds the shared geometry, powers and selected sums once. It constructs each inverse substitute, congruence reductions and natural slack components as in Native, separately for the two endpoints where needed. All extra gates together cost $O_F(j^2+\log B)=o(D)$. Literal exponents are retained and quaternion norms implement the actual slotted powers. The nonzero integer defect $S^2-S-qQ$ persists for **every** integer reading $q$ since $0<S^2-S<Q$. Its value can depend on the seed. All signed and raw bit lengths are $2^{O_F(j)}$, including the chosen mixed-radix construction below. The number of fixed coordinates enters the lower-order cost only.

## Prefix accounting and a vector construction

Pad each seed to $B$ bits. For an integer $h$ let $m_w$ count served prime labels whose seed starts with the $h$-bit string $w$. Keep pairs from **all** equal-prefix classes. Each ordered label pair has exactly one such class, even when two labels use the identical seed. Consequently

$$
M_h=\sum_w m_w^2\ge m^2 2^{-h}\ge\eta^2 N^2 2^{-h}.
$$

Only $m$ diagonal pairs are involved. For each retained pair the instructions need to build one prefix and two suffixes, a total of $2B-h$ bits. The prefix is paid once. In contrast with an auxiliary source, it is built afresh inside each pair's price. Cut this three-field bit string into three consecutive pieces of lengths $(2B-h)/3+O(1)$. Within a piece keep the fragments as **separate outputs**, including when one of the original fields straddles a boundary.

Here is the specific PA extension needed. For a bounded number of natural numbers with total padded length $n$, the same plan has gate bound

$$
 \frac n\ell+(\log\ell-\beta+o(1))\frac n{\ell^2},\qquad\ell=\log n .
$$

This requires more than an upper bound for a single integer. In PA take fixed positive slack $\epsilon$ in place of the little-oh term, choosing the fixed plan parameter sufficiently large. Use the following properties of its construction. The full plan on **every** adaptive run has log radix product at least $n+\delta n/\ell$ for some $\delta>0$. Every partial run extends, each step can meet the current residue, each log radix is $O(\ell^3)$, and the nonnegative digits have at most $n^{0.01+o(1)}$ bits. Tables, auxiliary arithmetic and Horner evaluations cost $o(n/\ell^2)$ outside the main cells.

Keep the table and cell evolution running across all fields. Build fields of true length $b\le2\lceil n^{0.04}\rceil$ directly. For each longer field reset the *planning* quotient to its value, stopping when that field's own cumulative log radix product first reaches $b-\lceil n^{0.04}\rceil$. Overshoot is $O(\ell^3)$ per field. Total demand is at most $n+O(\ell^3)$, so extension rules out exhaustion. With running product $P_i$ the difference between input divided by $P_i$ and the planning quotient is nonnegative and at most the largest digit, by summing the reciprocal radix products. Up to the stop the former is at least $2^{\lceil n^{0.04}\rceil-1-O(\ell^3)}$. Hence all required quotients stay positive. Build the boundedly many final quotients of $O(n^{0.04})$ bits directly and run separate reverse Horner evaluations. This adds $o(n/\ell^2)$ gates. Leading zeros only affect the later shift sizes. Let slack tend to zero by taking successive thresholds. No bit extraction, quotient or remainder gate is executed.

Keep completed fragments alive through the designated cuts. At the last stage use ordinary binary powering and Horner concatenation, $O(\log B)$ gates, to reconstruct both endpoints from the fragments. Fan out the shared prefix. At most a constant number of labels cross each cut including any earlier outputs. There is no assertion on width inside a stage.

## Pricing

Set $h=\tau L+O(1)$. For each piece $n=(2/3)B-(\tau/3)L+O(1)$ the last bound expands to

$$
\frac{2G}3+\left[\frac{2\log(3/2)-2\beta-\tau}{3}+o(1)\right]D .
$$

For every fixed $\tau>c_*$ all three integer caps hold eventually. Choose successive increasing legal indices for $\tau=c_*+1/i$, absorbing all construction errors and floors inside the slack for each $i$. This proves the displayed lower bound on an infinite legal subsequence. For the exact density target take $h=\lfloor0.6L+2\log\eta\rfloor$ eventually. The support bound is then at least $N^2 2^{-0.6L}$ with the relaxed price given above. Merely changing the base of the scalar plan to the older NQ coefficient gives a weaker price. Native gives an independent common-seed route at that older price.

## Why a better false construction alone cannot suffice

Assume FP's unweighted interface bound as used in [Core.md](../fast/Core.md), uniformly for the two allowed cut widths. For stage bound $v=(2G+aD)/3+O(1)$ the log count of complete output tuples is at most

$$
3(v\log v+\beta v)+o(L)=2B-(c_*-a)L+o(L).
$$

An inexact screened endpoint of raw bit length $2^{o(L)}$ has a nonzero discrepancy of bit length $2^{o(L)}$, counting the actual exponents using the logarithmic screen. At most that many distinct external primes divide it. Both endpoints false thus gives fraction at most $2^{-2B+o(L)}$ per tuple. Summing gives the matching upper bound $2^{-(c_*-a)L+o(L)}$ for this height regime. At $a=0$ extension to unrestricted heights also requires the full-cap X.10 penalty and summation in Core, equation (4). No height penalty is needed to exclude improving the specific family above.

Under both counts, at the target density and price, all but at most a fraction $2^{-(c_*-0.6)L+o(L)}$ **of covered pairs** require a true endpoint. One such endpoint can be duplicated as both output lists at the same gate caps and no larger cuts, using the identical test at each prime. It then serves every pair. This is the unresolved step. [Selector.md](Selector.md) isolates a necessary change in the actual terminal calculation and a way to reuse exact witnesses there. No conclusion about P versus NP follows from the finite controls or this false-pair construction.

External background for the fixed-modulus argument is the [prime number theorem for arithmetic progressions](https://www.math.purdue.edu/~sahay5/mth598.pdf#page=9). The named internal manuscripts and estimates are assumptions of this note.
