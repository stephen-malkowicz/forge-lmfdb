/* Differential prefix and score checks, plus reproducible workloads. */
#define PREFIX_TEST
#undef NDEBUG
#include "prefix_main.c"
#include <math.h>
#include <time.h>

static uint32_t seed=0x23929ac1;
static uint32_t rnd(void) {
    seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;
}
static int bytes_cmp(const void *a,const void *b) {return memcmp(a,b,8);}
static void bench(void) {
    const size_t n=1000000;
    uint64_t *v=mmap(NULL,8*n,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    assert(v!=MAP_FAILED);
    for (size_t i=0;i<n;i++) {
        uint64_t x=rnd(),y=rnd();
        v[i]=(i && !(i%8))?v[i-1]:(x<<32)+y;
    }
    uint64_t a[65],ref[65]={0};
    PStats s;
    for (unsigned k=0;k<9;k++) for (int j=0;j<2;j++) {
        int f=(j^(k%2))?2:0;
        assert(!prefix_counts(v,8*n,64,a,f,&s));
        if (k || j) assert(!memcmp(a,ref,sizeof ref)); else memcpy(ref,a,sizeof ref);
        printf("{\"mode\":\"%s\",\"trial\":%u,\"rows\":%zu,\"total_ns\":%" PRIu64
               ",\"sort_ns\":%" PRIu64 ",\"group_ns\":%" PRIu64 ",\"arena\":%" PRIu64 "}\n",
               f?"qsort":"radix",k,n,s.scan_ns+s.sort_ns+s.group_ns,
               s.sort_ns,s.group_ns,s.scratch_bytes);
    }
    qsort(v,n,8,bytes_cmp);
    for (unsigned k=0;k<9;k++) {
        assert(!prefix_counts(v,8*n,64,a,1,&s));
        assert(!memcmp(a,ref,sizeof ref));
        printf("{\"mode\":\"sorted\",\"trial\":%u,\"rows\":%zu,\"total_ns\":%" PRIu64
               ",\"sort_ns\":%" PRIu64 ",\"group_ns\":%" PRIu64 ",\"arena\":%" PRIu64 "}\n",
               k,n,s.scan_ns+s.sort_ns+s.group_ns,s.sort_ns,s.group_ns,s.scratch_bytes);
    }
    assert(!munmap(v,8*n));
}
static void generate(unsigned b) {
    /* One least root for each prime with a root of 1+x*x. */
    uint32_t n=0,s=0;
    for (unsigned p=1u<<(b-1);p<(1u<<b);p++) {
        unsigned d=2;
        while (d*d<=p && p%d) d++;
        if (d*d<=p) continue;
        n++;
        if (p%4!=1) continue;
        unsigned x=1;
        while (x<p && (x*x+1)%p) x++;
        assert(x<p);
        for (int i=(int)((b-1)/8);i>=0;i--) putchar((x>>(8*i))&255);
        s++;
    }
    assert(!fflush(stdout) && !ferror(stdout));
    fprintf(stderr,"%u %u\n",n,s);
}
static void fuzz(void) {
    uint64_t m[258],ref[258];
    PStats st;
    for (unsigned k=0;k<15000;k++) {
        unsigned b=1+rnd()%257,n=rnd()%83,w=(b+7)/8,pad=8*w-b;
        unsigned char a[83*33];
        for (unsigned i=0;i<n;i++) {
            for (unsigned j=0;j<w;j++) a[i*w+j]=(k%3==0 && j+1<w)?0:rnd()&255;
            a[i*w]&=255u>>pad;
            if (i && !(rnd()%4)) memcpy(a+i*w,a+(i-1)*w,w);
        }
        memset(ref,0,sizeof ref);
        for (unsigned i=0;i<n;i++) for (unsigned j=0;j<n;j++) {
            ref[0]++;
            for (unsigned h=pad;h<w*8;h++) {
                if ((a[i*w+h/8]^a[j*w+h/8])&(128u>>(h%8))) break;
                ref[h-pad+1]++;
            }
        }
        for (int flag=0;flag<=2;flag+=2) {
            assert(!prefix_counts(a,n*w,b,m,flag,&st));
            assert(!memcmp(m,ref,(b+1)*sizeof(*ref)));
        }
        if (w>1 && n) assert(prefix_counts(a,n*w-1,b,m,0,&st));
        if (pad && n) { a[0]|=128;assert(prefix_counts(a,n*w,b,m,0,&st)); }
    }
    unsigned char desc[]={12,4};
    assert(prefix_counts(desc,2,8,m,1,&st));
    assert(prefix_counts(desc,2,0,m,0,&st));
    assert(prefix_counts(NULL,2,65537,m,0,&st));
    assert(prefix_counts(desc,2,1,m,3,&st));
    /* Finite log bounds vs independent long double. For 1024 bits,
       5*10 does not divide 3072. At B=32, 3*32 is also nonintegral over 25. */
    for (unsigned i=0;i<20000;i++) {
        uint32_t b=4+rnd()%1100,n=rnd()|1;
        uint64_t den=(uint64_t)n*n,rv=rnd();
        uint64_t s=((rv<<32)|rnd())%den+1;
        if (i%2) s=(den>>(i%63))|1;
        Prices p=prices(b,n);
        const char *r=classify(b,n,s,p);
        long double gap=log2l((long double)den/s)-0.6L*b/log2l(b);
        if (fabsl(gap)>1e-9L) assert(!strcmp(r,gap<0?"above":"below"));
        I v=sub(p.den,lg(num(s)));
        long double y=log2l((long double)den/s)*Q;
        assert((long double)v.l-0.001L<=y && y<=(long double)v.u+0.001L);
    }
    puts("15000 exact ordered-pair matrices x 2 modes and 20000 interval checks passed");
}
int main(int argc,char **argv) {
    if (argc==2 && !strcmp(argv[1],"bench")) bench();
    else if (argc==3 && !strcmp(argv[1],"seeds")) {
        unsigned b=parse(argv[2],16); if (b<4) return 2; generate(b);
    } else if (argc==1) fuzz(); else return 2;
    return 0;
}
