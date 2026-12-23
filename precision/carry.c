/* Normalization of optimum/Rows.md. Arithmetic experiment, no new gate types. */
#define _GNU_SOURCE
#include <gmp.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/mman.h>
#undef NDEBUG
#include <assert.h>

enum { MAX_N = 8, BITS = 52, FAIL = BITS + 1 };
_Static_assert(sizeof(unsigned long) >= 8, "requires LP64 GMP");
static int n, pos[MAX_N], plain;
static mpz_t Q,e[MAX_N],power[MAX_N],residue[MAX_N][MAX_N],acc[MAX_N+1],a,b;
static unsigned long top[MAX_N];
static int *mixed;
static int cases, placements, min_rank, max_rank, nbest, hist[MAX_N+1];
static int best[MAX_N], low_bits, high_bits, cert_bits, worst_low, worst_high;
static int min_cert, max_cert;

static int prime(unsigned p) {
    for (unsigned i=2; i*i<=p; ++i) if (p%i==0) return 0;
    return p>1;
}
static void rows(int k) {
    int j=0;
    mpz_set_ui(Q,1);
    printf("rows=%d k=%d primes",n,k);
    for (unsigned h=1; h<289 && j<n; ++h) {
        unsigned p=h*65+1;
        if (h%65<=10 || !prime(p)) continue;
        printf(" %u",p);
        mpz_ui_pow_ui(power[j],p,2*k);
        mpz_mul(Q,Q,power[j++]);
    }
    assert(j==n);
    printf(" Q_bits=%zu\n",mpz_sizeinbase(Q,2));
    for (int i=0; i<n; ++i) {
        mpz_divexact(a,Q,power[i]);
        int unit=mpz_invert(b,a,power[i]);
        assert(unit);
        mpz_mul(e[i],a,b);
        mpz_mul_2exp(a,e[i],BITS);
        mpz_fdiv_q(a,a,Q);
        top[i]=mpz_get_ui(a);
        for (int s=0; s<n; ++s) {
            mpz_mul_2exp(a,e[i],s);
            mpz_mod(residue[i][s],a,Q);
            mpz_fdiv_q(a,a,Q);
            assert(mpz_get_ui(a)==((top[i]<<s)>>BITS));
        }
    }
    mpz_set_ui(a,0);
    for (int i=0; i<n; ++i) mpz_add(a,a,e[i]);
    mpz_mod(a,a,Q);
    assert(mpz_cmp_ui(a,1)==0);
}

/* The half-open interval contains every possible completion of the prefixes.
   For certification the floor must be constant on the entire interval.
   The two one-sided tests just compare a rounded endpoint to the GMP oracle.
   For eight rows even repeated positions have total weight <= 1024. */
enum mode { DOWN, UP, CERT };
static int precision(unsigned mask,int carry,enum mode how,int d) {
    for (; d<=BITS; ++d) {
        uint64_t lo=0,hi=0;
        for (unsigned u=mask; u; u&=u-1) {
            int j=__builtin_ctz(u);
            uint64_t z=top[j]>>(BITS-d);
            lo+=z<<pos[j];
            hi+=(z+1)<<pos[j];
        }
        if (how==CERT) {
            if ((lo>>d)!=((hi-1)>>d)) continue;
            assert((int)(lo>>d)==carry);
            return d;
        }
        if ((int)((how==UP ? hi : lo)>>d)==carry) return d;
    }
    return FAIL;
}

/* One exact increment and at most one subtraction per included row after
   the singleton integer parts have been split off. Recursion depth <= 8. */
static void subsets(int i,unsigned mask,int nonlinear,int linear) {
    if (i<n) {
        mpz_set(acc[i+1],acc[i]);
        subsets(i+1,mask,nonlinear,linear);
        mpz_add(acc[i+1],acc[i],residue[i][pos[i]]);
        if (mpz_cmp(acc[i+1],Q)>=0) {
            mpz_sub(acc[i+1],acc[i+1],Q);
            ++nonlinear;
        }
        int whole=(int)((top[i]<<pos[i])>>BITS);
        subsets(i+1,mask|(1u<<i),nonlinear,linear+whole);
        return;
    }
    ++cases;
    mixed[mask]=nonlinear;
    if (!mask) return;
    int carry=nonlinear+linear;
    if (n==4 || placements%503==0) {
        mpz_set_ui(a,0);
        for (int j=0; j<n; ++j)
            if (mask&(1u<<j)) mpz_addmul_ui(a,e[j],1ul<<pos[j]);
        mpz_fdiv_qr(b,a,a,Q);
        assert((int)mpz_get_ui(b)==carry && mpz_cmp(a,acc[n])==0);
    }
    low_bits=precision(mask,carry,DOWN,low_bits);
    high_bits=precision(mask,carry,UP,high_bits);
    if (plain && mask==(1u<<n)-1) {
        assert(mpz_cmp_ui(acc[n],1)==0 && low_bits==FAIL);
    } else {
        cert_bits=precision(mask,carry,CERT,cert_bits);
        assert(cert_bits<=BITS);
    }
}
static void placement(void) {
    low_bits=high_bits=cert_bits=1;
    subsets(0,0,0,0);
    /* Boolean Moebius inversion gives the rational rank of the meet matrix. */
    int size=1<<n, rank=0, degree=0;
    for (int d=1; d<size; d<<=1)
        for (int s=0; s<size; ++s)
            if (s&d) mixed[s]-=mixed[s^d];
    for (int s=0; s<size; ++s) if (mixed[s]) {
        int terms=__builtin_popcount((unsigned)s);
        assert(terms>=2);
        ++rank;
        if (terms>degree) degree=terms;
    }
    if (!placements)
        printf("%s fixed_order rank=%d degree=%d certified=%d\n",
               plain ? "plain":"weighted",rank,degree,cert_bits);
    ++placements;
    ++hist[degree];
    if (rank<min_rank) {
        min_rank=rank;
        nbest=0;
        for (int j=0; j<n; ++j) best[j]=pos[j];
    }
    if (rank==min_rank) ++nbest;
    if (rank>max_rank) max_rank=rank;
    if (cert_bits<min_cert) min_cert=cert_bits;
    if (cert_bits>max_cert) max_cert=cert_bits;
    if (low_bits>worst_low) worst_low=low_bits;
    if (high_bits>worst_high) worst_high=high_bits;
}

