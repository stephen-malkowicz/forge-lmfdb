/* Differential controls for gates.c. No witness semantics are inferred. */
#define _GNU_SOURCE
#include "gates.h"
#include <gmp.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#undef NDEBUG
#include <assert.h>
enum {N=96, M=32};
static uint32_t seed=0x358f210cU;
static uint32_t rng(void) {
    seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;
}

static uint32_t eval_mod(FGView v,uint32_t mod,uint32_t out[M]) {
    uint32_t x[N+2]={0,1};
    for (uint32_t i=0;i<v.n;i++) {
        Gate t=v.g[i];
        uint64_t a=x[t.a],b=x[t.b];
        x[i+2]=(uint32_t)((t.op==TIMES?a*b:a+b)%mod);
    }
    for (size_t i=0;i<v.left+v.right;i++) out[i]=x[v.out[i]];
    return (uint32_t)(v.left+v.right);
}

static void exact(FGView v,mpz_t out[M]) {
    mpz_t w[N+2];
    for (size_t i=0;i<v.n+2;i++) mpz_init(w[i]);
    mpz_set_ui(w[1],1);
    for (size_t i=0;i<v.n;i++) {
        Gate t=v.g[i];
        if (t.op==TIMES) mpz_mul(w[i+2],w[t.a],w[t.b]);
        else mpz_add(w[i+2],w[t.a],w[t.b]);
    }
    for (size_t i=0;i<v.left+v.right;i++) mpz_set(out[i],w[v.out[i]]);
    for (size_t i=0;i<v.n+2;i++) mpz_clear(w[i]);
}

static void compare(FGView a,FGView b,uint32_t random_mod) {
    assert(a.left==b.left && a.right==b.right);
    uint32_t x[M],y[M],mods[]={2,3,16,65537,4294967291U,random_mod};
    for (size_t i=0;i<sizeof(mods)/sizeof(*mods);i++) {
        uint32_t m=eval_mod(a,mods[i],x);
        assert(eval_mod(b,mods[i],y)==m);
        assert(memcmp(x,y,m*sizeof(*x))==0);
    }
    if (a.n<=16) {
        mpz_t s[M], t[M];
        size_t m=a.left+a.right;
        for (size_t i=0;i<m;i++) {mpz_init(s[i]);mpz_init(t[i]);}
        exact(a,s);exact(b,t);
        for (size_t i=0;i<m;i++) {
            assert(!mpz_cmp(s[i],t[i]));
            mpz_clear(s[i]);mpz_clear(t[i]);
        }
    }
}

static void width(FGView v,uint32_t live[N+1],uint32_t early[N+1]) {
    for (uint32_t k=0;k<=v.n;k++) {
        unsigned char seen[N+2]={0};
        live[k]=early[k]=0;
        for (size_t i=0;i<v.left+v.right;i++) seen[v.out[i]]=1;
        for (uint32_t i=2;i<k+2;i++) early[k]+=seen[i];
        for (size_t i=k;i<v.n;i++) {
            seen[v.g[i].a]=1;
            seen[v.g[i].b]=1;
        }
        for (uint32_t i=2;i<k+2;i++) live[k]+=seen[i];
    }
}

static void walk(FGView v,uint32_t u,unsigned char *seen) {
    if (u<2 || seen[u]) return;
    seen[u]=1;
    walk(v,v.g[u-2].a,seen);
    walk(v,v.g[u-2].b,seen);
}

static uint32_t depth(FGView v,uint32_t u,uint32_t *d) {
    if (u<2) return 0;
    if (d[u]) return d[u]-1;
    Gate t=v.g[u-2];
    uint32_t a=depth(v,t.a,d),b=depth(v,t.b,d);
    d[u]=1+(a>b?a:b)+(t.op==TIMES);
    return d[u]-1;
}

