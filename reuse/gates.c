#define _GNU_SOURCE
#include "gates.h"
#include <errno.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

_Static_assert(sizeof(Gate)==12,"expected three 32-bit words");

static int bad(void) {errno=EINVAL; return -1;}
static void *arena(size_t bytes) {
    return mmap(NULL,bytes,PROT_READ|PROT_WRITE,MAP_ANONYMOUS|MAP_PRIVATE,-1,0);
}
static int shape(FGView v) {
    if (v.n>UINT32_MAX-2 || v.n>SIZE_MAX/sizeof(Gate) || v.left>SIZE_MAX-v.right ||
        v.left+v.right>SIZE_MAX/sizeof(*v.out)) {errno=EOVERFLOW;return -1;}
    if ((!v.g && v.n) || !v.out || !(v.left+v.right)) return bad();
    return 0;
}

static inline uint32_t min32(uint32_t a,uint32_t b) {return a<b?a:b;}
static inline uint32_t max32(uint32_t a,uint32_t b) {return a>b?a:b;}

/* For fixed second cut b, first cut a lies in
   [max(0,b-cap),min(cap,b)]. These are prefixes up to b=cap,
   then suffixes. Scan each family in order of increasing inclusion. */
typedef struct {
    uint32_t best, eligible, lo, hi;
} Choices;
static inline void insert(Choices *z,const uint32_t *w,uint32_t a,uint32_t lim) {
    if (w[a]<w[z->best] || (w[a]==w[z->best] && a<z->best)) z->best=a;
    if (w[a]>lim) return;
    if (!z->eligible) z->lo=z->hi=a;
    if (a<z->lo) z->lo=a;
    if (a>z->hi) z->hi=a;
    z->eligible++;
}
static inline void candidate(FGProfile *s,const Choices *z,const uint32_t *w,
                             uint32_t b,uint32_t lim) {
    uint32_t a=z->best;
    uint32_t x=max32(w[a],w[b]),y=max32(s->live[0],s->live[1]);
    uint64_t sum=(uint64_t)w[a]+w[b], old=(uint64_t)s->live[0]+s->live[1];
    if (!s->have_best || x<y || (x==y && (sum<old || (sum==old &&
        (a<s->cut[0] || (a==s->cut[0] && b<s->cut[1])))))) {
        s->have_best=1;
        s->cut[0]=a; s->cut[1]=b;
        s->live[0]=w[a]; s->live[1]=w[b];
    }
    if (!z->eligible || w[b]>lim) return;
    if (!s->feasible) {
        s->lo[0]=z->lo; s->hi[0]=z->hi;
        s->lo[1]=s->hi[1]=b;
    }
    s->lo[0]=min32(s->lo[0],z->lo); s->hi[0]=max32(s->hi[0],z->hi);
    s->lo[1]=min32(s->lo[1],b); s->hi[1]=max32(s->hi[1],b);
    s->feasible+=z->eligible;
}
static void cuts(FGProfile *s,const uint32_t *w,uint32_t n,uint32_t cap,uint32_t lim) {
    cap=min32(cap,n);
    uint32_t from=n-cap, until=cap+min32(cap,n-cap);
    if (from>until) return;
    Choices z={0};
    if (from<=cap) {
        for (uint32_t b=0;b<=cap;b++) {
            insert(&z,w,b,lim);
            if (b>=from) candidate(s,&z,w,b,lim);
        }
    }
    z=(Choices){.best=cap};
    uint32_t a=cap+1;
    for (uint32_t b=until;b>cap && b>=from;b--) {
        while (a>b-cap) insert(&z,w,--a,lim);
        candidate(s,&z,w,b,lim);
    }
}

/* The two ancestor bits ignore dead consumers. The independent LIVE bit
   includes those consumers, matching a literal replay of the given order. */
