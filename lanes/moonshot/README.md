# Lane 7 · Can zeros recover the two local root tests?

**Finding.** On the three fixed LMFDB rows, a Gaussian explicit formula recovers the quartic phase at 17 of 17 unramified primes through 61. The relevant quadratic condition depends only on the even part of the spectrum. The resulting unrestricted two-prime support is an outer product. It carries no evidence of a gate saving.

## Replay

Run `sh check.sh` here, or pass the sample directory as the first argument. The only inputs are the existing SHA-256-pinned zeta and conductor-five pages. GCC with at least 64 mantissa bits in long double, libm, jq and sha256sum suffice. The script projects the pages to a temporary text stream, preserving the original ordinate strings and Gaussian units. The C reader maps the bounded file. The standard Forge integer coefficient column cannot express ±i. The script compares the native and ASan/UBSan runs byte for byte, with leak detection off for sandbox compatibility.

The reader tests 1,024 cases each of random NUL insertion, truncation and one-bit mutation. The inverse undergoes 1,024 synthetic complex round trips. No network or random fitting step is needed.

## The experiment

Use the convention $G_w(u)=\exp(-u^2/(2w^2))$. At every prime power $m\le100$ use the test $h_m(t)=G_1(wt)\exp(it\log m)$. For a primitive character of conductor $q$ and parity $a$, form

$$
y_m=w\sqrt{2\pi}\left[
\mathbf1_{q=1}\sum_{\pm} h_m(\pm i/2)
+\frac1{2\pi}\int_{\mathbb R} h_m(t)
\left(\log(q/\pi)+\Re\psi((1/2+a+it)/2)\right)dt
-\sum_\gamma h_m(\gamma)\right].
$$

Here $\psi$ is the logarithmic derivative of the gamma function. The exact formula uses $\gamma=(\rho-1/2)/i$ for all nontrivial zeros. In the numerical replay we use the listed real ordinates only. For zeta reflect the 30 positive ordinates, with $w=0.09$. For character 5.2 use its 130 positives and the negatives of the 129 positives of its conjugate 5.3, with $w=0.04$. Reflecting 5.2 into itself would discard the odd part. All three central orders are zero.

With $b_n=\Lambda(n)\chi(n)/\sqrt n$, Fourier transformation of the Gaussian in the Guinand–Weil formula gives

$$
y_m=\sum_{n\ge2}\left[b_n G_w(\log(m/n))+\overline{b_n}G_w(\log(mn))\right].
$$

For the spectral prediction we keep the 35 prime powers through 100 as unknowns. The matrix for real parts uses the sum of the two kernels and that for imaginary parts uses their difference. Both are positive definite by Gaussian positive definiteness applied at the distinct centers $\pm\log n$ and restriction to even and odd vectors. Solve both systems, then divide by $\Lambda(p)/\sqrt p$ and round to the nearest fourth root of unity. The archived coefficients enter the checks only. The evaluation set is the 17 primes up through 61 excluding 5, so that all four DB65 six-bit primes are covered. Inputs above the evaluation limit help account for spectral leakage.

## What the phases determine

For odd primes $p\ne5$ admitting a root of $X^2+1$, quadratic reciprocity makes a root of $Y^2+5$ equivalent to $\chi_{5.2}(p)^2=1$. Among 13, 17, 29, 37, 41, 53, 61 this selects **29, 41 and 61**. For the seven-prime pool let $b(p)$ be this indicator. Requiring both congruences modulo $pq$ with unrestricted integer variables gives the rank-one matrix $b(p)b(q)$. CRT handles distinct primes and simple-root lifting handles squares. Direct enumeration checked every entry, with 9 passes out of 49. This counts only the two displayed congruences. No prescribed progression of the denominator, complete record or circuit cap was imposed.

The ablation is exact. For a fourth root of unity $u$, $u^2=2(\Re u)^2-1$. Thus one can decide the sign by testing $|\Re u|>1/2$ on a sufficiently close estimate. Changing which branch supplies each absolute ordinate leaves the real system unchanged. All 256 branch shuffles kept all 17 quadratic decisions when using this even-only decoder. Full phase accuracy averaged 11.762 of 17, with two perfect shuffles. Squaring the rounded complex estimate averaged 16.641 of 17. These controls are synthetic spectra, with no asserted distribution of actual L-functions.

