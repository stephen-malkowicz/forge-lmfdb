# PRD 4 · Exact arithmetic, precision and carry certificates

**Owner role** · Numerical methods  
**Priority** · P1 after trustworthy fixture replay  
**User need** · Establish which arithmetic information a representation preserves, demonstrate the first observable failure at increased precision, and quantify the total cost of recovery.

## Feature set in order

1. **Two integral quadratic orders.** Begin with a tested descriptor for the ordered basis $(1,u)$ with $u^2=a+bu$. Store field polynomial, basis transform, denominator, order index, trace pairing, embedding convention, character and proof/source metadata. Compute products as $(xx'+ayy',xy'+yx'+byy')$. Verify trace against the multiplication matrix. Keep contiguous signed coordinate arrays, a validity bitmap and explicit overflow status. An absent value differs from an algebraic zero.
2. **Checked arithmetic.** Prove an input-size bound for each fixed-width loop or use checked operations and promote the affected block to GMP. A 128-bit product does not automatically permit an unchecked sum of products. Require exact divisibility before division. Keep high-precision fallback counts in the run receipt. Use the scalar GMP path as an independent reference.
3. **Precision spectrum.** Return the prime, exponent, basis, observation map and elementary divisor valuations. For two columns use the gcd of entries and absolute determinant, handling singular matrices separately. For small higher dimensions compare a general method against enumerated images or minors before rollout. Mellin transforms, interval-valued special functions and arbitrary extensions can wait.
4. **Carry checks.** Implement a C oracle with prefix intervals at successively finer precisions and a direct exact fallback. Keep the offline certificate, its construction work and the executable circuit price separate. Export the carry and its derivation or an explicit unresolved state.
5. **Promotion.** Keep the prototype in the experiment area until the second order reuses a public operation with identical semantics. Only then extract a library. Dispatch numerical batches by ring descriptor and data width, never by guessing from displayed decimals.

## What the two arithmetic benchmarks test

**Level 23.** The [existing pilot](../precision/README.md) uses $u^2=1-u$. Its trace observations are $T_n$ and $B_n=T_{2n}+2T_{n/2}$ with a zero second term for an odd index. Recover 500 coefficient pairs, compare the 99 reported coordinates and verify 3,050 eligible product equations. Require the exact held-out totals in E05. The current text fixtures are derived extracts and lack archived original API replies and a committed converter. Preserve them under that classification.

**Level 54.** The [54.5.b.a record](https://www.lmfdb.org/ModularForm/GL2/Q/holomorphic/data/54.5.b.a) supplies a different order with basis $(1,2\sqrt{-2})$, index two in its maximal order. Here $u^2=-8$, the pairing is $\operatorname{diag}(2,-16)$, and the 2-adic valuations are $(1,4)$. In the maximal basis they are $(1,2)$. The anchor prime 2 divides the level, so verify the appropriate bad-prime relation $B_n=T_{2n}$ directly. Never copy the good-prime correction from level 23.

For distinct primes at least five the proposed residual is

$$R_{pq}=(T_pT_q/2-T_{pq})/16=y_p y_q.$$

Compute the integer quotient before reducing modulo a power of two. There is no inverse of two in that ring. Estimate common content using training pairs alone. Freeze it before looking at the targets. Charge it in any computational comparison. Exact integer recovery with three observed corners can reuse a common scale. A statement about modular recovery additionally requires a unit pivot at the working precision or an explicit divisibility and precision argument.

**Critical distinction.** Observed prime residuals may have extra divisibility relative to the ambient coefficient order. Log field discriminant, order index, training content and basis as independent features. Confounding these produces false universal recovery thresholds.

## Tensor and base-change tests

For the uniform ambient law on a finite free module of rank d and an integral observation map with Smith valuations $v_i$, report

$$H(A X)=\log_2 p\sum_{i=1}^{d}(k-v_i)_+$$

at modulus $p^k$, using infinite valuation for missing directions. The formula follows from counting image sizes after unimodular changes of basis. Keep this output separate from empirical Shannon entropy of sampled indices, min-entropy of successful labels, support matrix rank and analytic order of vanishing.

For tensor powers, convolve the integer histogram of valuations instead of materializing a $d^r$ matrix. Keep mass at and above k in a saturated bin. Use checked multiplicities or GMP. Fit no asymptotic curve until small cases agree exactly. Compare the integer matrix over $\mathbb Z/p^k$, its literal reduction in $\mathbb F_p[t]/t^k$ and the model with diagonal $t^{v_i}$. This is a finite comparison. Transport through an actual untilt or analytic completion requires additional mathematical data.

## Certified carries

Use the existing nonnegative CRT indicators and weights. With $z_i=\lfloor 2^d e_i/Q\rfloor$ compute $L=\sum_i w_i z_i$, $U=L+\sum_i w_i$. For a nonempty mask accept only when $L\gg d=(U-1)\gg d$ or when a separately validated exact identity applies. The empty mask gives zero. Otherwise refine or fall back. For fixed integer lift changes restore the linear correction. Mask-dependent choices must be replayed and charged.

E08 must preserve the full unweighted counterexample to lower truncation and compare every weighted case to GMP. A surrogate for the complete table of floor answers can require $O(n^3)$ bits by the earlier existence argument. The exact coefficient table in [Rows.md](../optimum/Rows.md) has a description of order $n^2\log n$ under its scaling assumptions. The surrogate bound alone is **larger** and says nothing about generating the exact table. It becomes interesting only if a cheaper construction also pays for the remaining outputs or improves a measured numerical workload.

**Exit** · E05, E06 and E08 check exact counts and independent arithmetic. E07 is the next theoretical calibration. Output files identify which results have only been numerically surveyed. No float supplies a modular residue or a strict proof inequality.
