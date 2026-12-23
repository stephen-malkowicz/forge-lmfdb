/* Cross-check width against an explicit cut scan, then exercise one
   native width power and both its square outputs. No complete history. */
#include "stage.h"
#include <gmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#undef NDEBUG
#include <assert.h>

static uint32_t seed=906041;
static uint32_t next(void) {
    seed^=seed<<13; seed^=seed>>17; seed^=seed<<5;
    return seed;
}
static Gate g[512];
static uint32_t n;
static void compare(const uint32_t *o,uint32_t len,Width *w) {
    assert(!forge_width(g,n,o,len,w));
    uint32_t peak=0;
    for (uint32_t cut=0;cut<=n;cut++) {
        unsigned char seen[514]={0};
        for (uint32_t i=cut;i<n;i++) seen[g[i].a]=seen[g[i].b]=1;
        for (uint32_t j=0;j<len;j++) seen[o[j]]=1;
        uint32_t live=0;
        for (uint32_t i=2;i<cut+2;i++) live+=seen[i];
        if (live>peak) peak=live;
        for (int k=0;k<2;k++) if (cut==w->cut[k]) assert(w->live[k]==live);
    }
    assert(w->peak==peak);
}
static uint32_t gate(uint32_t op,uint32_t a,uint32_t b) {
    assert(n<512);
    g[n++]=(Gate){a,b,op};
    return n+1;
}
static uint32_t binary(uint32_t v) {
    if (v<2) return v;
    uint32_t h=binary(v/2);
    h=gate(PLUS,h,h);
    return v&1?gate(PLUS,h,1):h;
}
static uint32_t square(uint32_t x) {return gate(TIMES,x,x);}
static void power(unsigned e,unsigned p,unsigned q,int repair) {
    /* One NQ width test z=2^e, both endpoints. The actual exponent,
       the result and all nonzero square components are paid. */
    n=0;
    uint32_t o[12]={0}, t=binary(2), m=binary(e);
    if (repair) {
        t=1;
        uint32_t a=binary(2);
        for (unsigned i=e/2;i;i>>=1) {
            if (i&1) t=gate(TIMES,t,a);
            if (i>1) a=square(a);
        }
    } else for (unsigned i=0;i<13;i++) t=square(t); /* 2^8192 */
    for (int k=0;k<2;k++) {
        uint32_t mod=k?q:p,x=t;
        if (!repair) {
            uint32_t a=1,b=1;
            for (unsigned i=0;i<8192;i++) {
                if (i<e/2) a=(2*a)%mod;
                b=(2*b)%mod;
            }
            uint32_t correction=binary((a+mod-b)%mod);
            x=gate(PLUS,t,correction);
        }
        uint32_t *v=o+6*k;
        v[0]=m; v[1]=x; v[2]=(e&1)?x:0;
        v[5]=square(x);
        if (e&1) v[5]=gate(PLUS,v[5],v[5]);
    }
    Width w;
    compare(o,12,&w);
    mpz_t z[514];
    for (uint32_t i=0;i<n+2;i++) mpz_init(z[i]);
    mpz_set_ui(z[1],1);
    for (uint32_t i=0;i<n;i++) {
        if (g[i].op==TIMES) mpz_mul(z[i+2],z[g[i].a],z[g[i].b]);
        else mpz_add(z[i+2],z[g[i].a],z[g[i].b]);
    }
    mpz_t target;
    mpz_init_set_ui(target,1);
    mpz_mul_2exp(target,target,e);
    for (int k=0;k<2;k++) {
        uint32_t *v=o+6*k;
        assert(!mpz_cmp_ui(z[v[0]],e));
        assert(mpz_sizeinbase(z[v[5]],2)>e);
        assert(mpz_congruent_ui_p(z[v[5]],mpz_fdiv_ui(target,k?q:p),k?q:p));
        assert((mpz_cmp(z[v[5]],target)==0)==repair);
    }
    mpz_clear(target);
    for (uint32_t i=0;i<n+2;i++) mpz_clear(z[i]);
    if (e==4095) printf("{\"test\":\"width_power\",\"exact\":%d,\"gates\":%u,"
                        "\"cuts\":[%u,%u],\"live\":[%u,%u],\"peak\":%u}\n",repair,n,
                        w.cut[0],w.cut[1],w.live[0],w.live[1],w.peak);
}
int main(void) {
    for (int it=0;it<20000;it++) {
        n=next()%100;
        for (uint32_t i=0;i<n;i++) {
            uint32_t a=next()%(i+2),b=next()%(i+2);
            g[i]=(Gate){a,b,next()%2};
        }
        uint32_t o[8];
        for (size_t j=0;j<8;j++) o[j]=next()%(n+2);
        Width w;
        compare(o,8,&w);
        o[0]=n+2;
        assert(forge_width(g,n,o,8,&w)<0);
        o[0]=1;
        if (n) {
            g[n-1].b=n+1;
            assert(forge_width(g,n,o,8,&w)<0);
            g[n-1].b=0;g[n-1].op=2;
            assert(forge_width(g,n,o,8,&w)<0);
        }
    }
    for (unsigned i=0;i<1000;i++) {
        unsigned e=i==0?4095:512+next()%3500;
        for (int r=0;r<2;r++) power(e,1009,i%5?1013:1009,r);
    }
    puts("{\"dag_trials\":20000,\"power_trials\":2000}");
}