enum { LHS=1, RHS=2, LIVE=4, FINAL=8 };
int fg_profile(FGView v,uint32_t cap,uint32_t live_limit,FGProfile *r) {
    if (!r) return bad();
    if (shape(v)) return -1;
    uint32_t n=(uint32_t)v.n;
    if (v.n+2>SIZE_MAX/5) {errno=EOVERFLOW;return -1;}
    size_t bytes=(v.n+2)*5;
    uint32_t *w=arena(bytes);
    if (w==MAP_FAILED) return -1;
    uint8_t *mask=(uint8_t *)(w+v.n+2);
    FGProfile s={.thirds.cut={n/3,(uint32_t)((uint64_t)n*2/3)}};
    for (uint32_t i=0;i<n;i++) {
        Gate t=v.g[i];
        if (t.op>TIMES || t.a>i+1 || t.b>i+1) goto invalid;
        w[i+2]=max32(w[t.a],w[t.b])+(t.op==TIMES);
        s.times+=t.op==TIMES;
    }
    s.plus=n-s.times;
    uint32_t active=0;
    for (size_t j=0;j<v.left+v.right;j++) {
        uint32_t u=v.out[j];
        if (u>n+1) goto invalid;
        if (u<2) continue;
        s.depth=max32(s.depth,w[u]);
        active+=!(mask[u]&LIVE);
        mask[u]|=LIVE|(j<v.left?LHS:RHS);
    }
    /* The depth array is now dead. Reuse it for all n+1 live counts. */
    for (uint32_t i=n;i;i--) {
        w[i]=active;
        s.thirds.peak=max32(s.thirds.peak,active);
        const uint8_t m=mask[i+1], sides=m&(LHS|RHS);
        s.left+=!!(sides&LHS); s.right+=!!(sides&RHS);
        s.shared+=(sides==(LHS|RHS)); s.dead+=!sides;
        active-=!!(m&LIVE);
        Gate t=v.g[i-1];
        active+=(t.a>=2 && !(mask[t.a]&LIVE));
        mask[t.a]|=sides|LIVE;
        active+=(t.b>=2 && !(mask[t.b]&LIVE));
        mask[t.b]|=sides|LIVE;
    }
    w[0]=0;
    for (int k=0;k<2;k++) s.thirds.live[k]=w[s.thirds.cut[k]];
    cuts(&s,w,n,cap,live_limit);
    for (size_t j=0;j<v.left+v.right;j++) {
        uint32_t u=v.out[j];
        if (u<2 || (mask[u]&FINAL)) continue;
        mask[u]|=FINAL;
        for (int k=0;k<2;k++) {
            s.early_thirds[k]+=u-1<=s.thirds.cut[k];
            s.early[k]+=u-1<=s.cut[k];
        }
    }
    if (munmap(w,bytes)) return -1;
    *r=s;
    return 0;
invalid:
    munmap(w,bytes);
    return bad();
}

static uint64_t key(Gate x) {
    uint64_t h=((uint64_t)x.a<<32)|x.b;
    if (x.op==TIMES) h^=UINT64_C(0xd6e8feb86659fd93);
    h=(h^(h>>30))*UINT64_C(0xbf58476d1ce4e5b9);
    h=(h^(h>>27))*UINT64_C(0x94d049bb133111eb);
    return h^(h>>31);
}

