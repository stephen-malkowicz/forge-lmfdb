#define _GNU_SOURCE
#include "wide.h"
#include <inttypes.h>
#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <string.h>
#undef NDEBUG
#include <assert.h>
static uint64_t state=0x39b816de85c2ac3ULL;
static uint64_t rnd(void) {
    state^=state<<13;state^=state>>7;state^=state<<17;
    return state;
}
static uint64_t stamp(int id) {
    struct timespec t;
    assert(!clock_gettime(id,&t));
    return t.tv_sec*1000000000ULL+t.tv_nsec;
}
enum {UNIFORM, REPEAT, CLUSTER, SKEW, SORTED, SAME, TYPES};
static const char *const label[TYPES]={"uniform","repeat","cluster","skew","sorted","same"};
static void fill(uint64_t *a,unsigned n,int mode) {
    uint64_t last=1;
    for(unsigned i=0;i<n;i++) {
        uint64_t x=rnd();
        if(mode==REPEAT && i && !(i%8)) x=last;
        if(mode==CLUSTER) x=(x&65535)|UINT64_C(0x60f2000000000000);
        if(mode==SKEW && (i%20)) x=12127;
        if(mode==SORTED) x=((uint64_t)i<<32)|(uint32_t)x;
        if(mode==SAME) x=1701;
        last=x;
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
        x=__builtin_bswap64(x);
#endif
        a[i]=x;
    }
}
static void bench(unsigned n,unsigned trials,unsigned modes) {
    size_t bytes=8*(size_t)n;
    uint64_t *a=mmap(NULL,bytes,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    assert(a!=MAP_FAILED);
    for(unsigned mode=0;mode<modes;mode++) {
        fill(a,n,mode);
        uint64_t ref[65],count[65];
        PStats check;
        assert(!prefix_counts(a,bytes,64,ref,0,&check));
        WideScratch scratch={0};
        for(unsigned k=0;k<=trials;k++) for(int j=0;j<3;j++) {
            PStats s;
            int fast=(j+k)%3;
            uint64_t t0=stamp(CLOCK_MONOTONIC),c0=stamp(CLOCK_THREAD_CPUTIME_ID);
            int ret=fast==2?wide_batch(a,bytes,64,count,0,&s,&scratch):
                    (fast?wide_counts:prefix_counts)(a,bytes,64,count,0,&s);
            uint64_t cpu=stamp(CLOCK_THREAD_CPUTIME_ID)-c0,t1=stamp(CLOCK_MONOTONIC);
            assert(!ret && !memcmp(ref,count,sizeof ref) && s.distinct==check.distinct);
            if(k) printf("{\"mode\":\"%s\",\"n\":%u,\"trial\":%u,\"kernel\":\"%s\","
                "\"wall_ns\":%"PRIu64",\"cpu_ns\":%"PRIu64",\"scan_ns\":%"PRIu64
                ",\"sort_ns\":%"PRIu64",\"group_ns\":%"PRIu64",\"scratch\":%"PRIu64
                ",\"distinct\":%u}\n",label[mode],n,k,fast==2?"reuse":fast?"wide":"index",
                t1-t0,cpu,s.scan_ns,s.sort_ns,s.group_ns,s.scratch_bytes,s.distinct);
        }
        assert(!wide_drop(&scratch));

    }
    assert(!munmap(a,bytes));
}
int main(int argc,char **argv) {
    if(argc==1) {
        bench(32768,7,TYPES);
        bench(1000000,7,TYPES);
        bench(4000000,3,1);
        bench(1u<<24,1,1);
    } else bench(1000000,3,TYPES);
    (void)argv;
    return 0;
}
