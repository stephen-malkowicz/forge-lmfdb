#define _GNU_SOURCE
#include "../src/internal.h"
#undef NDEBUG
#include <assert.h>
#include <fcntl.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

static uint64_t seed=UINT64_C(0x5261636563617221);
static uint64_t draw(void) {
    seed^=seed<<13;seed^=seed>>7;seed^=seed<<17;return seed;
}
static void save(const char *path,const void *bytes,size_t n) {
    int fd=open(path,O_CREAT|O_TRUNC|O_WRONLY,0600);
    assert(fd>=0 && write(fd,bytes,n)==(ssize_t)n && close(fd)==0);
}

/* Packer failures deliberately exit. Isolate each run and distinguish an
   ordinary data rejection from a signal or sanitizer exit. */
static unsigned json_cases(void) {
    const char good[]="{\"table\":\"lfunc_lfunctions\",\"data\":[{\"degree\":1,"
        "\"conductor\":7,\"label\":\"1-7-test\",\"rational\":true,\"Lhash\":\"id\","
        "\"positive_zeros\":[\"2.1111111111111111111\",3,4.5],"
        "\"dirichlet_coefficients\":[1,-9,null,\"I\",\"-99999999999999999999\"]}]}";
    char *args[]={"raw"};
    unsigned ok=0;
    for (unsigned i=0;i<1024;i++) {
        unsigned char t[sizeof good+32];
        memcpy(t,good,sizeof good);
        size_t n=sizeof good-1;
        for (int op=1+(int)(draw()%5);op;op--) {
            size_t k=draw()%n;
            switch (draw()%4) {
                case 0: t[k]^=(unsigned char)(1u<<(draw()%8));break;
                case 1: t[k]=(unsigned char)draw();break;
                case 2: memmove(t+k,t+k+1,n-k-1);n--;break;
                default: memmove(t+k+1,t+k,n-k);n++;break;
            }
        }
        if (!(i%17)) n=draw()%n;
        save("raw",t,n);
        pid_t pid=fork();
        assert(pid>=0);
        if (!pid) {
            assert(freopen("diagnostic","w",stderr));
            _exit(pack("image",1,args));
        }
        int status;
        assert(waitpid(pid,&status,0)==pid);
        if (!WIFEXITED(status) || WEXITSTATUS(status)>1) {
            fprintf(stderr,"pack fuzz case %u, status %d\n",i,status);
            FILE *f=fopen("diagnostic","r");
            if (f) {int c;while ((c=fgetc(f))!=EOF) putc(c,stderr);fclose(f);}
            abort();
        }
        if (!WEXITSTATUS(status)) {
            LF v;
            assert(!lf_open(&v,"image") && v.n==1);
            lf_close(&v);
            assert(!unlink("image"));
            ok++;
        } else assert(access("image",F_OK)!=0);
    }
    return ok;
}

static void image_cases(const LF *v) {
    const size_t n=v->bytes;
    int fd=open("mutant",O_CREAT|O_TRUNC|O_RDWR,0600);
    assert(fd>=0 && ftruncate(fd,(off_t)n)==0);
    uint8_t *t=mmap(NULL,n,PROT_READ|PROT_WRITE,MAP_SHARED,fd,0);
    assert(t!=MAP_FAILED && close(fd)==0);
    unsigned accepted=0;
    for (unsigned i=0;i<20000;i++) {
        memcpy(t,v->base,n);
        size_t pos=draw()%(i%3 ? n-32 : 64);
        t[pos]^=(uint8_t)(1u<<(draw()%8));
        /* Half of these are self-consistent fixtures for structural checks. */
        if (i&1) assert(SHA256(t,n-32,t+n-32));
        LF w;
        if (lf_open(&w,"mutant")) continue;
        assert(i&1);
        for (size_t j=0;j<w.n;j++) {
            assert(memchr(lf_label(&w,j),0,(size_t)((const char *)w.base+n-lf_label(&w,j))));
            assert(w.coff[j]<=w.coff[j+1] && w.zoff[j]<=w.zoff[j+1]);
        }
        assert(lf_count(&w,0,1e4)<=w.n);
        lf_close(&w);
        accepted++;
    }
    assert(accepted>0 && accepted<10000);
    printf("20,000 image mutations, 10,000 stale checksums rejected, %u structurally readable with fresh checksum\n",accepted);
    assert(!munmap(t,n));
}

static void scan_cases(void) {
    double z[513];
    LF v={.z1=z};
    for (unsigned i=0;i<30000;i++) {
        v.n=draw()%514;
        double lo=(double)(draw()%101),hi=lo+(double)(draw()%20);
        size_t expected=0;
        for (size_t j=0;j<v.n;j++) {
            switch (draw()%8) {
                case 0:z[j]=NAN;break;
                case 1:z[j]=lo;break;
                case 2:z[j]=hi;break;
                case 3:z[j]=nextafter(lo,-INFINITY);break;
                case 4:z[j]=nextafter(hi,-INFINITY);break;
                default:z[j]=(double)(draw()%151);
            }
            if (isfinite(z[j]) && z[j]>=lo && z[j]<hi) expected++;
        }
        assert(lf_count(&v,lo,hi)==expected);
    }
    puts("30,000 scan cases with tails, missing values and adjacent endpoints passed");
}

int main(void) {
    LF v;
    assert(!lf_open(&v,"base.lfm"));
    unsigned ok=json_cases();
    printf("1,024 pack mutations, %u readable, %u rejected\n",ok,1024-ok);
    assert(ok && ok<1024);
    image_cases(&v);
    lf_close(&v);
    scan_cases();
    return 0;
}