static int optimize(FGView v,uint32_t first,uint32_t second,FGPlan *p) {
    if (!p || p->_map || first>second || second>v.n) return bad();
    if (shape(v)) return -1;
    size_t m=v.left+v.right, total=v.n*sizeof(Gate);
    if (m>(SIZE_MAX-total)/sizeof(uint32_t)) {errno=EOVERFLOW;return -1;}
    total+=m*sizeof(uint32_t);
    size_t slots=4;
    /* A power of two with load <= 3/4. */
    while (slots-slots/4<v.n) {
        if (slots>SIZE_MAX/2) {errno=EOVERFLOW;return -1;}
        slots*=2;
    }
    if (slots>SIZE_MAX/sizeof(uint32_t)-v.n-2) {errno=EOVERFLOW;return -1;}
    size_t bytes=(v.n+2+slots)*sizeof(uint32_t);
    Gate *g=arena(total);
    if (g==MAP_FAILED) return -1;
    uint32_t *wire=arena(bytes);
    if (wire==MAP_FAILED) {int e=errno;munmap(g,total);errno=e;return -1;}
    uint32_t *table=wire+v.n+2;
    uint32_t *out=(uint32_t *)(g+v.n);
    FGPlan r={0};
    uint32_t q=0, floor=2, previous=0, prefix[2]={0,0};
    wire[1]=1;
    for (uint32_t i=0;i<v.n;i++) {
        if (i==first) {prefix[0]=q;floor=q+2;}
        if (i==second) {prefix[1]=q;floor=q+2;}
        Gate x=v.g[i];
        if (x.op>TIMES || x.a>i+1 || x.b>i+1) goto invalid;
        x.a=wire[x.a]; x.b=wire[x.b];
        if (x.a>x.b) {uint32_t t=x.a;x.a=x.b;x.b=t;}
        if (!x.a || (x.op==TIMES && x.a==1)) {
            wire[i+2]=x.op==TIMES && !x.a?0:x.b;
            r.identities++;
            continue;
        }
        /* A repeated subprogram often uses the next canonical gate.
           Check that key directly before a random hash-table access. */
        if (previous>=floor && previous<=q) {
            Gate y=g[previous-1];
            if (x.op==y.op && x.a==y.a && x.b==y.b) {
                r.merged++; wire[i+2]=++previous; continue;
            }
        }
        previous=0;
        size_t at=(size_t)key(x)&(slots-1);
        for (;;) {
            r.probes++;
            uint32_t u=table[at];
            /* An older stage is logically empty. Every lookup checks its
               complete key before reusing a wire, even on hash collisions. */
            if (u<floor) {
                g[q++]=x;
                table[at]=wire[i+2]=q+1;
                break;
            }
            Gate y=g[u-2];
            if (x.op==y.op && x.a==y.a && x.b==y.b) {
                r.merged++; wire[i+2]=previous=u; break;
            }
            at=(at+1)&(slots-1);
        }
    }
    if (v.n==first) prefix[0]=q;
    if (v.n==second) prefix[1]=q;
    for (size_t j=0;j<m;j++) {
        if (v.out[j]>v.n+1) goto invalid;
        out[j]=wire[v.out[j]];
    }
    /* UINT32_MAX is never a valid ID. Reuse the remapping for marks,
       then for the dense final IDs, in canonical gate order. */
    for (size_t j=0;j<m;j++) wire[out[j]]=UINT32_MAX;
    for (uint32_t i=q;i;i--) if (wire[i+1]==UINT32_MAX) {
        Gate x=g[i-1];
        wire[x.a]=UINT32_MAX; wire[x.b]=UINT32_MAX;
    }
    wire[0]=0;wire[1]=1;
    uint32_t keep=0;
    for (uint32_t i=0;i<q;i++) {
        if (i==prefix[0]) r.cut[0]=keep;
        if (i==prefix[1]) r.cut[1]=keep;
        if (wire[i+2]!=UINT32_MAX) continue;
        Gate x=g[i]; x.a=wire[x.a]; x.b=wire[x.b];
        g[keep++]=x;
        wire[i+2]=keep+1;
    }
    if (prefix[0]==q) r.cut[0]=keep;
    if (prefix[1]==q) r.cut[1]=keep;
    r.pruned=q-keep;
    for (size_t j=0;j<m;j++) out[j]=wire[out[j]];
    munmap(wire,bytes);
    memmove(g+keep,out,m*sizeof(uint32_t));
    size_t used=keep*sizeof(Gate)+m*sizeof(uint32_t);
    long page=sysconf(_SC_PAGESIZE);
    if (page>0 && used<=SIZE_MAX-(size_t)page) {
        size_t end=(used+(size_t)page-1)/(size_t)page*(size_t)page;
        if (end<total && !munmap((char *)g+end,total-end)) total=end;
    }
    if (mprotect(g,total,PROT_READ)) {int e=errno;munmap(g,total);errno=e;return -1;}
    r.view=(FGView){g,keep,(const uint32_t *)(g+keep),v.left,v.right};
    r._map=g;r._bytes=total;
    *p=r;
    return 0;
invalid:
    munmap(wire,bytes);munmap(g,total);
    return bad();
}

int fg_optimize_local(FGView v,uint32_t first,uint32_t second,FGPlan *p) {
    return optimize(v,first,second,p);
}
int fg_optimize(FGView v,FGPlan *p) {
    if (shape(v)) return -1;
    return optimize(v,(uint32_t)v.n,(uint32_t)v.n,p);
}
void fg_drop(FGPlan *p) {
    if (p && p->_map) {munmap(p->_map,p->_bytes);*p=(FGPlan){0};}
}
