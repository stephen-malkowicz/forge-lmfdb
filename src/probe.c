#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE
#endif
#include "lf.h"
#include <float.h>
#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <sys/mman.h>

enum { MAX_MODULUS = 64 };

static int parse_uint(const char *s, uint32_t *out)
{
    uint32_t n = 0;
    if (!*s) return 0;
    for (; *s; s++) {
        unsigned d = (unsigned)(*s - '0');
        if (d > 9 || n > (UINT32_MAX - d) / 10) return 0;
        n = n * 10 + d;
    }
    *out = n;
    return 1;
}

static int prime(uint32_t n)
{
    if (n < 2 || n % 2 == 0) return n == 2;
    for (uint32_t d = 3; d <= n / d; d += 2)
        if (n % d == 0) return 0;
    return 1;
}

static uint32_t residue(int64_t x, uint32_t m)
{
    if ((m & (m - 1)) == 0) return (uint32_t)x & (m - 1);
    int64_t r = x % (int64_t)m;
    return (uint32_t)(r < 0 ? r + m : r);
}

/* A ternary row has disjoint bit sets for +1 and -1. Adding two rows
   takes a constant number of word operations for all 64 coordinates. */
typedef struct { uint64_t pos, neg; } Ternary;

static Ternary add3(Ternary a, Ternary b)
{
    uint64_t za = ~(a.pos | a.neg), zb = ~(b.pos | b.neg);
    return (Ternary){
        (a.pos & zb) | (za & b.pos) | (a.neg & b.neg),
        (a.neg & zb) | (za & b.neg) | (a.pos & b.pos)
    };
}

static Ternary neg3(Ternary a) { return (Ternary){a.neg, a.pos}; }

/* Eliminate the same 0/1 support rows over each field independently.
   Every stored pivot has leading coefficient +1. */
static unsigned insert3(Ternary *basis, uint64_t bits)
{
    Ternary row = {bits, 0};
    while (row.pos | row.neg) {
        unsigned k = (unsigned)__builtin_ctzll(row.pos | row.neg);
        int positive = (int)((row.pos >> k) & 1);
        if (!basis[k].pos) {
            basis[k] = positive ? row : neg3(row);
            return 1;
        }
        row = add3(row, positive ? neg3(basis[k]) : basis[k]);
    }
    return 0;
}

static unsigned insert2(uint64_t *basis, uint64_t bits)
{
    while (bits) {
        unsigned k = (unsigned)__builtin_ctzll(bits);
        if (!basis[k]) {
            basis[k] = bits;
            return 1;
        }
        bits ^= basis[k];
    }
    return 0;
}

static long double contribution(uint64_t count, uint64_t total)
{
    if (!count || count == total) return 0;
    long double p = (long double)count / total;
    if (count > total / 2)
        return -p * log1pl(-(long double)(total - count) / total) / logl(2);
    return -p * log2l(p);
}

/* a = N * cell count, b = row count * column count. Their sums agree
   over the full grid. Subtracting a-b in each cell therefore preserves
   total divergence and makes each term nonnegative. Near independence
   form the small difference in integers and expand (1+x)ln(1+x)-x.
   Missing support cells with b > 0 must still contribute b. */
static long double divergence(uint64_t a, uint64_t b)
{
    if (a == b) return 0;
    if (!a) return b;
    long double d = a > b ? (long double)(a - b) : -(long double)(b - a);
    long double x = d / b;
    if (fabsl(x) >= 0.125L) return a * logl((long double)a / b) - d;
    long double term = x * x / 2, sum = term;
    for (unsigned k = 2; k < 64; k++) {
        term *= -x * (k - 1) / (k + 1);
        sum += term;
        if (fabsl(term) <= LDBL_EPSILON * sum) break;
    }
    return b * sum;
}

static void metric(const char *key, int defined, long double x)
{
    printf(",\"%s\":", key);
    if (defined) printf("%.17Lg", x);
    else fputs("null", stdout);
}

