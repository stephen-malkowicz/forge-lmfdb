# Two-prime coefficient probe

Run `./forge-lf probe sample.lf 2 3 3` to ask which residue pairs
`(a₂ mod 3, a₃ mod 3)` occur on the **same** L-function rows. The JSON result
carries the image digest for joining the run to the knowledge base. Choose
distinct primes `p,q` up to 2³²−1. The optional common modulus defaults to 2
and can be any integer from 2 to 64.

## Population and normalization

The unit is one label in the mapped image. A row contributes once when
`rational` is explicitly true and both positions of `dirichlet_coefficients`
are available as exact signed integers in the packed series, indexed from
`a₁`. An absent or unrepresentable coefficient is missing. An actual zero
is a measurement. Negative residues map into 0 through `m−1`.
No normalization by powers of primes, local-factor reconstruction,
good-prime selection or weighting is performed.

The following counts partition the image.

```text
rows = used + nonrational + rational_unknown
     + missing_p_only + missing_q_only + missing_both
```

The three missing-coefficient counts apply only after the rationality filter.
Among used rows, `weight_min`, `weight_max` and `mixed_weights` describe known
motivic weights. All three are null if all weights are unavailable. Inspect
`weight_missing` separately. For homogeneous studies select a fixed family,
weight and prime conditions upstream. Page order, family mixture, ramification
and incomplete source coverage can all affect the observed distribution.

## Reading the estimates

* `counts[i][j]` counts joint observations. With `N = used`, divide by N
  to obtain the empirical probabilities. Both marginal entropies, the joint
  entropy and mutual information use this common denominator and base 2.
  They are floating-point plug-in estimates with no sample-bias correction.
  If N is zero these fields are null.
* `collision_pairs` sums `c(c−1)/2` over cell counts. The probability for
  two distinct rows drawn without replacement is this sum divided by
  `N(N−1)/2`. It is null for fewer than two rows.
* `support_cells` counts occupied cells. `rank_f2` and `rank_f3` are exact
  ranks of the binary matrix `B[i,j] = 1[counts[i][j] > 0]` computed
  separately over the two fields, independent of the choice of modulus.
  For a fresh uniform vector V over the chosen field of size r, the linear
  probe BV has entropy `rank(B) × log₂ r` bits. This is a different
  experiment from drawing a row. For instance, the test matrix with every
  off-diagonal cell occupied in dimension three has ranks 2 and 3. Repeating
  one observation changes the empirical entropy while preserving those ranks.

The comparison follows the distinction in DB64 §04. These are finite
descriptive controls. They establish neither optimum cover ranks nor
a transfer from L-functions to any computational lower bound.

The kernel scans the mapped ragged series once, uses up to 32 KiB of
anonymous mapped count storage and eliminates support rows in packed
64-bit words. The row limit of 2³²−1 keeps pair counts within 64 bits.
Run `sh tests/probe.sh` from the repository root after building.