static void verify(FGView v,uint32_t cap,uint32_t lim) {
    FGProfile s;
    assert(!fg_profile(v,cap,lim,&s));
    Width w;
    assert(!forge_width(v.g,v.n,v.out,v.left+v.right,&w));
    assert(w.peak==s.thirds.peak);
    unsigned char l[N+2]={0},r[N+2]={0};
    uint32_t d[N+2]={0},maxd=0;
    for (size_t i=0;i<v.left+v.right;i++) {
        walk(v,v.out[i],i<v.left?l:r);
        uint32_t z=depth(v,v.out[i],d);
        if (z>maxd) maxd=z;
    }
    uint32_t x=0,y=0,z=0,ops=0;
    for (size_t i=2;i<v.n+2;i++) {
        x+=l[i];y+=r[i];z+=l[i]&r[i];ops+=v.g[i-2].op==TIMES;
    }
    assert(x==s.left && y==s.right && z==s.shared && s.dead==v.n-x-y+z);
    assert(ops==s.times && v.n-ops==s.plus && maxd==s.depth);
    uint32_t live[N+1],early[N+1];
    width(v,live,early);
    uint32_t count=0,worst=UINT32_MAX,sum=UINT32_MAX;
    uint32_t cuts[2]={0},lo[2]={0},hi[2]={0};
    for (uint32_t a=0;a<=v.n;a++) for (uint32_t b=a;b<=v.n;b++) {
        if (a>cap || b-a>cap || v.n-b>cap) continue;
        uint32_t mx=live[a]>live[b]?live[a]:live[b];
        uint32_t su=live[a]+live[b];
        if (mx<worst || (mx==worst && su<sum)) {
            worst=mx;sum=su;cuts[0]=a;cuts[1]=b;
        }
        if (mx>lim) continue;
        if (!count || a<lo[0]) lo[0]=a;
        if (!count || b<lo[1]) lo[1]=b;
        if (!count || a>hi[0]) hi[0]=a;
        if (!count || b>hi[1]) hi[1]=b;
        count++;
    }
    assert(s.feasible==count && s.have_best==(worst!=UINT32_MAX));
    for (int k=0;k<2;k++) {
        assert(s.thirds.cut[k]==w.cut[k] && s.thirds.live[k]==w.live[k]);
        assert(s.early_thirds[k]==early[w.cut[k]]);
        if (s.have_best) {
            assert(s.cut[k]==cuts[k] && s.live[k]==live[cuts[k]] && s.early[k]==early[cuts[k]]);
        }
        if (count) assert(s.lo[k]==lo[k] && s.hi[k]==hi[k]);
    }
}

static void invalid(FGView v) {
    FGProfile r;
    FGPlan p={0};
    assert(fg_profile(v,2,2,&r)==-1 && (errno==EINVAL || errno==EOVERFLOW));
    assert(fg_optimize(v,&p)==-1 && !p._map);
    assert(fg_optimize_local(v,0,0,&p)==-1 && !p._map);
}

