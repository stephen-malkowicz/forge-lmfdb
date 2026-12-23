#define _GNU_SOURCE
#include "../src/lf.h"
#undef NDEBUG
#include <assert.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

size_t scalar_count(const LF *,double,double);
enum { RUNS=15, REPEAT=2000 };
static uint64_t ns(void) {
    struct timespec t;
    assert(!clock_gettime(CLOCK_MONOTONIC,&t));
    return (uint64_t)t.tv_sec*1000000000+(uint64_t)t.tv_nsec;
}
static int cmp(const void *a,const void *b) {
    uint64_t x=*(const uint64_t *)a, y=*(const uint64_t *)b;
    return (x>y)-(x<y);
}
static uint64_t batch(const LF *v,size_t (*count)(const LF *,double,double)) {
    uint64_t start=ns();
    for (int i=0;i<REPEAT;i++) assert(count(v,3,8)==5000);
    return ns()-start;
}
int main(int argc,char **argv) {
    /* ./bench /path/to/forge-lf pack data.lfm page-*.json */
    assert(argc==104);
    struct rusage pack,scan;
    uint64_t start=ns();
    pid_t pid=fork();
    assert(pid>=0);
    if (!pid) { execv(argv[1],argv+1); _exit(127); }
    int status;
    assert(wait4(pid,&status,0,&pack)==pid && WIFEXITED(status) && !WEXITSTATUS(status));
    uint64_t packed=ns();
    LF v;
    assert(!lf_open(&v,argv[3]) && v.n==10000);
    uint64_t opened=ns();
    uint64_t native[RUNS],ref[RUNS];
    batch(&v,lf_count);
    batch(&v,scalar_count);
    for (int i=0;i<RUNS;i++) {
        if (i&1) native[i]=batch(&v,lf_count);
        ref[i]=batch(&v,scalar_count);
        if (!(i&1)) native[i]=batch(&v,lf_count);
    }
    assert(!getrusage(RUSAGE_SELF,&scan));
    printf("{\"rows\":%zu,\"image_bytes\":%zu,\"image_sha256\":\"%s\","
           "\"pack_process_ns\":%" PRIu64 ",\"open_validate_ns\":%" PRIu64 ","
           "\"pack_peak_kib\":%ld,\"reader_peak_kib\":%ld,\"reader_major_faults\":%ld,"
           "\"batches\":%d,\"repeats\":%d,\"native_ns\":[",v.n,v.bytes,v.image_sha256,
           packed-start,opened-packed,pack.ru_maxrss,scan.ru_maxrss,scan.ru_majflt,RUNS,REPEAT);
    for (int i=0;i<RUNS;i++) printf("%s%" PRIu64,i?",":"",native[i]);
    fputs("],\"scalar_ns\":[",stdout);
    for (int i=0;i<RUNS;i++) printf("%s%" PRIu64,i?",":"",ref[i]);
    qsort(native,RUNS,sizeof(*native),cmp);
    qsort(ref,RUNS,sizeof(*ref),cmp);
    printf("],\"native_median_ns\":%" PRIu64 ",\"scalar_median_ns\":%" PRIu64
           ",\"ratio\":%.5f}\n",native[RUNS/2],ref[RUNS/2],(double)ref[RUNS/2]/native[RUNS/2]);
    lf_close(&v);
    return 0;
}
