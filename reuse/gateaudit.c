/* Read-only mmap tool for a single Forge DAG. Linux, native little endian. */
#define _GNU_SOURCE
#include "gates.h"
#include <err.h>
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

_Static_assert(__BYTE_ORDER__==__ORDER_LITTLE_ENDIAN__ && sizeof(Gate)==12,
               "gateaudit requires little-endian 3x uint32_t Gate");
static uint32_t number(const char *arg) {
    if (!*arg || arg[strspn(arg,"0123456789")]) errx(2,"bad count");
    errno=0;
    unsigned long x=strtoul(arg,NULL,10);
    if (errno || x>UINT32_MAX) errx(2,"count out of range");
    return (uint32_t)x;
}
static uint64_t stamp(void) {
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC,&t)) err(2,"clock");
    return (uint64_t)t.tv_sec*1000000000+t.tv_nsec;
}
static FGView decode(const void *base,size_t len) {
    const uint32_t *w=base;
    if (len<16 || memcmp(w,"FG01",4)) errx(2,"missing FG01 header");
    uint64_t n=w[1],l=w[2],r=w[3];
    if (n>8000000 || !l || !r || l+r>8000000 || len!=16+12*n+4*(l+r))
        errx(2,"invalid counts or size");
    return (FGView){(const Gate *)(w+4),n,w+4+3*n,l,r};
}
static void report(const char *mode,FGView g,const FGProfile *p,
                   const FGPlan *v,uint64_t build,uint64_t profile) {
    printf("{\"mode\":\"%s\",\"gates\":%zu,\"left\":%u,\"right\":%u,"
           "\"shared\":%u,\"dead\":%u,\"depth\":%u,\"plus\":%u,\"times\":%u,"
           "\"peak\":%u,\"feasible\":%"PRIu64",\"best\":",
           mode,g.n,p->left,p->right,p->shared,p->dead,p->depth,p->plus,p->times,
           p->thirds.peak,p->feasible);
    if (p->have_best)
        printf("{\"cuts\":[%u,%u],\"live\":[%u,%u],\"early\":[%u,%u]}",
               p->cut[0],p->cut[1],p->live[0],p->live[1],p->early[0],p->early[1]);
    else printf("null");
    if (v) printf(",\"identities\":%u,\"merged\":%u,\"pruned\":%u,\"probes\":%"PRIu64,
                  v->identities,v->merged,v->pruned,v->probes);
    printf(",\"build_ns\":%"PRIu64",\"profile_ns\":%"PRIu64"}\n",build,profile);
}
int main(int argc,char **argv) {
    if (argc!=4) errx(2,"usage: gateaudit FILE STAGE_CAP LIVE_LIMIT");
    uint32_t cap=number(argv[2]),lim=number(argv[3]);
    uint64_t start=stamp();
    int fd=open(argv[1],O_RDONLY|O_NOFOLLOW|O_NONBLOCK|O_CLOEXEC);
    struct stat st;
    if(fd<0 || fstat(fd,&st)) err(2,"input");
    if(!S_ISREG(st.st_mode) || st.st_size<16 || st.st_size>128000016)
        errx(2,"expected immutable regular FG01 file");
    size_t len=(size_t)st.st_size;
    void *base=mmap(NULL,len,PROT_READ,MAP_PRIVATE,fd,0);
    if(base==MAP_FAILED) err(2,"map");
    close(fd);
    uint64_t mapped=stamp();
    FGView g=decode(base,len);
    FGProfile orig;
    if(fg_profile(g,cap,lim,&orig)) err(2,"profile");
    uint64_t t=stamp();
    report("original",g,&orig,NULL,0,t-mapped);
    for(int local=0;local<=1;local++) {
        if(local && !orig.have_best) break;
        FGPlan v={0}; FGProfile result;
        t=stamp();
        int rc=local?fg_optimize_local(g,orig.cut[0],orig.cut[1],&v):fg_optimize(g,&v);
        if(rc) err(2,"optimize");
        uint64_t built=stamp();
        if(fg_profile(v.view,cap,lim,&result)) err(2,"reprofile");
        report(local?"local":"global",v.view,&result,&v,built-t,stamp()-built);
        fg_drop(&v);
    }
    if(munmap(base,len)) err(2,"unmap");
    if(fflush(stdout) || ferror(stdout)) return 1;
    fprintf(stderr,"{\"event\":\"gateaudit\",\"bytes\":%zu,\"open_map_ns\":%"PRIu64
                   ",\"wall_ns\":%"PRIu64"}\n",len,mapped-start,stamp()-start);
    return 0;
}