static void controls(void) {
    Gate g[]={{1,1,PLUS},{2,1,PLUS},{1,1,PLUS},{4,4,TIMES},{5,0,TIMES}};
    uint32_t out[]={3,5,6};
    FGView v={g,5,out,1,2};
    FGPlan p={0};
    assert(!fg_optimize(v,&p) && p.identities==1 && p.merged==1 && p.view.n==3);
    assert(fg_optimize(v,&p)==-1 && errno==EINVAL);
    fg_drop(&p);
    assert(!fg_optimize_local(v,2,4,&p) && p.view.n==4 && p.merged==0);
    fg_drop(&p);fg_drop(&p);fg_drop(NULL);
    assert(fg_optimize_local(v,5,3,&p)<0 && fg_optimize_local(v,0,6,&p)<0);
    assert(fg_profile(v,1,1,NULL)<0 && fg_optimize(v,NULL)<0);
    invalid((FGView){NULL,1,out,0,1});
    invalid((FGView){g,1,NULL,1,0});
    invalid((FGView){g,1,out,0,0});
    invalid((FGView){g,SIZE_MAX,out,1,1});
    invalid((FGView){g,1,out,SIZE_MAX,1});
    invalid((FGView){g,1,out,0,SIZE_MAX});
    for (uint32_t cap=0;cap<=6;cap++) for (uint32_t limit=0;limit<=6;limit++)
        verify(v,cap,limit);
    verify(v,UINT32_MAX,UINT32_MAX);
    /* Global CSE loses a feasible pair by holding the value 2 too long. */
    Gate chain[]={{1,1,PLUS},{2,1,PLUS},{3,1,PLUS},{4,1,PLUS},{5,1,PLUS},
                  {6,1,PLUS},{1,1,PLUS},{7,8,TIMES},{9,1,PLUS}};
    uint32_t terminal[]={7,10};
    FGView h={chain,9,terminal,1,1};
    FGProfile s;
    assert(!fg_profile(h,3,1,&s) && s.feasible==1);
    assert(!fg_optimize(h,&p) && p.view.n==8);
    assert(!fg_profile(p.view,3,1,&s) && !s.feasible);
    fg_drop(&p);
    assert(!fg_optimize_local(h,3,6,&p) && p.view.n==9);
    assert(!fg_profile(p.view,3,1,&s) && s.feasible==1);
    fg_drop(&p);
    verify((FGView){NULL,0,(uint32_t[]){0,1,1},0,3},0,0);
}
int main(void) {
    controls();
    uint32_t exacts=0;
    uint64_t count=0;
    for (uint32_t test=0;test<20000;test++) {
        Gate g[N];uint32_t out[M];
        uint32_t n=rng()%(N+1),m=rng()%M+1,left=rng()%(m+1);
        for (uint32_t i=0;i<n;i++) {
            uint32_t a=rng()%(i+2),b=rng()%(i+2);
            g[i]=(Gate){a,b,rng()&1};
            if (i && rng()%3==0) {
                Gate t=g[rng()%i];
                g[i]=(Gate){t.b,t.a,t.op};
            }
        }
        for (uint32_t i=0;i<m;i++) out[i]=rng()%(n+2);
        FGView v={g,n,out,left,m-left};
        uint32_t cap=test%9?rng()%(n+2):(n+2)/3,lim=rng()%(m+2);
        verify(v,cap,lim);
        if (n<=16) exacts++;
        uint32_t x=rng()%(n+1),y=x+rng()%(n+1-x);
        uint32_t w[N+1],e[N+1];
        width(v,w,e);
        for (unsigned local=0;local<2;local++) {
            FGPlan p={0};
            assert(!(local?fg_optimize_local(v,x,y,&p):fg_optimize(v,&p)));
            assert(p.merged+p.identities+p.pruned+p.view.n==n);
            count+=p.view.n;
            verify(p.view,cap,lim);
            compare(v,p.view,rng()|2);
            FGProfile all;
            assert(fg_profile(p.view,cap,lim,&all)==0 && all.dead==0);
            if (local) {
                assert(p.cut[0]<=x && p.cut[0]<=p.cut[1] && p.cut[1]-p.cut[0]<=y-x);
                assert(p.cut[1]<=p.view.n && p.view.n-p.cut[1]<=n-y);
                uint32_t u[N+1],f[N+1];
                width(p.view,u,f);
                assert(u[p.cut[0]]<=w[x] && u[p.cut[1]]<=w[y]);
            }
            fg_drop(&p);
        }
        out[0]=n+2;invalid(v);out[0]=1;
        if (n) {
            uint32_t i=rng()%n;
            Gate t=g[i];g[i].a=i+2;invalid(v);
            g[i]=t;g[i].op=2;invalid(v);
        }
    }
    printf("{\"dags\":20000,\"optimized_dags\":40000,\"gmp_inputs\":%u,"
           "\"survivors\":%llu}\n",exacts,(unsigned long long)count);
}
