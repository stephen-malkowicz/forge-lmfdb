#define _GNU_SOURCE
#include "prefix.h"
#include "price.h"
#include <err.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

static unsigned parse(const char *s,uint32_t max) {
    if (!*s || s[strspn(s,"0123456789")]) errx(2,"bad unsigned argument");
    char *end;
    errno=0;
    unsigned long v=strtoul(s,&end,10);
    if (*end || errno || v<1 || v>max) errx(2,"argument out of range");
    return (unsigned)v;
}
/* Compare M/N^2 with 2^(-3L/5). Handle rational powers of two exactly.
   Otherwise enclose the log comparison on both sides. */
static const char *classify(uint32_t B,uint32_t N,uint64_t m,Prices p) {
    if (!m) return "below";
    uint64_t den=(uint64_t)N*N;
    if (!(B&(B-1)) && den%m==0) {
        uint64_t r=den/m;
        if (r && !(r&(r-1))) {
            unsigned a=5u*__builtin_ctz(B)*__builtin_ctzll(r);
            return a==3*B?"equal":a<3*B?"above":"below";
        }
    }
    I gap=sub(mul(num(5),sub(p.den,lg(num(m)))),mul(num(3),p.L));
    return gap.u<0?"above":gap.l>0?"below":"unresolved";
}
#ifndef PREFIX_TEST
#include <time.h>
static uint64_t stamp(void) {
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC,&t)) err(2,"clock");
    return (uint64_t)t.tv_sec*1000000000+t.tv_nsec;
}
int main(int argc,char **argv) {
    if (argc!=4 && argc!=5)
        errx(2,"usage: prefix B TOTAL SEEDS.bin [sorted|reference]");
    unsigned b=parse(argv[1],65536),pool=parse(argv[2],UINT32_MAX),flags=0;
    if (b<4) errx(2,"B must be at least four");
    if (argc==5) {
        if (!strcmp(argv[4],"sorted")) flags=1;
        else if (!strcmp(argv[4],"reference")) flags=2;
        else errx(2,"bad mode");
    }
    struct stat st;
    int fd=open(argv[3],O_RDONLY|O_NOFOLLOW|O_NONBLOCK|O_CLOEXEC);
    if (fd<0 || fstat(fd,&st)) err(2,"input");
    if (!S_ISREG(st.st_mode) || st.st_size<0 || st.st_size>(256<<20))
        errx(2,"expected immutable regular file of at most 256 MiB");
    size_t len=st.st_size,n=len/((b+7)/8);
    if (n>pool || n>(1u<<24)) errx(2,"more rows than labels or row limit");
    uint64_t a=stamp();
    void *data=len?mmap(NULL,len,PROT_READ,MAP_PRIVATE,fd,0):NULL;
    if (data==MAP_FAILED) err(2,"file mapping");
    close(fd);
    uint64_t before=stamp();
    uint64_t *hist=calloc(b+1,sizeof(*hist));
    PStats stats;
    if (!hist || prefix_counts(data,len,b,hist,flags,&stats)) err(2,"seed column");
    if (len && munmap(data,len)) err(2,"unmap");
    uint64_t t=stamp();
    Prices p=prices(b,pool);
    puts("prefix_bits,ordered_pairs,off_diagonal,relative_to_0.6_density_only");
    uint64_t prev=UINT64_MAX;
    const char *result="";
    for (unsigned i=0;i<=b;i++) {
        if (prev!=hist[i]) result=classify(b,pool,hist[i],p);
        printf("%u,%" PRIu64 ",%" PRIu64 ",%s\n",i,hist[i],hist[i]-n,result);
        prev=hist[i];
    }
    if (fflush(stdout) || ferror(stdout)) return 1;
    fprintf(stderr,"{\"event\":\"prefix\",\"B\":%u,\"N\":%u,\"served\":%zu,"
        "\"distinct_seeds\":%u,\"preordered\":%d,\"scratch_bytes\":%" PRIu64 ","
        "\"map_close_ns\":%" PRIu64 ",\"scan_ns\":%" PRIu64 ",\"sort_ns\":%" PRIu64
        ",\"group_ns\":%" PRIu64 ",\"output_ns\":%" PRIu64 "}\n",
        b,pool,n,stats.distinct,stats.sorted,stats.scratch_bytes,before-a,
        stats.scan_ns,stats.sort_ns,stats.group_ns,stamp()-t);
    free(hist);
    return 0;
}
#endif
