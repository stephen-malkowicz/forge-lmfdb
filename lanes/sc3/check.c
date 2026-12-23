// Exact tests for the fixed-first-moment partition shadow. Linux, C11.
// The differential oracle enumerates the entire monomial tuple. Hash collisions
// are resolved against the full base-n encoding, never counted as equality.
#define _GNU_SOURCE
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "check failed at line %d: %s\n", __LINE__, #expr); \
    exit(1); } } while (0)
typedef uint64_t U;
typedef __uint128_t Wide;
enum { MAXK=8, MAXPART=22 };
static U rng = UINT64_C(0xd745688b4ccb640c);
static U mix(U a) {
    a ^= a >> 30; a *= UINT64_C(0xbf58476d1ce4e5b9);
    a ^= a >> 27; a *= UINT64_C(0x94d049bb133111eb);
    return a ^ (a >> 31);
}
static U sample(U n) {
    rng += UINT64_C(0x9e3779b97f4a7c15);
    return mix(rng) % n;
}
static U power(U b, unsigned e) {
    U z=1;
    for (unsigned i=0;i<e;i++) {
        CHECK(!b || z<=UINT64_MAX/b);
        z*=b;
    }
    return z;
}
static U gcd(U a,U b) {
    while (b) { U m=a%b; a=b; b=m; }
    return a;
}
static int prime(U n) {
    for (U d=2;d*d<=n;d++) if (n%d==0) return 0;
    return n>1;
}
static void *mapped(size_t bytes) {
    void *m=mmap(NULL,bytes,PROT_READ|PROT_WRITE,
                 MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    CHECK(m!=MAP_FAILED);
    return m;
}
typedef struct { unsigned len, part[MAXK]; } Term;
typedef struct { unsigned k, count; Term terms[MAXPART]; } Model;
static void partitions(Model *m, unsigned remain, unsigned lo, Term t) {
    if (!remain) {
        CHECK(m->count<MAXPART);
        m->terms[m->count++]=t;
        return;
    }
    CHECK(t.len<MAXK);
    for (unsigned a=lo;a<=remain;a++) {
        t.part[t.len++]=a;
        partitions(m,remain-a,a,t);
        t.len--;
    }
}
static Model make_model(unsigned k) {
    Model m={.k=k};
    CHECK(2<=k && k<=MAXK);
    partitions(&m,k,1,(Term){0});
    CHECK(m.count==((unsigned[]){0,1,2,3,5,7,11,15,22})[k]);
    return m;
}
static U term(const Term *t,const U *x,U n) {
    U v=1;
    for (unsigned j=0;j<t->len;j++) v=(U)((Wide)v*x[t->part[j]]%n);
    return v;
}
static U count(unsigned k,U n,U N) {
    if (n==1) return 1;
    Model m=make_model(k);
    U total=power(n,k-1), cap=1;
    CHECK(total<2000000 && power(n,m.count)<UINT64_MAX);
    while (cap<total*2) cap*=2;
    U *keys=mapped(cap*sizeof(U));
    uint32_t *freq=mapped(cap*sizeof(uint32_t));
    U pairs=0,x[MAXK+1]={0,N%n};
    for (U u=0;u<total;u++) {
        U val=u, key=0;
        for (unsigned i=2;i<=k;i++) { x[i]=val%n; val/=n; }
        for (unsigned i=0;i<m.count;i++) key=key*n+term(&m.terms[i],x,n);
        U slot=mix(key)&(cap-1);
        while (keys[slot] && keys[slot]!=key+1) slot=(slot+1)&(cap-1);
        keys[slot]=key+1;
        pairs+=1+2*(U)freq[slot]++;
    }
    CHECK(!munmap(freq,cap*sizeof(uint32_t)) && !munmap(keys,cap*sizeof(U)));
    return pairs;
}
static U count3free(U q) {
    size_t bytes=q*q*sizeof(uint32_t);
    uint32_t *hist=mapped(bytes);
    U pairs=0;
    for (U x=0;x<q;x++) for (U y=0;y<q;y++) {
        U s=x*y%q, o=(x*x*x+3*q-3*s)%q;
        pairs+=1+2*(U)hist[s*q+o]++;
    }
    CHECK(!munmap(hist,bytes));
    return pairs*q; // equal third moment
}
static U p_times_A3(U p,unsigned e) {
    unsigned h=(e+2)/3;
    U g=1+2*(p%3==1), sum=0;
    for (unsigned i=0;i<h;i++) sum+=power(p,2*i);
    return (p+1)*power(p,e-h)-1+g*(p-1)*sum;
}
static U count_square(U n) {
    U pairs=0;
    for (U a=0;a<n;a++) for (U b=0;b<n;b++) pairs+=(a*a%n==b*b%n);
    return pairs;
}
// Independent positive realization using the binomial-moment change of basis.
static void check_realization(unsigned k,U q,U N) {
    U target[MAXK+1]={0,N%q}, coeff[MAXK+1]={0};
    U choose[MAXK+1][MAXK+1]={{0}}, stir[MAXK+1][MAXK+1]={{0}};
    U m[MAXK+1]={0}, fact=1;
    choose[0][0]=stir[0][0]=1;
    for (unsigned i=1;i<=k;i++) {
        choose[i][0]=1;
        fact*=i;
        for (unsigned j=1;j<=i;j++) {
            choose[i][j]=choose[i-1][j-1]+choose[i-1][j];
            stir[i][j]=stir[i-1][j-1]+j*stir[i-1][j];
        }
        if (i>=2) target[i]=sample(q);
        U v=target[i], f=1;
        for (unsigned j=1;j<i;j++) {
            f*=j;
            v=(v+q-stir[i][j]*f*coeff[j]%q)%q;
        }
        U a=0;
        while (a<q && a*fact%q!=v) a++;
        CHECK(a<q);
        coeff[i]=a;
    }
    m[1]=N;
    for (unsigned i=k;i>=2;i--) {
        m[i]=coeff[i];
        for (unsigned j=i+1;j<=k;j++)
            m[i]=(m[i]+q-choose[j][i]*m[j]%q)%q;
        CHECK(m[1]>=i*m[i]);
        m[1]-=i*m[i];
    }
    for (unsigned i=1;i<=k;i++) {
        U value=0;
        for (unsigned j=1;j<=k;j++) value+=power(j,i)*m[j];
        CHECK(value%q==target[i]);
        if (i==1) CHECK(value==N);
    }
}
// Random congruent differences at high depth. Every predicted linearized
// term is checked against the actual modular polynomial at both points.
static void differential(void) {
    const U primes[]={2,3,5,7};
    for (unsigned i=0;i<20000;i++) {
        unsigned k=3+(unsigned)sample(6), r=1+(unsigned)sample(2);
        U p=primes[sample(4)];
        if (p>2) r=1;
        unsigned L=(k-2)*r;
        U q=power(p,2*L+(unsigned)sample(3)), b=power(p,L);
        U x[MAXK+1]={0}, y[MAXK+1]={0}, delta[MAXK+1]={0};
        x[1]=y[1]=power(p,r);
        for (unsigned j=2;j<=k;j++) {
            U d=power(p,r*(k-j));
            delta[j]=sample(d)*(b/d);
            x[j]=sample(q);
            y[j]=(x[j]+(q/b)*delta[j])%q;
        }
        Model m=make_model(k);
        for (unsigned z=0;z<m.count;z++) {
            Term t=m.terms[z];
            U derivative=0;
            for (unsigned j=0;j<t.len;j++) {
                U a=delta[t.part[j]];
                for (unsigned u=0;u<t.len;u++) if (j!=u) a=(U)((Wide)a*x[t.part[u]]%b);
                derivative=(derivative+a)%b;
            }
            CHECK((term(&t,y,q)+q-term(&t,x,q))%q==(q/b)*derivative);
        }
    }
}
int main(void) {
    unsigned c=0;
    for (U p=5;p<=97;p++) if (prime(p)) {
        for (unsigned e=1;power(p,e)<=3125;e++) {
            U q=power(p,e), a=p_times_A3(p,e);
            CHECK(count3free(q)*p==a*q*q*q);
            CHECK(count_square(q)*p==q*(p+e*(p-1)));
            // denominator (1-T)(1-p^2 T^3), scaled by p
            U lhs=a;
            U rhs=p_times_A3(p,e-1);
            if (e>=3) rhs+=p*p*p_times_A3(p,e-3);
            if (e>=4) lhs+=p*p*p_times_A3(p,e-4);
            if (e==1) rhs+=(1+2*(p%3==1))*(p-1);
            if (e==2) rhs+=p*p-1;
            if (e==3) lhs+=p;
            CHECK(lhs==rhs);
            c++;
        }
    }
    printf("Cubic and square counts at %u prime powers agree.\n",c);
    puts("n,ordered_pairs_at_20n,ordered_pairs_at_20n_plus_1");
    for (U q=2;q<=13;q++) if (prime(q) || q==4 || q==9) {
        U x=count(6,q,20*q), y=count(6,q,20*q+1);
        CHECK(x==count3free(q)*count_square(q)*q*q);
        CHECK(y==power(q,5));
        if (prime(q) && q>3) CHECK(x==power(q,4)*p_times_A3(q,1)*(2*q-1));
        printf("%"PRIu64",%"PRIu64",%"PRIu64"\n",q,x,y);
    }
    for (unsigned i=0;i<400;i++) {
        unsigned k=2+(unsigned)sample(7);
        U n=2+sample(k<=4?18:k<=6?5:3), N=1+sample(200);
        U d=1;
        for (unsigned j=0;j<2*(k-2);j++) d=gcd(n,d*N);
        U c1=count(k,n,N), c2=count(k,d,N);
        CHECK((Wide)c1*power(d,k-1)==(Wide)c2*power(n,k-1));
        if (k==4 && n%2) {
            U g=gcd(n,N), phi_sum=0;
            for (U t=0;t<n;t++) if (N*N*t%n==0) phi_sum+=gcd(t,n);
            CHECK(c1==n*n*g*phi_sum);
        }
    }
    for (U q=16;q<=64;q*=2) CHECK(count(4,q,2)==count(4,16,2)*power(q/16,3));
    for (unsigned i=0;i<5000;i++) {
        unsigned k=2+(unsigned)sample(7);
        U q=2+sample(199);
        while (gcd(q,40320)!=1) q++;
        check_realization(k,q,(k*(k+1)/2-1)*q+sample(2));
    }
    differential();
    puts("400 random gcd reductions, 3 deep classes, 5000 positive realizations and 20000 derivative trials passed.");
}