int probe(const LF *v, int argc, char **argv)
{
    uint32_t p, q, m = 2;
    if ((argc != 2 && argc != 3) || !parse_uint(argv[0], &p) ||
        !parse_uint(argv[1], &q) || p == q || !prime(p) || !prime(q) ||
        (argc == 3 && !parse_uint(argv[2], &m)) || m < 2 || m > MAX_MODULUS) {
        fputs("probe requires two distinct uint32 primes and an optional modulus 2..64\n", stderr);
        return 2;
    }
    /* Bounds all sum-of-squares and unordered pair counts in uint64_t. */
    if (v->n > UINT32_MAX) {
        fputs("probe is limited to UINT32_MAX rows\n", stderr);
        return 2;
    }
    size_t bytes = m * m * sizeof(uint64_t);
    uint64_t *counts = mmap(NULL, bytes, PROT_READ | PROT_WRITE,
                            MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
    if (counts == MAP_FAILED) {
        perror("probe mmap");
        return 2;
    }
    uint64_t rows[MAX_MODULUS] = {0}, cols[MAX_MODULUS] = {0};
    uint64_t nonrational = 0, unknown = 0, missing[4] = {0}, wmissing = 0;
    int32_t lo = INT32_MAX, hi = INT32_MIN;
    for (size_t i = 0; i < v->n; i++) {
        if (v->rational[i] != 1) {
            if (v->rational[i] == 0) nonrational++;
            else unknown++;
            continue;
        }
        uint64_t start = v->coff[i], len = v->coff[i + 1] - start;
        int64_t x = p <= len ? v->coeff[start + p - 1] : INT64_MIN;
        int64_t y = q <= len ? v->coeff[start + q - 1] : INT64_MIN;
        unsigned mask = (x == INT64_MIN) + 2u * (y == INT64_MIN);
        missing[mask]++;
        if (mask) continue;
        uint32_t a = residue(x, m), b = residue(y, m);
        counts[a * m + b]++;
        rows[a]++;
        cols[b]++;
        int32_t w = v->weight[i];
        if (w == INT32_MIN) wmissing++;
        else {
            if (w < lo) lo = w;
            if (w > hi) hi = w;
        }
    }

    uint64_t used = missing[0], pairs = 0;
    uint64_t binary[MAX_MODULUS] = {0};
    Ternary ternary[MAX_MODULUS] = {{0, 0}};
    unsigned cells = 0, r2 = 0, r3 = 0;
    long double hp = 0, hq = 0, hj = 0, mi = 0;
    printf("{\"image_sha256\":\"%s\",\"p\":%" PRIu32 ",\"q\":%" PRIu32 ",\"modulus\":%" PRIu32
           ",\"rows\":%zu,\"used\":%" PRIu64 ",\"nonrational\":%" PRIu64
           ",\"rational_unknown\":%" PRIu64 ",\"missing_p_only\":%" PRIu64
           ",\"missing_q_only\":%" PRIu64 ",\"missing_both\":%" PRIu64
           ",\"weight_missing\":%" PRIu64,
           v->image_sha256, p, q, m, v->n, used, nonrational, unknown,
           missing[1], missing[2], missing[3], wmissing);
    if (used > wmissing)
        printf(",\"weight_min\":%" PRId32 ",\"weight_max\":%" PRId32
               ",\"mixed_weights\":%s", lo, hi, lo == hi ? "false" : "true");
    else
        fputs(",\"weight_min\":null,\"weight_max\":null,\"mixed_weights\":null", stdout);

    fputs(",\"counts\":[", stdout);
    for (uint32_t i = 0; i < m; i++) {
        hp += contribution(rows[i], used);
        hq += contribution(cols[i], used);
        long double row_entropy = 0, row_divergence = 0;
        uint64_t bits = 0;
        fputs(i ? ",[" : "[", stdout);
        for (uint32_t j = 0; j < m; j++) {
            uint64_t c = counts[i * m + j];
            printf("%s%" PRIu64, j ? "," : "", c);
            row_divergence += divergence(c * used, rows[i] * cols[j]);
            if (!c) continue;
            bits |= UINT64_C(1) << j;
            cells++;
            pairs += c * (c - 1) / 2;
            row_entropy += contribution(c, used);
        }
        hj += row_entropy;
        mi += row_divergence;
        putchar(']');
        r2 += insert2(binary, bits);
        r3 += insert3(ternary, bits);
    }
    munmap(counts, bytes);
    printf("],\"support_cells\":%u,\"rank_f2\":%u,\"rank_f3\":%u,"
           "\"collision_pairs\":%" PRIu64, cells, r2, r3, pairs);
    metric("collision_probability", used > 1,
           used > 1 ? (long double)pairs / (used * (used - 1) / 2) : 0);
    metric("entropy_p_bits", used > 0, hp);
    metric("entropy_q_bits", used > 0, hq);
    metric("entropy_joint_bits", used > 0, hj);
    metric("mutual_information_bits", used > 0, used ? mi / ((used * used) * logl(2)) : 0);
    puts("}");
    return ferror(stdout) ? 2 : 0;
}
