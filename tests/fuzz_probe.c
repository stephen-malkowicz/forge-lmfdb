/* Deterministic differential test of the complete JSON-producing kernel.
   Optional binary128 reference on GCC: -DPROBE_QUAD -lquadmath. */
#define _POSIX_C_SOURCE 200809L
#include "../src/internal.h"
#include <json-c/json.h>
#undef NDEBUG
#include <assert.h>
#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#ifdef PROBE_QUAD
#include <quadmath.h>
typedef __float128 Real;
#define LN logq
#else
typedef long double Real;
#define LN logl
#endif

enum { CAP = 262144, RANDOM_CASES = 6 * 63 };
static int64_t coeff[3 * CAP];
static uint64_t offset[CAP + 1];
static uint8_t rational[CAP];
static int32_t weight[CAP];
static LF view = {.coeff = coeff, .coff = offset, .rational = rational, .weight = weight};
static uint64_t seed = UINT64_C(0x381d097a6edcc515);
static long double worst;

/* Generation and accounting use the original observations. The kernel
   receives only their packed, ragged representation. */
typedef struct {
    uint64_t cell[4096], row[64], col[64], pairs, n;
    size_t nonrat, unknown, miss_p, miss_q, miss_both, miss_weight;
    int32_t lo, hi;
} Reference;

static uint64_t draw(void) {
    seed ^= seed << 13;
    seed ^= seed >> 7;
    seed ^= seed << 17;
    return seed;
}

static int64_t sample(void) {
    static const int64_t edge[] = {INT64_MIN, INT64_MIN+1, INT64_MAX,
        -INT64_C(9007199254740993), INT64_C(9007199254740993), -1, 0, 1};
    uint64_t t = draw();
    if (t & 1) return edge[(t >> 1) % 8];
    int64_t a = (int64_t)(draw() >> 1);
    return t & 2 ? -a : a;
}

/* Take the unsigned magnitude first. Never negate the missing sentinel. */
static unsigned reduce(int64_t x, unsigned m) {
    assert(x != INT64_MIN);
    uint64_t magnitude = (uint64_t)(x < 0 ? -x : x);
    unsigned r = (unsigned)(magnitude % m);
    return x < 0 && r ? m-r : r;
}

static void observe(Reference *r, unsigned m, size_t i, int64_t a, int64_t b) {
    if (rational[i] == 0) { r->nonrat++; return; }
    if (rational[i] == 2) { r->unknown++; return; }
    if (a == INT64_MIN && b == INT64_MIN) { r->miss_both++; return; }
    if (a == INT64_MIN) { r->miss_p++; return; }
    if (b == INT64_MIN) { r->miss_q++; return; }
    unsigned u = reduce(a,m), v = reduce(b,m);
    r->n++;
    r->row[u]++;
    r->col[v]++;
    r->pairs += r->cell[u*m+v]++;
    if (weight[i] == INT32_MIN) r->miss_weight++;
    else {
        if (weight[i] < r->lo) r->lo = weight[i];
        if (weight[i] > r->hi) r->hi = weight[i];
    }
}

/* Independent identity using logarithms of counts, with pairwise sums. */
static Real sum_logs(const uint64_t *bins, size_t size) {
    if (size == 1) return bins[0] ? bins[0] * LN((Real)bins[0]) : 0;
    size_t a = size / 2;
    return sum_logs(bins,a) + sum_logs(bins+a,size-a);
}

static Real entropy(const uint64_t *bins, size_t size, uint64_t n) {
    return n ? (LN((Real)n) - sum_logs(bins,size)/n) / LN((Real)2) : 0;
}

static json_object *field(json_object *obj, const char *key) {
    json_object *v;
    assert(json_object_object_get_ex(obj, key, &v));
    return v;
}

static void metric(json_object *obj, const char *key, int defined, Real value) {
    json_object *v = field(obj,key);
    if (!defined) { assert(!v); return; }
    assert(json_object_is_type(v,json_type_double) || json_object_is_type(v,json_type_int));
    double actual = json_object_get_double(v);
    assert(isfinite(actual) && actual >= 0);
    long double error = fabsl((long double)actual - (long double)value);
    if (error > worst) worst = error;
    assert(error < 5e-14L);
}

static json_object *run(unsigned p, unsigned q, unsigned m) {
    char a[16], b[16], c[16], buf[32768];
    snprintf(a,sizeof a,"%u",p);
    snprintf(b,sizeof b,"%u",q);
    snprintf(c,sizeof c,"%u",m);
    char *args[] = {a,b,c};
    rewind(stdout);
    assert(probe(&view,3,args) == 0 && fflush(stdout) == 0);
    long len = ftell(stdout);
    assert(len > 0 && len < (long)sizeof buf);
    assert(pread(STDOUT_FILENO,buf,(size_t)len,0) == len);
    buf[len] = 0;
    json_object *obj = json_tokener_parse(buf);
    assert(obj);
    return obj;
}

