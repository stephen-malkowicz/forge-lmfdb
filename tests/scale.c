/* Synthetic scan test. Wrap direct mmap calls made by linked objects only. */
#define _GNU_SOURCE
#include "../src/lf.h"
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <sys/mman.h>

void *__real_mmap(void *,size_t,int,int,int,off_t);
int __real_munmap(void *,size_t);
static unsigned maps,unmaps;
void *__wrap_mmap(void *p,size_t n,int prot,int flags,int fd,off_t off) {
    maps++;
    return __real_mmap(p,n,prot,flags,fd,off);
}
int __wrap_munmap(void *p,size_t n) {
    unmaps++;
    return __real_munmap(p,n);
}

static void generate(void) {
    for (unsigned page=0;page<100;page++) {
        char name[32];
        snprintf(name,sizeof name,"page-%04u.json",page);
        FILE *f=fopen(name,"wx");
        assert(f);
        fputs("{\"table\":\"lfunc_lfunctions\",\"data\":[",f);
        for (unsigned i=0;i<100;i++) {
            fprintf(f,"%s{\"degree\":1,\"label\":\"1-control-scan-%u\",\"conductor\":1",
                    i?",":"",100*page+i);
            if (i%10) fprintf(f,",\"positive_zeros\":[%u]",i%10);
            fputc('}',f);
        }
        fputs("]}\n",f);
        assert(fclose(f)==0);
    }
}

int main(int argc,char **argv) {
    if (argc==1) { generate(); return 0; }
    LF v;
    assert(argc==2 && lf_open(&v,argv[1])==0);
    assert(v.n==10000 && maps==1 && unmaps==0);
    for (int i=0;i<1000;i++) {
        assert(lf_count(&v,3,8)==5000);
        assert(lf_count(&v,0,10)==9000);
    }
    assert(maps==1 && unmaps==0);
    lf_close(&v);
    assert(unmaps==1);
    puts("10,000 synthetic rows, 2,000 scans, 1 direct image mmap and 1 munmap");
}
