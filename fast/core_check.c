/* Exact arithmetic controls for Core.md, not a complete NQ certificate.
 * cc -std=c17 -O2 core_check.c -lgmp -o core_check && ./core_check
 */
#include <gmp.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { RADIX = 17, ORDER = 65, ROWS = 34, PRECISION = 648, MAXDIM = 25 };
enum { IWORD, EWORD, T0, T1, FIELDS };

static void check(int valid, const char *what)
{
    if (!valid) {
        fprintf(stderr, "core_check failed at %s\n", what);
        exit(EXIT_FAILURE);
    }
}

static uint32_t random_u32(void)
{
    static uint32_t seed = UINT32_C(0x2dc67319);
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return seed;
}

static int prime(unsigned p)
{
    for (unsigned d = 2; d <= p / d; ++d)
        if (p % d == 0) return 0;
    return p >= 2;
}

/* Distinct eligible labels. Choose r=2, a=9, d=17, m=5*13.
 * H=ceil(17^2/65)=5, k=(2*9)^2. All row moduli are coprime.
 */
static size_t row_controls(void)
{
    mpz_t row[ROWS], word[FIELDS], product, modulus, part, inverse;
    mpz_t local[FIELDS], expected, checkval, work;
    mpz_inits(product, modulus, part, inverse, expected, checkval, work, NULL);
    for (int t = 0; t < FIELDS; ++t) mpz_inits(word[t], local[t], NULL);
    mpz_set_ui(product, 1);
    unsigned n = 0;
    for (unsigned h = 1; h < RADIX * RADIX && n < ROWS; ++h) {
        unsigned p = 1 + ORDER * h;
        if (h % ORDER <= 10 || !prime(p)) continue;
        mpz_init(row[n]);
        mpz_ui_pow_ui(row[n], p, PRECISION);
        mpz_mul_ui(product, product, p);
        ++n;
    }
    check(n == ROWS, "eligible prime count");
    mpz_ui_pow_ui(expected, ORDER, 3 * ROWS);
    check(mpz_cmp(product, expected) < 0, "row guard");
    mpz_pow_ui(modulus, product, PRECISION);
    size_t bits = mpz_sizeinbase(modulus, 2);
    for (unsigned i = 0; i < ROWS; ++i) {
        mpz_divexact(part, modulus, row[i]);
        check(mpz_invert(inverse, part, row[i]) != 0, "CRT inverse");
        mpz_mul(part, part, inverse);
        mpz_addmul_ui(word[IWORD], part, i);
        mpz_mul_2exp(work, part, i);
        mpz_add(word[EWORD], word[EWORD], work);
        mpz_addmul_ui(word[T0], part, i % RADIX);
        mpz_addmul_ui(word[T1], part, i / RADIX);
    }
    for (int t = 0; t < FIELDS; ++t) mpz_mod(word[t], word[t], modulus);
    mpz_mul_ui(work, word[T1], RADIX);
    mpz_add(work, work, word[T0]);
    check(mpz_congruent_p(work, word[IWORD], modulus), "position assembly");
    for (unsigned i = 0; i < ROWS; ++i) {
        for (int t = 0; t < FIELDS; ++t) mpz_mod(local[t], word[t], row[i]);
        check(mpz_cmp_ui(local[IWORD], i) == 0, "position residue");
        check(mpz_cmp_ui(local[T0], i % RADIX) == 0, "low digit residue");
        check(mpz_cmp_ui(local[T1], i / RADIX) == 0, "high digit residue");
        mpz_ui_pow_ui(expected, 2, i);
        check(mpz_cmp(local[EWORD], expected) == 0, "weight residue");
        /* A lifted expression can exceed Q without changing the rows. */
        mpz_add(checkval, word[EWORD], modulus);
        check(mpz_congruent_p(checkval, expected, row[i]), "unreduced weight");
        mpz_add_ui(checkval, checkval, 1);
        check(!mpz_congruent_p(checkval, expected, row[i]), "altered weight");
    }
    /* Z -> (Z^2,Z^3) satisfies E^2-I^3=0. At i=1 the forced row gives 3. */
    mpz_powm_ui(work, word[EWORD], 2, row[1]);
    mpz_powm_ui(checkval, word[IWORD], 3, row[1]);
    mpz_sub(work, work, checkval);
    check(mpz_cmp_ui(work, 3) == 0, "free scalar discrepancy");
    for (int t = 0; t < FIELDS; ++t) mpz_clears(word[t], local[t], NULL);
    for (int i = 0; i < ROWS; ++i) mpz_clear(row[i]);
    mpz_clears(product, modulus, part, inverse, expected, checkval, work, NULL);
    return bits;
}

