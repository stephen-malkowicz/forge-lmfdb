#define _GNU_SOURCE
#include "wide.h"
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include <stdio.h>
#undef NDEBUG
#include <assert.h>

static uint64_t seq=0x4c3ef9182b2fdc01ULL;
static uint64_t rnd(void) {
    seq^=seq<<13;seq^=seq>>7;seq^=seq<<17;
    return seq;
}
static void store(unsigned char *p,unsigned stride,uint64_t v) {
    while (stride) { p[--stride]=(unsigned char)v;v>>=8; }
}
static uint64_t readkey(const unsigned char *p,unsigned stride) {
    uint64_t v=0;
    for (unsigned i=0;i<stride;i++) v=v*256+p[i];
    return v;
}
static unsigned stride;
static int cmp(const void *a,const void *b) { return memcmp(a,b,stride); }

static WideScratch arena;
static void run(const unsigned char *buf,unsigned n,unsigned b,int small) {
    unsigned s=(b+7)/8;
    size_t bytes=(size_t)n*s;
    uint64_t ref[66],got[66],check[66];
    PStats old,now;
    assert(!prefix_counts(buf,bytes,b,ref,0,&old));
    if (small) {
        assert(b<=64);
        uint32_t distinct=0;
        memset(check,0,sizeof check);
        for(unsigned i=0;i<n;i++) {
            uint64_t x=readkey(buf+i*s,s);
            int seen=0;
            for(unsigned j=0;j<n;j++) {
                uint64_t diff=x^readkey(buf+j*s,s);
                unsigned d=b;
                if(i>j && !diff) seen=1;
                while(diff) {diff>>=1;d--;}
                check[d]++;
            }
            distinct+=!seen;
        }
        for (unsigned i=b;i;i--) check[i-1]+=check[i];
        assert(!memcmp(check,ref,8*(b+1)) && distinct==old.distinct);
    }
    assert(!wide_batch(buf,bytes,b,got,0,&now,&arena));
    assert(!memcmp(got,ref,8*(b+1)) && old.distinct==now.distinct && old.sorted==now.sorted);
    assert(b>64 || now.scratch_bytes<=16*(uint64_t)n);
    int rc=wide_counts(buf,bytes,b,got,1,&now);
    if (old.sorted) {
        assert(!rc && !memcmp(got,ref,8*(b+1)) && old.distinct==now.distinct);
        assert(b>64 || !now.scratch_bytes);
    } else assert(rc);
}
static void guards(void) {
    size_t page=(size_t)sysconf(_SC_PAGESIZE);
    unsigned char *m=mmap(NULL,page*2,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    assert(m!=MAP_FAILED && !mprotect(m+page,page,PROT_NONE));
    for (unsigned s=1;s<=8;s++) {
        unsigned n=page/s;
        for(size_t i=0;i<page;i++) m[i]=(unsigned char)rnd();
        assert(!mprotect(m,page,PROT_READ));
        run(m+page-n*s,n,s*8,0);
        assert(!mprotect(m,page,PROT_READ|PROT_WRITE));
    }
    assert(!munmap(m,page*2));
}
int main(void) {
    enum { MAX=65537 };
    unsigned char *m=malloc(MAX*9+8);
    assert(m);
    for(unsigned i=0;i<12000;i++) {
        unsigned b=1+rnd()%64,n=rnd()%80;
        unsigned char *buf=m+(rnd()%8);
        stride=(b+7)/8;
        uint64_t mask=UINT64_MAX>>(64-b);
        for(unsigned j=0;j<n;j++) {
            uint64_t x=rnd()&mask;
            if(i%3==0) x&=15;
            if(i%5==0 && j%7) x=0;
            store(buf+j*stride,stride,x);
        }
        if(i%6==0) qsort(buf,n,stride,cmp);
        run(buf,n,b,1);
        uint64_t hist[65];
        PStats ps;
        if (n && b%8) {
            buf[0]|=128;
            assert(wide_counts(buf,n*stride,b,hist,0,&ps));
        }
        if (n && stride>1) assert(wide_counts(buf,n*stride-1,b,hist,0,&ps));
    }
    for(unsigned i=0;i<320;i++) {
        unsigned b=1+i%64,n=512+rnd()%3900;
        unsigned char *buf=m+(rnd()%8);
        stride=(b+7)/8;
        uint64_t mask=UINT64_MAX>>(64-b),base=rnd()&mask;
        for(unsigned j=0;j<n;j++) {
            uint64_t x=rnd()&mask;
            if (i%3==0) x=base^(x&0x3ff);
            if (i%4==0 && (j%8)) x=1;
            store(buf+j*stride,stride,x);
        }
        if (i%5==0) qsort(buf,n,stride,cmp);
        run(buf,n,b,0);
    }
    for(unsigned i=0;i<4;i++) {
        for(unsigned j=0;j<MAX;j++) {
            uint64_t x=i==0?1ULL<<(j%64):i==1?j%33:i==2?rnd():0;
            store(m+j*8,8,x);
        }
        run(m,MAX,64,0);
    }
    memset(m,0,30*9);m[0]=1;
    run(m,30,65,0);
    run(NULL,0,64,1);
    uint64_t h[65];
    PStats s;
    assert(wide_counts(m,3,0,h,0,&s));
    assert(wide_counts(NULL,8,64,h,0,&s));
    assert(wide_counts(m,(1u<<24)+1,8,h,0,&s));
    assert(wide_counts(m,8,64,h,3,&s));
    assert(wide_counts(m,8,64,NULL,0,&s));
    assert(wide_counts(m,8,64,h,0,NULL));
    assert(!wide_counts(m,8,64,h,2,&s));
    assert(wide_batch(m,8,64,h,0,&s,NULL));
    assert(!wide_drop(&arena) && !wide_drop(&arena));
    guards();
    assert(!wide_drop(&arena));
    free(m);
    puts("12000 exhaustive matrices, 324 larger differential cases, guard pages and validation passed");
}
