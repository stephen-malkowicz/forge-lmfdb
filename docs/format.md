# Format 1 and numerical conventions

## Image lifecycle

Each input is an unmodified JSON response from the LMFDB `lfunc_lfunctions` table. Preserve its bytes. JSONL and the memory image are derived views. The command-line packer accepts multiple overlapping research queries only when labels are unique. It fails on duplicate labels, including duplicates with identical content.

1. Read one page at a time into anonymous mapped memory. Measure the arrays and strings and record a SHA-256 digest of the page.
2. Size one zero-filled anonymous output mapping. Reread each page, compare its digest, and fill the columns. This keeps at most one page's JSON objects live and avoids resizable output buffers. The tradeoff is a second JSON parse.
3. Sort temporary label pointers to check uniqueness. Compute the image trailer. Write to a new file, flush, verify on readback, and publish with a hard link that fails on any existing name. Use a filesystem supporting same-directory hard links. Interrupted publication can leave a temporary file.
4. A reader opens the regular file read-only, maps it privately, checks sizes, validates the trailer and structural invariants and computes the full image hash. It reuses the hash prefix for both digests. Keep the mapping open across probes. Close after all workers release their borrowed pointers. Never truncate or modify a live backing file.

The header contains the eight bytes `FLFMAP01` and seven little-endian 64-bit unsigned words giving rows, pages, zero count, coefficient slots, pool bytes and two reserved zeros. Every following column starts on a 64-byte boundary. [lf_layout](../src/map.c) specifies their order. The final 32 bytes contain SHA-256 of everything before them. Exported `image_sha256` covers the entire file including that trailer. File hashes provide reproducibility and corruption checks. They cannot authenticate the publisher.

| Representation | Use |
| --- | --- |
| Per-page digest, per-row page and position | Trace each row to the original response, both indices zero-based |
| Pooled UTF-8 strings | Label, Lhash, conductor, origin and root number. Offset 0 denotes an absent string |
| Separate int32 columns | Degree, weight, order of vanishing and accuracy. The minimum value marks missing data |
| Byte columns | 0 false, 1 true, 2 unknown for primitive, rational and self-dual |
| First-zero double array | Cache-friendly SIMD range scan. Missing values use NaN |
| Two sets of n+1 offsets with flat value arrays | Half-open slices for variable-length positive zeros and signed coefficient slots |

For row i, coefficient n ≥ 1 resides at `coeff[coff[i]+n-1]` when n fits the slice. Per-row access is constant time. The duplicate check costs O(R log R) comparisons for R labels. An interval count costs O(R) with constant scratch. The two-prime probe costs O(R + m²) work and O(m²) counters for m ≤ 64. Each field elimination uses up to m packed row pivots of one or two words. The display command scans labels linearly. For repeated keyed lookups use the KB record index or build a label index over the borrowed strings.

## Numeric boundaries

- Prefer the original `positive_zeros` list. Otherwise accept a contiguous prefix of `z1,z2,z3`, including `__RealLiteral__` objects with decimal `data`. Retain multiplicities. The display fields can have fewer digits. Zeros at the center are represented separately by the order of vanishing. Negative ordinates are never inferred by symmetry.
- Only positive normal finite binary64 values below DBL_MAX enter the mapped zero arrays. The reference audit re-reads the same page bytes and reconstructs decimal rationals with GMP. It compares each rounding error exactly against half the distance to the floating-point neighbor toward the decimal and checks even parity on midpoint ties. It fails on wrong rounding, reversed exact order or distinct neighboring decimals that coincide in binary64. The maximum errors in the JSON report are approximations. This checks the conversion of the supplied decimal, not the truth or certified precision of a zero.
- `count` uses the half-open interval [lower, upper) in binary64. Comparisons within one rounding step of a threshold may need the original decimal. `summary` uses long-double accumulators. Raw gaps are consecutive positive ordinates in a single row. The mean weights each observed gap equally across rows. It does not normalize the spectrum by conductor or density.
- Integral coefficient slots require base-ten integers in [−9223372036854775807, 9223372036854775806]. The two signed endpoints are excluded to distinguish saturation and missing values. Integer strings are parsed with checked conversion. Floating syntax, complex expressions, unavailable or unrepresentable slots become INT64_MIN and display as null. Actual zeros remain zeros. A nonempty list must start with 1. A strict JSON parser may reject an entire page for a bare integer beyond its tokenizer range. Use exact decimal strings in independently prepared exports and retain their distinct digests. No floating-point reconstruction of integer residues is used.
- `show` renders integral slots as decimal strings to preserve values above 2⁵³. Conductors are decimal strings in the index. Euler factors, bad primes, analytic normalization, complex coefficients and extra precision remain in the raw pages. This release has no general algebraic number or Euler-factor evaluator.
- The CLI accepts 1–100 rows per page, 32 MiB per page, up to 10,000 local pages and a 1 GiB image. Local limits describe the file format. Live captures use smaller independent limits. Split large studies into immutable cohorts and retain the sample definition when comparing runs. Do not average shard entropies or add shard ranks.

Use `./forge-lf verify IMAGE PAGE...` to verify the archived bytes. Without page arguments the command checks only the image. To recover the original zeta decimals from the included capture, run `jq -r '.data[0].positive_zeros[]' sample/zeta.json`. For unquoted large numbers always keep the original JSON file.