static void permute(int i,int used) {
    if (i==n) { placement(); return; }
    for (int j=0; j<n; ++j) if (!(used&(1<<j))) {
        pos[i]=j;
        permute(i+1,used|(1<<j));
    }
}
static void run(int is_plain) {
    plain=is_plain;
    min_rank=1<<n;
    min_cert=FAIL;
    max_cert=max_rank=placements=worst_low=worst_high=cases=0;
    for (int j=0; j<=n; ++j) hist[j]=0;
    if (plain) {
        for (int j=0; j<n; ++j) pos[j]=0;
        placement();
    } else permute(0,0);
    printf("placements=%d cases=%d rank=%d..%d minimizers=%d first=",
           placements,cases,min_rank,max_rank,nbest);
    for (int j=0; j<n; ++j) printf("%d",best[j]);
    printf(" degrees");
    for (int j=0; j<=n; ++j) if (hist[j]) printf(" %d=%d",j,hist[j]);
    printf("\ncertified=%d..%d lower=",min_cert,max_cert);
    if (worst_low==FAIL) printf("failed_through_52");
    else printf("%d",worst_low);
    printf(" upper=%d",worst_high);
    if (plain) printf(" full_set_certified_by_identity");
    puts("");
    if (!plain) {
        assert(cases==(n==4?384:10321920));
        assert(min_rank==(n==4?1:24) && max_rank==(n==4?11:246));
        assert(max_cert==(n==4?13:29) && worst_high==(n==4?9:28));
    }
}

/* Fuzz exact dyadic intervals using small odd denominators and repeated
   positions. The oracle has an independent 64-bit numerator. */
static uint32_t seed=247931u;
static unsigned next_word(void) {
    seed^=seed<<13;
    seed^=seed>>17;
    seed^=seed<<5;
    return seed;
}
static void fuzz(void) {
    n=8;
    for (int t=0; t<20000; ++t) {
        unsigned denom=3+2*(next_word()%1000000),mask=1+next_word()%255;
        uint64_t sum=0;
        for (int j=0; j<n; ++j) {
            unsigned num=1+next_word()%(denom-1);
            pos[j]=next_word()%8;
            top[j]=(uint64_t)(((__uint128_t)num<<BITS)/denom);
            if (mask&(1u<<j)) sum+=(uint64_t)num<<pos[j];
        }
        int c=(int)(sum/denom);
        int l=precision(mask,c,DOWN,1), h=precision(mask,c,UP,1);
        int g=precision(mask,c,CERT,1);
        assert(h<=BITS);
        if (sum%denom==0) assert(l==FAIL && g==FAIL);
        else assert(g<=BITS && l<=g);
    }
    puts("dyadic_fuzz=20000 passed");
}

int main(void) {
    size_t len=sizeof(int)<<MAX_N;
    mixed=mmap(NULL,len,PROT_READ|PROT_WRITE,MAP_ANONYMOUS|MAP_PRIVATE,-1,0);
    assert(mixed!=MAP_FAILED);
    mpz_inits(Q,a,b,acc[0],NULL);
    for (int i=0; i<MAX_N; ++i) {
        mpz_inits(e[i],power[i],acc[i+1],NULL);
        for (int j=0; j<MAX_N; ++j) mpz_init(residue[i][j]);
    }
    fuzz();
    n=4; rows(36); run(0); run(1);
    n=8; rows(64); run(0); run(1);
    for (int i=0; i<MAX_N; ++i) {
        mpz_clears(e[i],power[i],acc[i+1],NULL);
        for (int j=0; j<MAX_N; ++j) mpz_clear(residue[i][j]);
    }
    mpz_clears(Q,a,b,acc[0],NULL);
    return munmap(mixed,len)!=0;
}
