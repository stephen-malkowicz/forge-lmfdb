#define _GNU_SOURCE
#include "wide.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>

/* Internal bins count unordered pairs of different rows, keyed by
   bit_length(a XOR b). Width zero corresponds to equal keys. */
enum { DIRECT=12, DIGIT=10, RADIX=1<<DIGIT };
typedef struct {
    uint64_t hist[65];
    uint32_t distinct;
    uint64_t scatter, bytes;
    WideScratch *scratch;
} Run;
typedef struct {
    const unsigned char *src;
    unsigned stride; /* zero means private native uint64_t array */
} Column;

static uint64_t stamp(void) {
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC,&t)) abort();
    return (uint64_t)t.tv_sec*1000000000+t.tv_nsec;
}
static int bad(int e) { errno=e;return -1; }
int wide_drop(WideScratch *s) {
    if (!s || (!s->base != !s->capacity)) return bad(EINVAL);
    if (s->base && munmap(s->base,s->capacity)) return -1;
    *s=(WideScratch){0};
    return 0;
}
static int reserve(Run *r,size_t n) {
    WideScratch *s=r->scratch;
    r->bytes=n*sizeof(uint64_t);
    if (s->capacity>=r->bytes) return 0;
    if (wide_drop(s)) return -1;
    void *p=mmap(NULL,r->bytes,PROT_READ|PROT_WRITE,
                 MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    if (p==MAP_FAILED) return -1;
    *s=(WideScratch){p,r->bytes};
    return 0;
}
static inline unsigned width(uint64_t x) {
    return x ? 64u-__builtin_clzll(x) : 0u;
}
/* Arbitrary alignment, including the final row of a mapped page. */
static inline uint64_t read_be(const unsigned char *p,unsigned s) {
    uint64_t x=0;
    if (s==8) memcpy(&x,p,8);
    else memcpy(&x,p,s);
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    x=__builtin_bswap64(x);
#endif
    return x>>((8-s)*8);
}
static inline uint64_t get(Column c,uint32_t i) {
    if (!c.stride) return ((const uint64_t *)c.src)[i];
    return read_be(c.src+(size_t)i*c.stride,c.stride);
}
static inline Column at(Column c,uint32_t i) {
    return (Column){c.src+(size_t)i*(c.stride?c.stride:8),c.stride};
}

static inline uint32_t leaf(Run *r,Column c,uint32_t n) {
    uint64_t x[DIRECT];
    const uint64_t *v;
    if (c.stride) {
        for (uint32_t i=0;i<n;i++) x[i]=get(c,i);
        v=x;
    } else v=(const uint64_t*)c.src;
    uint32_t distinct=n;
    for (uint32_t i=1;i<n;i++) {
        uint64_t z=v[i];
        unsigned dup=0;
        for (uint32_t j=0;j<i;j++) {
            uint64_t diff=z^v[j];
            r->hist[width(diff)]++;
            dup|=diff==0;
        }
        distinct-=dup;
    }
    return distinct;
}

static inline void same(Run *r,uint32_t n) {
    r->hist[0]+=(uint64_t)n*(n-1)/2;
    r->distinct+=(n!=0);
}

/* Each neighboring pair of histogram bins accounts for exactly the
   pairs whose top differing bit separates those two children. */
static inline void fold(Run *r,uint32_t *h,uint32_t size,unsigned shift) {
    for (;size>1;size>>=1) {
        uint64_t cross=0;
        for (uint32_t j=0;j<size/2;j++) {
            uint32_t a=h[2*j],b=h[2*j+1];
            cross+=(uint64_t)a*b;
            h[j]=a+b;
        }
        r->hist[++shift]+=cross;
    }
}

/* Top-level input is read-only. For unsorted keys allocate one complete
   native array and one alternating buffer only as large as the largest
   top-level child. Descendants can overwrite the consumed parent range. */
static int group(Run *r,Column src,uint32_t n,unsigned span,
                 uint64_t *dest,int sorted,int root) {
    uint32_t h[RADIX],off[RADIX],size,shift,mask;
    unsigned digit=30u-__builtin_clz(n);
    if (root && n<=(1u<<21) && digit>8) digit=8;
    if (digit>DIGIT) digit=DIGIT;
    for (;;) {
        if (digit>span) digit=span;
        shift=span-digit;
        size=1u<<digit;
        mask=size-1;
        memset(h,0,sizeof(*h)*size);
        uint64_t first=get(src,0),diff=0;
        for (uint32_t i=0;i<n;i++) {
            uint64_t x=get(src,i);
            h[(x>>shift)&mask]++;
            diff|=x^first;
        }
        if (h[(first>>shift)&mask]!=n) break;
        span=width(diff);
        if (!span) { same(r,n); return 0; }
    }
    uint32_t max=0,end=0;
    for (unsigned i=0;i<size;i++) {
        uint32_t v=h[i];
        off[i]=end;end+=v;
        if (v>max) max=v;
        if (sorted) off[i]=end;
    }
    fold(r,h,size,shift);
    if (!shift) {
        uint32_t lo=0;
        for (unsigned i=0;i<size;i++) {
            uint32_t hi=sorted?off[i]:(i+1<size?off[i+1]:n);
            if (hi>lo) same(r,hi-lo);
            lo=hi;
        }
        return 0;
    }
    uint64_t *next=NULL;
    Column out=src;
    if (!sorted) {
        if (root) {
            if (reserve(r,n+(size_t)(max>DIRECT?max:0))) return -1;
            dest=r->scratch->base;
            next=dest+n;
        } else next=(uint64_t*)src.src;
        for (uint32_t i=0;i<n;i++) {
            uint64_t x=get(src,i);
            dest[off[(x>>shift)&mask]++]=x;
        }
        out=(Column){(const unsigned char*)dest,0};
    }
    if (root) r->scatter=stamp();
    uint32_t lo=0;
    for (unsigned i=0;i<size;i++) {
        uint32_t hi=off[i],m=hi-lo;
        if (m<2) r->distinct+=m;
        else if (m<=DIRECT) r->distinct+=leaf(r,at(out,lo),m);
        else if (group(r,at(out,lo),m,shift,next,sorted,0)) return -1;
        lo=hi;
    }
    return 0;
}

/* A sample can only nominate a heavy key. Verify its exact frequency
   before peeling it off. A missed candidate only affects runtime. */
static int peel(Run *r,Column c,uint32_t n) {
    uint64_t hot=get(c,n/3);
    uint32_t freq=0;
    for (unsigned i=0;i<16;i++) freq+=get(c,n/3+i)==hot;
    if (freq<8) return 0;
    freq=0;
    for (uint32_t i=0;i<n;i++) freq+=get(c,i)==hot;
    if (freq<n/2) return 0;
    if (reserve(r,2*(size_t)(n-freq))) return -1;
    uint64_t *v=r->scratch->base;
    uint32_t m=0;
    same(r,freq);
    for (uint32_t i=0;i<n;i++) {
        uint64_t x=get(c,i);
        if (x!=hot) {
            r->hist[width(x^hot)]+=freq;
            v[m++]=x;
        }
    }
    r->scatter=stamp();
    Column rest={(const unsigned char*)v,0};
    if (m<=DIRECT) r->distinct+=leaf(r,rest,m);
    else if (group(r,rest,m,64,v+m,0,0)) return -1;
    return 1;
}

int wide_batch(const void *data,size_t bytes,unsigned bits,uint64_t *counts,
               int flags,PStats *stats,WideScratch *scratch) {
    if (!scratch || (!scratch->base != !scratch->capacity)) return bad(EINVAL);
    if (bits>64 || flags==2) return prefix_counts(data,bytes,bits,counts,flags,stats);
    if (!counts || !stats || (!data && bytes) || !bits ||
        bytes>(256u<<20) || flags<0 || flags>1) return bad(EINVAL);
    const unsigned s=(bits+7)/8;
    if (bytes%s) return bad(EINVAL);
    uint32_t n=bytes/s;
    if (n>(1u<<24)) return bad(E2BIG);
    const uint64_t t0=stamp();
    Column c={data,s};
    Run r={.scratch=scratch};
    uint64_t first=n?get(c,0):0,spread=0;
    int inversion=0;
    if (s==8) {
        /* Independent reductions make this scan vectorizable, including
           the endian conversion. Both loads stay within the column. */
        for (uint32_t i=1;i<n;i++) {
            uint64_t x=read_be(c.src+i*8,8);
            spread|=x^first;
            inversion|=read_be(c.src+i*8-8,8)>x;
        }
    } else {
        uint64_t prev=first;
        for (uint32_t i=1;i<n;i++) {
            uint64_t x=get(c,i);
            spread|=x^first;
            inversion|=prev>x;
            prev=x;
        }
    }
    int sorted=!inversion;
    if (width(first|spread)>bits || (!sorted && flags==1)) return bad(EINVAL);
    uint64_t t1=stamp();
    r.scatter=t1;
    if (!spread) same(&r,n);
    else if (n<=DIRECT) r.distinct=leaf(&r,c,n);
    else {
        int peeled=(!sorted && n>=64)?peel(&r,c,n):0;
        if (peeled<0 || (!peeled && group(&r,c,n,width(spread),NULL,sorted,1)))
            return -1;
    }
    uint64_t total=n;
    for (unsigned i=0;i<=bits;i++) counts[bits-i]=(total+=2*r.hist[i]);
    *stats=(PStats){t1-t0,r.scatter-t1,stamp()-r.scatter,r.bytes,r.distinct,sorted};
    return total==(uint64_t)n*n?0:bad(ERANGE);
}

int wide_counts(const void *data,size_t bytes,unsigned bits,uint64_t *counts,
                int flags,PStats *stats) {
    WideScratch scratch={0};
    int rc=wide_batch(data,bytes,bits,counts,flags,stats,&scratch);
    uint64_t t=scratch.base?stamp():0;
    if (wide_drop(&scratch)) return -1;
    if (!rc && t)
        stats->group_ns+=stamp()-t;
    return rc;
}
