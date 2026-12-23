#define _GNU_SOURCE
#include "prefix.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>

typedef struct {uint32_t lo,end,pos;} Task;
typedef struct {uint32_t depth,left;} Level;
typedef struct {const unsigned char *p; size_t stride;} Column;
static uint64_t stamp(void) {
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC,&t)) abort();
    return (uint64_t)t.tv_sec*1000000000+t.tv_nsec;
}
static inline const unsigned char *key(Column c,uint32_t id) {
    return c.p+c.stride*id;
}
static int compare(const void *x,const void *y,void *ctx) {
    Column c=*(Column *)ctx;
    return memcmp(key(c,*(const uint32_t*)x),key(c,*(const uint32_t*)y),c.stride);
}
static inline unsigned lcp(const unsigned char *a,const unsigned char *b,unsigned stride) {
    unsigned i=0;
    for (;i+8<=stride;i+=8) {
        uint64_t x,y;
        memcpy(&x,a+i,8); memcpy(&y,b+i,8);
        if (x!=y) {
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
            return 8*i+(unsigned)__builtin_clzll(__builtin_bswap64(x^y));
#else
            return 8*i+(unsigned)__builtin_clzll(x^y);
#endif
        }
    }
    while (i<stride && a[i]==b[i]) i++;
    return i==stride?8*i:8*i+(unsigned)__builtin_clz((unsigned)(a[i]^b[i]))-
        (sizeof(unsigned)*8-8);
}
/* Stable MSD on positions only. No recursion, unary runs skip copying.
   Every pending task owns at least two disjoint positions. */
static void radix(Column c,uint32_t n,uint32_t *idx,uint32_t *scratch,Task *tasks) {
    size_t count=1;
    tasks[0]=(Task){0,n,0};
    while (count) {
        Task t=tasks[--count];
        uint32_t lo=t.lo,end=t.end,k=t.pos;
        if (end-lo<=24) {
            for (uint32_t i=lo+1;i<end;i++) {
                uint32_t j=i,x=idx[i];
                while (j>lo && memcmp(key(c,idx[j-1])+k,key(c,x)+k,c.stride-k)>0) {
                    idx[j]=idx[j-1];j--;
                }
                idx[j]=x;
            }
            continue;
        }
        for (;k<c.stride;k++) {
            uint32_t h[256]={0};
            for (uint32_t i=lo;i<end;i++) h[key(c,idx[i])[k]]++;
            if (h[key(c,idx[lo])[k]]==end-lo) continue;
            uint32_t off=lo;
            for (unsigned b=0;b<256;b++) {
                uint32_t sz=h[b];h[b]=off;
                if (sz>1 && k+1<c.stride) tasks[count++]=(Task){off,off+sz,k+1};
                off+=sz;
            }
            for (uint32_t i=lo;i<end;i++) {
                uint32_t id=idx[i];scratch[h[key(c,id)[k]]++]=id;
            }
            memcpy(idx+lo,scratch+lo,(end-lo)*sizeof(*idx));
            break;
        }
    }
}
static int fail(int code) {errno=code;return -1;}
int prefix_counts(const void *data,size_t bytes,unsigned bits,uint64_t *counts,
                  int flags,PStats *stats) {
    if (!counts || !stats || (!data && bytes) || !bits || bits>65536 ||
        bytes>(256u<<20) || flags<0 || flags>2) return fail(EINVAL);
    const unsigned stride=(bits+7)/8, pad=8*stride-bits;
    if (bytes%stride) return fail(EINVAL);
    uint32_t n=(uint32_t)(bytes/stride);
    if (n>(1u<<24)) return fail(E2BIG);
    Column c={data,stride};
    uint64_t t0=stamp();
    int sorted=1;
    for (uint32_t i=0;i<n;i++) {
        const unsigned char *a=key(c,i);
        if (pad && (*a>>(8-pad))) return fail(EINVAL);
        if (sorted && i && memcmp(a-stride,a,stride)>0) sorted=0;
        if (!sorted && !pad) break;
    }
    if (!sorted && flags==1) return fail(EINVAL);
    uint64_t t1=stamp();
    int rs=!sorted && flags==0;
    size_t level_bytes=(bits+1)*sizeof(Level);
    size_t idx_bytes=sorted?0:n*sizeof(uint32_t);
    size_t stack_bytes=rs?(1+n/2)*sizeof(Task):0;
    size_t aux_bytes=rs?idx_bytes+stack_bytes:0;
    size_t mem=idx_bytes+(level_bytes>aux_bytes?level_bytes:aux_bytes);
    void *arena=mmap(NULL,mem,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    if (arena==MAP_FAILED) return -1;
    uint32_t *idx=arena;
    void *temp=(unsigned char *)arena+idx_bytes;
    if (!sorted) {
        for (uint32_t i=0;i<n;i++) idx[i]=i;
        if (rs) radix(c,n,idx,temp,(Task *)((unsigned char *)temp+idx_bytes));
        else qsort_r(idx,n,sizeof(*idx),compare,&c);
    }
    uint64_t t2=stamp();
    Level *stack=temp;
    size_t top=0;
    memset(counts,0,(bits+1)*sizeof(*counts));
    counts[bits]=n;
    uint32_t distinct=n?1:0;
    for (uint32_t i=1;i<=n;i++) {
        uint32_t depth=0;
        if (i<n) {
            const unsigned char *a=key(c,sorted?i-1:idx[i-1]);
            const unsigned char *b=key(c,sorted?i:idx[i]);
            depth=lcp(a,b,stride)-pad;
            distinct+=depth!=bits;
        }
        uint32_t right=1;
        while (top && stack[top-1].depth>=depth) {
            Level old=stack[--top];
            counts[old.depth]+=2ULL*old.left*right;
            right+=old.left;
        }
        if (i<n) stack[top++]=(Level){depth,right};
    }
    for (unsigned b=bits;b;b--) counts[b-1]+=counts[b];
    if (munmap(arena,mem)) return -1;
    *stats=(PStats){t1-t0,t2-t1,stamp()-t2,mem,distinct,sorted};
    return counts[0]==(uint64_t)n*n?0:fail(ERANGE);
}
