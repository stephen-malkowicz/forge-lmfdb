/* Read two immutable little-endian columns and write residues, output-major.
   Neither read path permits in-place editing during this call. */
#define _GNU_SOURCE
#include "batch.h"
#include <err.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
_Static_assert(__BYTE_ORDER__==__ORDER_LITTLE_ENDIAN__ && sizeof(Gate)==12,"need LE FG01");
static uint64_t stamp(void) {
    struct timespec t;
    if(clock_gettime(CLOCK_MONOTONIC,&t)) err(2,"time");
    return (uint64_t)t.tv_sec*1000000000+t.tv_nsec;
}
static const uint32_t *column(const char *path,size_t limit,size_t *len){
    int fd=open(path,O_RDONLY|O_CLOEXEC|O_NONBLOCK|O_NOFOLLOW);
    struct stat s;
    if(fd<0 || fstat(fd,&s)) err(2,"open");
    if(!S_ISREG(s.st_mode)||s.st_size<=0||s.st_size%4 || (uint64_t)s.st_size>limit)
        errx(2,"bad column length or type");
    *len=(size_t)s.st_size;
    void *a=mmap(NULL,*len,PROT_READ,MAP_PRIVATE,fd,0);
    if(a==MAP_FAILED) err(2,"map");
    close(fd);return a;
}
int main(int argc,char **argv) {
    if(argc<3 || argc>4)
        errx(2,"usage: fg-run graph.fg moduli.u32 [mixed|plain|binary|scalar] >residues.u32");
    if(isatty(STDOUT_FILENO)) errx(2,"redirect binary stdout");
    const char *mode=argc==3?"mixed":argv[3];
    int scalar=!strcmp(mode,"scalar");
    int (*compile)(FGBatch*,FGView)=fg_batch_prepare_mixed;
    if(!strcmp(mode,"plain")) compile=fg_batch_prepare_plain;
    else if(!strcmp(mode,"binary")) compile=fg_batch_prepare;
    else if(!scalar && strcmp(mode,"mixed")) errx(2,"bad mode");
    uint64_t t0=stamp();
    size_t na,np;
    const uint32_t *a=column(argv[1],128000016,&na),*p=column(argv[2],64u<<20,&np);
    uint64_t t1=stamp();
    if(na<16 || memcmp(a,"FG01",4)) errx(2,"bad FG01 header");
    size_t n=a[1],l=a[2],r=a[3],k=np/4;
    if(n>8000000 || l>8000000 || r>8000000-l || l+r==0 ||
       na!=16+12*n+4*(l+r) || l+r>(64u<<20)/k)
        errx(2,"bad counts or output above 256 MiB");
    FGView view={(const Gate*)(a+4),n,a+4+3*n,l,r};
    FGBatch b={0};
    if(compile(&b,view)) err(2,"compile");
    if(munmap((void*)a,na)) err(2,"unmap FG01");
    uint64_t t2=stamp();
    size_t count=k*(l+r);
    uint32_t *out=mmap(NULL,count*4,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    if(out==MAP_FAILED) err(2,"output");
    if(fg_batch_run(&b,p,k,out,count,scalar?FG_SCALAR:FG_AUTO)) err(2,"replay");
    uint64_t t3=stamp();
    if(fwrite(out,4,count,stdout)!=count || fflush(stdout) || ferror(stdout)) err(1,"output");
    if(munmap(out,count*4) || munmap((void*)p,np)) err(2,"unmap");
    size_t steps=b.steps,slots=b.slots,blocks=b.vector_blocks,runs=b.runs,tape=b.tape_bytes;
    fg_batch_drop(&b);
    uint64_t t4=stamp();
    fprintf(stderr,"{\"mode\":\"%s\",\"gates\":%zu,\"moduli\":%zu,\"outputs\":%zu,"
      "\"steps\":%zu,\"runs\":%zu,\"slots\":%zu,\"tape_bytes\":%zu,"
      "\"vector_blocks\":%zu,\"map_ns\":%"PRIu64",\"prepare_ns\":%"PRIu64","
      "\"run_ns\":%"PRIu64",\"write_close_ns\":%"PRIu64",\"total_ns\":%"PRIu64"}\n",
      mode,n,k,l+r,steps,runs,slots,tape,blocks,t1-t0,t2-t1,t3-t2,t4-t3,t4-t0);
    return 0;
}