static void check(const Reference *r, unsigned p, unsigned q, unsigned m, int close_case) {
    json_object *obj = run(p,q,m);
#define EQ(key, expected) assert(json_object_get_int64(field(obj,key)) == (int64_t)(expected))
    EQ("p",p); EQ("q",q); EQ("modulus",m); EQ("rows",view.n); EQ("used",r->n);
    EQ("nonrational",r->nonrat); EQ("rational_unknown",r->unknown);
    EQ("missing_p_only",r->miss_p); EQ("missing_q_only",r->miss_q);
    EQ("missing_both",r->miss_both); EQ("weight_missing",r->miss_weight);
    EQ("collision_pairs",r->pairs);
    if (r->n > r->miss_weight) {
        EQ("weight_min",r->lo); EQ("weight_max",r->hi);
        assert(json_object_get_boolean(field(obj,"mixed_weights")) == (r->lo != r->hi));
    } else {
        assert(!field(obj,"weight_min") && !field(obj,"weight_max") && !field(obj,"mixed_weights"));
    }
    unsigned cells = 0;
    json_object *mat = field(obj,"counts");
    assert(json_object_array_length(mat) == m);
    for (unsigned i = 0; i < m; i++) {
        json_object *row = json_object_array_get_idx(mat,i);
        assert(json_object_array_length(row) == m);
        for (unsigned j = 0; j < m; j++) {
            json_object *entry = json_object_array_get_idx(row,j);
            assert(json_object_is_type(entry,json_type_int));
            assert(json_object_get_uint64(entry) == r->cell[i*m+j]);
            cells += r->cell[i*m+j] != 0;
        }
    }
    EQ("support_cells",cells);
#undef EQ
    Real hp = entropy(r->row,m,r->n), hq = entropy(r->col,m,r->n);
    Real hj = entropy(r->cell,m*m,r->n);
    metric(obj,"entropy_p_bits",r->n>0,hp);
    metric(obj,"entropy_q_bits",r->n>0,hq);
    metric(obj,"entropy_joint_bits",r->n>0,hj);
    metric(obj,"mutual_information_bits",r->n>0,hp+hq-hj);
    metric(obj,"collision_probability",r->n>1,
           r->n>1 ? ((Real)2*r->pairs/r->n)/(r->n-1) : 0);
    if (close_case) {
        /* For the unit determinant table, all cN - row*col are +/-1.
           Reference from sum (c/N) log1p((cN - row*col)/(row*col))/ln 2
           in binary128. An absolute tolerance alone misses cancellation. */
        long double expected = 2.4440204652312054545786194606e-21L;
        long double got = json_object_get_double(field(obj,"mutual_information_bits"));
        assert(fabsl(got / expected - 1) < 2e-14L);
    }
    json_object_put(obj);
}

static void random_case(unsigned k) {
    static const unsigned primes[] = {2,3,5,7,11,13,17};
    unsigned m = 2+k%63, p = primes[draw()%7], q;
    do q = primes[draw()%7]; while (p == q);
    if (k%29 == 0) q = 4294967291u;
    view.n = k < 2 ? k : 50+draw()%900;
    Reference r = {.lo=INT32_MAX, .hi=INT32_MIN};
    for (size_t i=0; i<view.n; i++) {
        unsigned len = k == 1 ? 17 : (unsigned)(draw()%20);
        unsigned status = (unsigned)(draw()%8);
        rational[i] = k == 1 ? 1 : (status < 2 ? 0 : status == 2 ? 2 : 1);
        weight[i] = draw()%4 == 0 ? INT32_MIN : (int32_t)(draw()%9);
        int64_t x = INT64_MIN, y = INT64_MIN;
        offset[i+1] = offset[i] + len;
        for (unsigned j=1; j<=len; j++) {
            int64_t value = j == 1 || k == 1 ? 1 : sample();
            coeff[offset[i]+j-1] = value;
            if (j == p) x = value;
            if (j == q) y = value;
        }
        observe(&r,m,i,x,y);
    }
    check(&r,p,q,m,0);
}

/* Unit determinant, exact independence, and one observation off a point mass. */
static void special_case(unsigned k) {
    unsigned m = k == 1 ? 64 : 2;
    view.n = CAP;
    Reference r = {.lo=INT32_MAX, .hi=INT32_MIN};
    for (unsigned i=0; i<CAP; i++) {
        unsigned x, y;
        if (!k) {
            x = i >= CAP/2 - 1;
            y = (i >= CAP/4 - 1 && i < CAP/2 - 1) || i >= 3*CAP/4 - 1;
        } else if (k==1) {
            x = i%64; y = (i/64)%64;
        } else x = y = (i == 0);
        rational[i]=1; weight[i]=INT32_MIN;
        offset[i+1]=offset[i]+3;
        coeff[3*i]=1; coeff[3*i+1]=x; coeff[3*i+2]=y;
        observe(&r,m,i,x,y);
    }
    check(&r,2,3,m,k==0);
}

int main(void) {
    FILE *capture = tmpfile();
    int saved = dup(STDOUT_FILENO);
    assert(capture && saved >= 0 && dup2(fileno(capture),STDOUT_FILENO) >= 0);
    for (unsigned k=0; k<RANDOM_CASES; k++) random_case(k);
    for (unsigned k=0; k<3; k++) special_case(k);
    assert(dup2(saved,STDOUT_FILENO) >= 0);
    close(saved);
    fclose(capture);
    printf("probe differential: %d deterministic random cases + 3 controls, max absolute error %.3Lg bits or probability units\n",
           RANDOM_CASES, worst);
}
