#define _GNU_SOURCE
#include "lf_range.h"
#undef NDEBUG
#include <assert.h>
#include <errno.h>
#include <float.h>
#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>

static uint64_t state=UINT64_C(0x274942826cf413a9);
static uint64_t word(void) {
    state^=state>>12;
    state^=state<<25;
    state^=state>>27;
    return state*UINT64_C(2685821657736338717);
}

static double sample(void) {
    uint64_t x=word();
    double d;
    memcpy(&d,&x,sizeof(d));
    return d;
}

/* Volatile reads make this scalar oracle independent of vectorization. */
static size_t scalar(const LF *v, double lo, double hi) {
    size_t count=0;
    const volatile double *p=v->z1;
    for (size_t i=0;i<v->n;i++) {
        double x=p[i];
        if (x>=lo && x<hi) count++;
    }
    return count;
}
static size_t checks;
static void check(const LF *v,const LFIndex *idx,double a,double b) {
    size_t expected=scalar(v,a,b);
    assert(lf_count(v,a,b)==expected);
    assert(lf_count_fast(v,a,b)==expected);
    assert(lf_index_count(idx,a,b)==expected);
    checks++;
}

static void fuzz(void) {
    static const double edge[]={-INFINITY,-DBL_MAX,-1.0,-DBL_MIN,-DBL_TRUE_MIN,
        -0.0,0.0,DBL_TRUE_MIN,DBL_MIN,1.0,0x1.0000000000001p0,DBL_MAX,INFINITY,NAN};
    enum { K=sizeof(edge)/sizeof(*edge) };
    long ps=sysconf(_SC_PAGESIZE);
    assert(ps>=257*(long)sizeof(double));
    unsigned char *guard=mmap(NULL,2*ps,PROT_READ|PROT_WRITE,
                              MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    assert(guard!=MAP_FAILED && !mprotect(guard+ps,ps,PROT_NONE));
    for (unsigned kind=0;kind<4;kind++) for (size_t n=0;n<=257;n++) {
        double *data=(double *)(guard+ps)-n;
        size_t valid=0;
        for (size_t i=0;i<n;i++) {
            data[i]=kind==0 ? NAN : kind==1 ? edge[i%K] :
                    kind==2 ? sample() : (double)(word()%17);
            valid+=!isnan(data[i]);
        }
        LF v={.z1=data,.n=n};
        LFIndex idx={0};
        assert(!lf_index_build(&idx,&v) && idx.n==valid);
        if (valid) assert(lf_index_build(&idx,&v)==-1 && errno==EBUSY);
        for (size_t i=0;i<idx.n;i++) {
            assert(!isnan(idx.values[i]));
            if (i) assert(idx.values[i-1]<=idx.values[i]);
        }
        for (unsigned i=0;i<K;i++) for (unsigned j=0;j<K;j++)
            check(&v,&idx,edge[i],edge[j]);
        for (unsigned i=0;i<128;i++) {
            double a=sample(), b=sample();
            check(&v,&idx,a,b);
            if (n) {
                double x=data[word()%n];
                check(&v,&idx,nextafter(x,-INFINITY),x);
                check(&v,&idx,x,nextafter(x,INFINITY));
            }
        }
        assert(!lf_index_close(&idx) && !lf_index_close(&idx));
    }
    LFIndex idx={0};
    LF huge={.n=SIZE_MAX,.z1=edge};
    assert(lf_index_build(&idx,&huge)==-1 && errno==EOVERFLOW);
    /* Drive deep partitions, equal runs, and a larger reference comparison. */
    enum { BIG=8191 };
    double *large=malloc(BIG*sizeof(*large));
    assert(large);
    for (int kind=0;kind<5;kind++) {
        for (int i=0;i<BIG;i++) {
            large[i]=kind==0 ? i : kind==1 ? BIG-i : kind==2 ? abs(2*i-BIG) :
                     kind==3 ? 7 : sample();
        }
        LF v={.n=BIG,.z1=large};
        assert(!lf_index_build(&idx,&v));
        for (size_t j=1;j<idx.n;j++) assert(idx.values[j-1]<=idx.values[j]);
        for (int i=0;i<2048;i++) {
            double x=large[word()%BIG];
            check(&v,&idx,x,nextafter(x,INFINITY));
        }
        assert(!lf_index_close(&idx));
    }
    free(large);
    assert(!munmap(guard,2*ps));
    fprintf(stderr,"%zu differential checks passed, avx512=%d\n",checks,lf_range_has_avx512());
}

#ifdef LF_ONE_VECTOR
#define VECTORS 1
#else
#define VECTORS 4
#endif
enum { SAMPLES=7, QMAX=4096 };
static uint64_t now(void) {
    struct timespec t;
    assert(!clock_gettime(CLOCK_MONOTONIC,&t));
    return UINT64_C(1000000000)*t.tv_sec+t.tv_nsec;
}
static uint64_t median(uint64_t *a) {
    for (size_t i=1;i<SAMPLES;i++) for (size_t j=i;j && a[j]<a[j-1];j--) {
        uint64_t tmp=a[j]; a[j]=a[j-1]; a[j-1]=tmp;
    }
    return a[SAMPLES/2];
}
typedef struct { double lo,hi; } Query;
static Query query[QMAX];

static void bench(const LF *v,const char *dataset) {
    LFIndex idx={0};
    uint64_t build[SAMPLES],release[SAMPLES];
    assert(!lf_index_build(&idx,v));
    for (int r=0;r<SAMPLES;r++) {
        LFIndex fresh={0};
        uint64_t start=now();
        assert(!lf_index_build(&fresh,v));
        build[r]=now()-start;
        start=now();
        assert(!lf_index_close(&fresh));
        release[r]=now()-start;
    }
    printf("{\"data\":\"%s\",\"rows\":%zu,\"values\":%zu,\"index_bytes\":%zu,"
           "\"avx512\":%d,\"vectors\":%d,\"build_ns\":%"PRIu64",\"close_ns\":%"PRIu64"}\n",
           dataset,v->n,idx.n,idx.n*sizeof(double),lf_range_has_avx512(),VECTORS,
           median(build),median(release));
    for (unsigned varying=0;varying<=1;varying++) {
        for (size_t j=0;j<QMAX;j++) {
            double a=3.0,b=8.0;
            if (varying) {
                a=(word()%10000)*0.001;
                b=(word()%10000)*0.001;
                if (b<a) { double t=b;b=a;a=t; }
                if (a==b) b=nextafter(a,INFINITY);
            }
            query[j]=(Query){a,b};
            check(v,&idx,a,b);
        }
        const unsigned sizes[]={1,16,64,256,1024,QMAX};
        for (size_t j=0;j<sizeof(sizes)/sizeof(*sizes);j++) {
            unsigned n=sizes[j], reps=n<512 ? 512/n : 1;
            uint64_t elapsed[4][SAMPLES];
            for (int r=0;r<SAMPLES;r++) {
                uint64_t total[4]={0};
                for (int k=0;k<4;k++) {
                    unsigned method=(k+r)%4;
                    LFIndex fresh={0};
                    unsigned count=method==3 ? 1 : reps;
                    uint64_t start=now();
                    if (method==3) assert(!lf_index_build(&fresh,v));
                    for (unsigned rep=0;rep<count;rep++) for (unsigned i=0;i<n;i++) {
                        double lo=query[i].lo,hi=query[i].hi;
                        if (method==0) total[0]+=lf_count(v,lo,hi);
                        if (method==1) total[1]+=lf_count_fast(v,lo,hi);
                        if (method>=2) total[method]+=lf_index_count(method==3 ? &fresh : &idx,lo,hi);
                    }
                    if (method==3) assert(!lf_index_close(&fresh));
                    elapsed[method][r]=(now()-start)/count;
                }
                assert(total[0]==total[1] && total[1]==total[2] && total[2]==total[3]*reps);
            }
            printf("{\"data\":\"%s\",\"queries\":%u,\"vary\":%u,\"ref_ns\":%"PRIu64
                   ",\"fast_ns\":%"PRIu64",\"reuse_ns\":%"PRIu64",\"fresh_ns\":%"PRIu64"}\n",
                   dataset,n,varying,median(elapsed[0]),median(elapsed[1]),
                   median(elapsed[2]),median(elapsed[3]));
        }
    }
    assert(!lf_index_close(&idx));
}
int main(int argc,char **argv) {
    if (argc==1) { fuzz(); return 0; }
    LF v={0};
    assert(argc==2 && !lf_open(&v,argv[1]));
    bench(&v,"image");
    lf_close(&v);
    double data[10000];
    for (size_t i=0;i<10000;i++) data[i]=i%10 ?
        (double)(1+(word()>>12))*0x1p-52*10.0 : NAN;
    LF many={.z1=data,.n=10000};
    bench(&many,"random");
    return 0;
}