| Height cap | Magnitude offset | Correct phases of 17 | Even-only signs of 17 | Joint local tests of 7 |
|---:|---:|---:|---:|---:|
| 10 | 0 | 11 | 10 | 4 |
| 20 | 0 | 12 | 12 | 4 |
| 40 | 0 | 17 | 14 | 6 |
| 80 | 0 | 17 | 17 | 7 |
| 160 | 0 | 17 | 17 | 7 |
| 200 | 0 | 17 | 17 | 7 |
| 200 | 1 | 2 | 16 | 7 |

Adding one to every magnitude preserves all within-branch consecutive spacings. It severely degrades the phase inversion while passing every joint local test. A small passing support test can conceal a wrong phase model. The raw uncorrected spectral samples also round to 17 correct phases at full height, so inversion here improves amplitude accuracy without adding correct calls.

## Numerical boundaries

For $n>100$, use $|b_n|\le\log n/\sqrt n$. Each bounding summand decreases there. An upper bound for the omitted arithmetic contribution is the sum over $s=\pm1$ of

$$
\int_{100}^{\infty} (\log t)t^{-1/2}G_w(\log t-s\log m)dt.
$$

Completing the square evaluates this by the complementary error function. The program propagates this bound through the absolute inverse, using the larger of the real and imaginary entry magnitudes for each input. At the scored conductor-five primes the maximum propagated bound was 0.001573, with an additional input-error amplifier at most 17.65. Observed maximum complex error was 0.000368. The direct spectral versus truncated arithmetic residual at centers through 61 was below 3.3e-15. The zeta residual through 31 was below 8e-19. The grid comparison used steps 1/16 and 1/32 up to $12/w$, with maximum change below 6e-19. Demoting ordinates to binary64 changed a spectral sample by at most 3.2e-15.

These are floating-point checks. The arithmetic tail bound excludes missing or off-line zeros, quadrature errors and roundoff. The archive alone supplies no completeness certificate for the zero list. No inference about RH, random matrix universality, an infinite family, or a complexity lower bound follows. For the paid problem the useful follow-up is to stratify by these local signs, then compare joint gate coverage against matched controls within strata.

## Sources

- [Chirre et al., Guinand–Weil formula, §2.1, equation (2.1)](https://arxiv.org/pdf/2005.02393), with the two pole terms included for zeta.
- [NIST DLMF §27.9, quadratic characters](https://dlmf.nist.gov/27.9).
- LMFDB records for [zeta](https://www.lmfdb.org/L/data/1-1-1.1-r0-0-0), [5.2](https://www.lmfdb.org/L/data/1-5-5.2-r1-0-0) and [5.3](https://www.lmfdb.org/L/data/1-5-5.3-r1-0-0). The run uses the archived files in this repository.

## Adjacent-gap diagnostic

For positive ordinates in each record separately, take each consecutive pair of gaps and average the smaller gap divided by the larger. There is no pooling across characters or across zero.

| Label | Ratios | Mean | Alternating subsequence means |
|---|---:|---:|---:|
| Zeta | 28 | 0.603387 | 0.584264, 0.622509 |
| 5.2 | 128 | 0.665292 | 0.672085, 0.658499 |
| 5.3 | 127 | 0.651841 | 0.655501, 0.648123 |

For orientation, [Atas et al., Table I](https://arxiv.org/pdf/1212.5611#page=2) give the Poisson mean 0.38629 and the small-matrix GOE, GUE and GSE approximations 0.53590, 0.60266 and 0.67617 respectively. Their large-matrix estimates differ. The short, low-height lists and overlapping ratios do not support a symmetry-class assignment. Adding one to every ordinate preserves each ratio exactly while changing the phase reconstruction from 17 correct calls to 2. The code checks this invariance. The ratio alone is insufficient for the arithmetic prediction.