/* Bareiss integer elimination with pivoting. */
static int full_rank(mpz_t a[MAXDIM][MAXDIM], unsigned n)
{
    mpz_t pivot;
    mpz_init_set_ui(pivot, 1);
    int result = 1;
    for (unsigned i = 0; i < n; ++i) {
        unsigned p = i;
        while (p < n && mpz_sgn(a[p][i]) == 0) ++p;
        if (p == n) {
            result = 0;
            break;
        }
        if (p != i)
            for (unsigned c = i; c < n; ++c) mpz_swap(a[p][c], a[i][c]);
        for (unsigned r = i + 1; r < n; ++r) {
            for (unsigned c = i + 1; c < n; ++c) {
                mpz_mul(a[r][c], a[r][c], a[i][i]);
                mpz_submul(a[r][c], a[r][i], a[i][c]);
                check(mpz_divisible_p(a[r][c], pivot), "exact Bareiss division");
                mpz_divexact(a[r][c], a[r][c], pivot);
            }
        }
        mpz_set(pivot, a[i][i]);
    }
    mpz_clear(pivot);
    return result;
}

/* Columns X^a Y^b for Y=2^X, or T0^a T1^c Y^b on the digit grid. */
static void rank_fuzz(unsigned rounds)
{
    mpz_t a[MAXDIM][MAXDIM], factor;
    mpz_init(factor);
    for (unsigned i = 0; i < MAXDIM; ++i)
        for (unsigned c = 0; c < MAXDIM; ++c) mpz_init(a[i][c]);
    for (unsigned run = 0; run < rounds; ++run) {
        unsigned digit = run % 5 == 0;
        unsigned xterms = digit ? 2 : 1 + random_u32() % 5;
        unsigned yterms = digit ? 2 : 1 + random_u32() % 5;
        unsigned highterms = digit ? 2 : 1;
        unsigned n = xterms * yterms * highterms;
        check(n <= MAXDIM, "matrix dimension");
        unsigned perm[ROWS];
        for (unsigned i = 0; i < ROWS; ++i) perm[i] = i;
        for (unsigned i = 0; i < n; ++i) {
            unsigned selected = i + random_u32() % (ROWS - i);
            unsigned index = perm[selected];
            perm[selected] = perm[i];
            perm[i] = index;
            if (digit) index = i / 4 * RADIX + i % 4;
            unsigned col = 0;
            for (unsigned x = 0; x < xterms; ++x) {
                for (unsigned y = 0; y < yterms; ++y) {
                    for (unsigned z = 0; z < highterms; ++z) {
                        mpz_ui_pow_ui(a[i][col], digit ? index % RADIX : index, x);
                        mpz_ui_pow_ui(factor, index / RADIX, z);
                        mpz_mul(a[i][col], a[i][col], factor);
                        mpz_mul_2exp(a[i][col], a[i][col], index * y);
                        ++col;
                    }
                }
            }
        }
        unsigned repeated = (run % 7 == 0 && n >= 2);
        if (repeated)
            for (unsigned c = 0; c < n; ++c) mpz_set(a[1][c], a[0][c]);
        check(full_rank(a, n) == !repeated, "interpolation matrix rank");
    }
    for (unsigned i = 0; i < MAXDIM; ++i)
        for (unsigned c = 0; c < MAXDIM; ++c) mpz_clear(a[i][c]);
    mpz_clear(factor);
}

int main(void)
{
    size_t bits = row_controls();
    rank_fuzz(10000);
    printf("rows=%d modulus_bits=%zu interpolation_trials=10000 ok\n", ROWS, bits);
    return 0;
}
