#define _GNU_SOURCE
#include "gates.h"
#include <stdio.h>
#include <time.h>
#include <sys/mman.h>
#include <string.h>
#include <stdlib.h>
#undef NDEBUG
#include <assert.h>

/* Exact synthetic workload. Each endpoint outputs A,B,X,Q,R,Y with
   X=A*B and Y=X*Q+R. The extra products deliberately repeat syntax. */
enum { H=50000, LIMIT=20*H+128, REP=7, BATCH=12 };
static uint64_t now(void) {
    struct timespec t;
    assert(!clock_gettime(CLOCK_MONOTONIC,&t));
    return (uint64_t)t.tv_sec*1000000000+(uint64_t)t.tv_nsec;
}
static Gate *g;
static uint32_t *ws, n, outputs[12];
static uint32_t gate(uint32_t a,uint32_t b,uint32_t op) {
    assert(n<LIMIT);
    g[n++]=(Gate){a,b,op};
    return n+1;
}
static uint32_t chain(unsigned seed,unsigned flip) {
    uint32_t x=1;
    for (unsigned j=1;j<seed;j++) x=gate(x,1,PLUS);
    for (unsigned j=0;j<H;j++) {
        x=gate(x,x,PLUS);
        x=flip?gate(1,x,PLUS):gate(x,1,PLUS);
    }
    return x;
}
static void endpoint(unsigned side,unsigned repeat) {
    unsigned off=repeat?0:side*8;
    uint32_t a=chain(2+off,side),b=chain(4+off,side);
    uint32_t x=gate(a,b,TIMES);
    uint32_t t=x;
    if (repeat) {
        uint32_t c=chain(4,!side),d=chain(2,!side);
        t=gate(c,d,TIMES);
    }
    uint32_t q=chain(6+2*side,side);
    uint32_t y=gate(gate(q,t,TIMES),1,PLUS);
    uint32_t row[]={a,b,x,q,1,y};
    memcpy(outputs+side*6,row,sizeof row);
}
static uint64_t replay(FGView v,uint32_t mod) {
    ws[0]=0; ws[1]=1;
    for (size_t i=0;i<v.n;i++) {
        Gate t=v.g[i];
        uint64_t a=ws[t.a],b=ws[t.b];
        ws[i+2]=(uint32_t)((t.op==TIMES?a*b:a+b)%mod);
    }
    uint64_t sum=0;
    for (size_t i=0;i<12;i++) {
        uint32_t x=ws[v.out[i]];
        sum=sum*65537+x;
        if (i%6==5) {
            const uint32_t *o=v.out+i-5;
            assert((uint64_t)ws[o[0]]*ws[o[1]]%mod==ws[o[2]]);
            assert(((uint64_t)ws[o[2]]*ws[o[3]]+ws[o[4]])%mod==x);
        }
    }
    return sum;
}
static uint64_t batch(FGView v,uint64_t *hash) {
    uint64_t t=now();
    for (int k=0;k<BATCH;k++) hash[k]=replay(v,1000003U+2*k);
    return now()-t;
}
static int order(const void *a,const void *b) {
    uint64_t x=*(const uint64_t *)a,y=*(const uint64_t *)b;
    return (x>y)-(x<y);
}
static unsigned long long median(uint64_t *t) {
    qsort(t,REP,sizeof(*t),order);
    return (unsigned long long)t[REP/2];
}
static void bench(unsigned repeat) {
    n=0;
    endpoint(0,repeat);endpoint(1,repeat);
    FGView v={g,n,outputs,6,6};
    uint32_t cap=(n+2)/3;
    Width w;
    FGProfile base,global,local;
    uint64_t wt[REP],pt[REP],ot[REP],lt[REP],bt[REP],gt[REP],ct[REP];
    uint64_t checks[3][BATCH];
    uint32_t nc=0,nl=0;
    for (int j=-1;j<REP;j++) {
        int i=j<0?0:j;
        FGPlan p={0},q={0};
        uint64_t t=now();
        assert(!forge_width(v.g,v.n,v.out,12,&w));
        wt[i]=now()-t;
        t=now();
        assert(!fg_profile(v,cap,6,&base));
        pt[i]=now()-t;
        t=now();
        assert(!fg_optimize(v,&p));
        ot[i]=now()-t;
        t=now();
        assert(!fg_optimize_local(v,base.cut[0],base.cut[1],&q));
        lt[i]=now()-t;
        nc=(uint32_t)p.view.n;nl=(uint32_t)q.view.n;
        assert(!fg_profile(p.view,cap,6,&global) && !fg_profile(q.view,cap,6,&local));
        for (int k=0;k<3;k++) {
            switch ((k+i)%3) {
            case 0: bt[i]=batch(v,checks[0]);break;
            case 1: gt[i]=batch(p.view,checks[1]);break;
            case 2: ct[i]=batch(q.view,checks[2]);break;
            }
        }
        assert(!memcmp(checks[0],checks[1],sizeof checks[0]));
        assert(!memcmp(checks[0],checks[2],sizeof checks[0]));
        fg_drop(&p);fg_drop(&q);
    }
    printf("{\"repeat\":%u,\"n\":%u,\"global_n\":%u,\"local_n\":%u,\"shared\":%u,"
           "\"global_shared\":%u,\"peak\":[%u,%u,%u],\"global_depth\":%u,"
           "\"trials\":%d,\"batch\":%d,\"width_ns\":%llu,\"profile_ns\":%llu,"
           "\"global_build_ns\":%llu,\"local_build_ns\":%llu,"
           "\"batch_ns\":%llu,\"global_batch_ns\":%llu,\"local_batch_ns\":%llu}\n",
           repeat,n,nc,nl,base.shared,global.shared,w.peak,global.thirds.peak,
           local.thirds.peak,global.depth,REP,BATCH,median(wt),median(pt),
           median(ot),median(lt),median(bt),median(gt),median(ct));
}
int main(void) {
    g=mmap(NULL,LIMIT*sizeof(*g),PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    ws=mmap(NULL,(LIMIT+2)*sizeof(*ws),PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    assert(g!=MAP_FAILED && ws!=MAP_FAILED);
    bench(1);bench(0);
    assert(!munmap(g,LIMIT*sizeof(*g)));
    assert(!munmap(ws,(LIMIT+2)*sizeof(*ws)));
}
