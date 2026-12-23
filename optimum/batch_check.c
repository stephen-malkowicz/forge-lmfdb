/* Differential checks, fixture loader and optional performance trials. */
#define _GNU_SOURCE
#include "batch.h"
#undef NDEBUG
#include <assert.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
enum { MAXN=262144, M=40, K=257, REP=9 };
static Gate gates[MAXN];
static uint32_t ids[M],moduli[K],gold[M*K],test[M*K],work[MAXN+2],rng=31415926;
static uint32_t rnd(void){
    rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;
}
static uint64_t now(void){
    struct timespec t;assert(!clock_gettime(CLOCK_MONOTONIC,&t));
    return (uint64_t)t.tv_sec*1000000000+t.tv_nsec;
}
static inline __attribute__((always_inline)) void reference(
        FGView v,size_t k,uint32_t *dest,int addfix){
    for(size_t i=0;i<k;i++){
        uint32_t p=moduli[i];
        uint64_t inv=UINT64_MAX/p;
        work[0]=0;work[1]=1;
        for(size_t j=0;j<v.n;j++){
            Gate g=v.g[j]; uint64_t x=work[g.a],y=work[g.b];
            if(addfix && g.op==PLUS) work[j+2]=(uint32_t)(x+y>=p?x+y-p:x+y);
            else if(addfix==2){
                uint64_t z=x*y;
                uint64_t q=(uint64_t)(((__uint128_t)z*inv)>>64);
                uint64_t r=z-q*p;
                work[j+2]=(uint32_t)(r>=p?r-p:r);
            }else work[j+2]=(uint32_t)((g.op==PLUS?x+y:x*y)%p);
        }
        for(size_t j=0;j<v.left+v.right;j++) dest[j*k+i]=work[v.out[j]];
    }
}
/* Independent fixed-order interval overlap bound on the plain plan. */
static size_t overlap(FGView v){
    static uint32_t last[MAXN+2];
    static int change[MAXN+3];
    size_t n=v.n+2;
    memset(last,0,n*sizeof(*last));memset(change,0,(n+1)*sizeof(*change));
    for(size_t j=0;j<v.left+v.right;j++) last[v.out[j]]=(uint32_t)n;
    for(size_t j=n;j-->2;) if(last[j]){
        Gate g=v.g[j-2];
        if(!last[g.a]) last[g.a]=(uint32_t)j;
        if(!last[g.b]) last[g.b]=(uint32_t)j;
    }
    for(size_t j=0;j<n;j++) if(last[j]){change[j]++;change[last[j]]--;}
    int live=0,peak=0;
    for(size_t j=0;j<n;j++){
        live+=change[j];if(live>peak) peak=live;
    }
    return (size_t)peak;
}
static void compare(FGView v,size_t k){
    FGBatch b={0};
    assert(!fg_batch_prepare(&b,v));
    assert(b.steps<=v.n+2 && b.slots<=b.steps && b.digits<=4*v.n);
    size_t m=(v.left+v.right)*k;
    assert(m<M*K);
    reference(v,k,gold,0);
    for(int mode=0;mode<2;mode++){
        memset(test,0xff,(m+1)*4);
        assert(!fg_batch_run(&b,moduli,k,test,m,mode));
        assert(!memcmp(test,gold,m*4) && test[m]==UINT32_MAX);
        if(mode) assert(b.scalar_moduli==k);
    }
    assert(fg_batch_prepare(&b,v)==-1);
    fg_batch_drop(&b);fg_batch_drop(&b);
    assert(!fg_batch_prepare_mixed(&b,v) && b.digits<=4*v.n);
    for(int mode=0;mode<2;mode++){
        assert(!fg_batch_run(&b,moduli,k,test,m,mode));
        assert(!memcmp(test,gold,m*4));
    }
    fg_batch_drop(&b);
    assert(!fg_batch_prepare_plain(&b,v) && !b.runs && b.slots==overlap(v));
    assert(!fg_batch_run(&b,moduli,k,test,m,FG_AUTO));
    assert(!memcmp(test,gold,m*4));
    fg_batch_drop(&b);
}
static void fuzz(void){
    uint32_t badid=2;
    FGBatch b={0};FGView v={gates,0,&badid,1,0};
    assert(fg_batch_prepare(&b,v)==-1);
    gates[0]=(Gate){0,2,TIMES};v.n=1;
    assert(fg_batch_prepare(&b,v)==-1);
    gates[0]=(Gate){0,1,3};assert(fg_batch_prepare(&b,v)==-1);
    assert(fg_batch_prepare(&b,(FGView){NULL,0,NULL,0,0})==-1);
    assert(fg_batch_prepare(&b,(FGView){NULL,0,&badid,SIZE_MAX,1})==-1);
    assert(fg_batch_prepare(&b,(FGView){gates,SIZE_MAX,&badid,2,2})==-1);
    gates[0]=(Gate){1,1,PLUS};assert(!fg_batch_prepare(&b,v));
    moduli[0]=2;moduli[1]=0;test[0]=99;
    assert(fg_batch_run(&b,moduli,2,test,2,0)==-1 && test[0]==99);
    assert(fg_batch_run(&b,moduli,1,test,0,0)==-1);
    assert(fg_batch_run(&b,moduli,SIZE_MAX,test,SIZE_MAX,0)==-1);
    assert(fg_batch_run(&b,moduli,1,test,2,2)==-1);
    fg_batch_drop(&b);
    const uint32_t edges[]={2,3,4,5,6,11,255,256,257,65536,65537,67108859,
                          67108863,67108864,67108865,UINT32_MAX,4294967291u,2147483648u};
    for(unsigned trial=0;trial<12000;trial++){
        unsigned n=rnd()%350,m=1+rnd()%20,k=1+rnd()%47;
        for(unsigned i=0;i<n;i++){
            uint32_t a=rnd()%(i+2),c=rnd()%(i+2),op=rnd()&1;
            if(trial%3 && rnd()%8!=0){
                a=i+1;c=rnd()%3?i+1:1;
                op=trial%3==1?0:rnd()%3==0;
            }
            if(trial%4==3){
                a=i+1;c=i>5?i+1-rnd()%6:a;
                op=i>=5 && rnd()%3;
            }
            gates[i]=(Gate){a,c,op};
        }
        for(unsigned i=0;i<m;i++) ids[i]=i?rnd()%(n+2):n+1;
        for(unsigned i=0;i<k;i++){
            uint32_t x=rnd();
            if(trial%3==0) x=edges[i%(sizeof(edges)/sizeof(*edges))];
            if(trial%3==1) x=x%((1u<<26)-1)+2;
            moduli[i]=x<2?2:x;
        }
        unsigned l=rnd()%(m+1);
        v=(FGView){gates,n,ids,l,m-l};
        compare(v,k);
        if(n){
            unsigned j=rnd()%n;
            if(rnd()%2) gates[j].b=j+2;
            else gates[j].op=2;
            assert(fg_batch_prepare(&b,v)==-1);
        }
    }
    /* A run of shifts by 31 crosses many 512-digit boundaries. Add
       shared anchors and a nonliteral base to exercise partial words. */
    for(unsigned i=0;i<31;i++) gates[i]=(Gate){i+1,i+1,PLUS};
    gates[31]=(Gate){32,32,TIMES};
    gates[32]=(Gate){33,33,TIMES};
    for(unsigned i=33;i<17000;i++) gates[i]=(Gate){i+1,32,TIMES};
    for(unsigned i=0;i<32;i++) ids[i]=17001-513*i;
    for(unsigned i=0;i<K;i++) moduli[i]=edges[i%(sizeof(edges)/sizeof(*edges))];
    compare((FGView){gates,17000,ids,16,16},K);
    for(unsigned i=0;i<MAXN;i++) gates[i]=(Gate){i+1,i+1,PLUS};
    ids[0]=MAXN+1;compare((FGView){gates,MAXN,ids,1,0},31);
    /* Worst-case digit magnitudes and immediate carry across 2^32. */
    for(unsigned i=0;i<MAXN;i++){
        gates[i]=(Gate){i+1,i%2?1:i+1,PLUS};
    }
    for(unsigned pass=0;pass<2;pass++){
        for(unsigned i=0;i<24;i++)
            moduli[i]=pass?UINT32_MAX-(i%2):67108864u-(i%2);
        compare((FGView){gates,MAXN,ids,1,0},23);
    }
    fprintf(stderr,"batch: 12000 DAGs, edge moduli, 31-bit shifts, 262144 doublings and invalid inputs passed, IFMA=%d\n",fg_batch_ifma());
}
static int prime(uint32_t x){
    for(uint32_t d=3;d<=x/d;d+=2) if(!(x%d)) return 0;
    return 1;
}
static int cmp(const void *a,const void *b){
    uint64_t x=*(const uint64_t *)a,y=*(const uint64_t *)b;
    return (x>y)-(x<y);
}
static uint64_t med(uint64_t *v){
    qsort(v,REP,sizeof(*v),cmp);return v[REP/2];
}
static volatile uint32_t observe;
static int use_mixed;
static void bench(const char *label,FGView v,size_t k){
    FGBatch b={0},plain={0};
    uint64_t builds[REP],t[6][REP];size_t work_units=k*v.n;
    unsigned rounds=(unsigned)(1800000/(work_units?work_units:1))+1;
    assert(!fg_batch_prepare_plain(&plain,v));
    for(int i=-1;i<REP;i++){
        uint64_t start=now();
        assert(!(use_mixed?fg_batch_prepare_mixed(&b,v):fg_batch_prepare(&b,v)));
        if(i>=0) builds[i]=now()-start;
        if(i<REP-1) fg_batch_drop(&b);
    }
    reference(v,k,gold,0);
    size_t len=k*(v.left+v.right);
    for(int i=-1;i<REP;i++) for(int j=0;j<6;j++){
        int mode=(j+i+6)%6;
        uint64_t start=now();
        for(unsigned it=0;it<rounds;it++){
            if(mode==0) reference(v,k,test,0);
            else if(mode==1) reference(v,k,test,1);
            else if(mode==2) reference(v,k,test,2);
            else if(mode==3) assert(!fg_batch_run(&plain,moduli,k,test,len,FG_AUTO));
            else assert(!fg_batch_run(&b,moduli,k,test,len,mode==4?FG_SCALAR:FG_AUTO));
            observe+=test[it%len];
        }
        uint64_t end=now();
        if(i>=0) t[mode][i]=(end-start)/rounds;
        assert(!memcmp(test,gold,4*len));
    }
    assert(!fg_batch_run(&b,moduli,k,test,len,FG_AUTO));
    uint64_t build=med(builds),base=med(t[0]),branch=med(t[1]),preinv=med(t[2]),
             vec=med(t[3]),scalar=med(t[4]),fast=med(t[5]);
    uint64_t best=base<branch?base:branch;
    if(preinv<best) best=preinv;
    printf("{\"fixture\":\"%s\",\"gates\":%zu,\"moduli\":%zu,\"trials\":%d,"
           "\"rounds\":%u,\"outputs\":%zu,\"steps\":%zu,\"runs\":%zu,\"digits\":%zu,"
           "\"slots\":%zu,\"tape\":%zu,\"scratch\":%zu,\"ifma_blocks\":%zu,"
           "\"build_ns\":%"PRIu64",\"percent_ns\":%"PRIu64",\"addfix_ns\":%"PRIu64","
           "\"preinv_ns\":%"PRIu64",\"plain_ns\":%"PRIu64","
           "\"scalar_ns\":%"PRIu64",\"auto_ns\":%"PRIu64",\"break_even_batches\":%"PRIu64"}\n",
           label,v.n,k,REP,rounds,b.outputs,b.steps,b.runs,b.digits,b.slots,b.tape_bytes,
           b.workspace_bytes,b.vector_blocks,build,base,branch,preinv,vec,scalar,fast,
           best>fast?build/(best-fast)+1:0);
    fflush(stdout);fg_batch_drop(&b);fg_batch_drop(&plain);
}
static void fixture(const char *label,const char *name,int timing){
    int fd=open(name,O_RDONLY|O_CLOEXEC|O_NOFOLLOW|O_NONBLOCK);
    struct stat st;
    assert(fd>=0 && !fstat(fd,&st) && S_ISREG(st.st_mode) && st.st_size>=16 &&
           st.st_size<=16+12*MAXN+4*M);
    size_t size=(size_t)st.st_size;
    uint32_t *h=mmap(NULL,size,PROT_READ,MAP_PRIVATE,fd,0);
    assert(h!=MAP_FAILED && !close(fd));
    assert(h[0]==0x31304746u && h[1]<=MAXN && h[2]<=M && h[3]<=M-h[2] &&
           size==16+12*h[1]+4*(h[2]+h[3]));
    FGView v={(const Gate *)(h+4),h[1],h+4+3*h[1],h[2],h[3]};
    FGProfile p;
    assert(!fg_profile(v,2000,16,&p));
    compare(v,64);
    if(timing){
        bench(label,v,1);bench(label,v,8);bench(label,v,64);
    }
    if(timing && (!strcmp(label,"radix") || !strcmp(label,"joint"))){
        use_mixed=1;bench(!strcmp(label,"radix")?"radix-mixed":"joint-mixed",v,64);
        use_mixed=0;
    }
    if(p.have_best){
        FGPlan local={0};
        assert(!fg_optimize_local(v,p.cut[0],p.cut[1],&local));
        compare(local.view,64);
        if(timing) bench("local",local.view,64);
        uint32_t x=4200000001u;
        for(unsigned i=0;i<64;i++){
            uint32_t old=moduli[i];
            while(!prime(x)) x+=2;
            moduli[i]=x;x+=2;moduli[64+i]=old;
        }
        compare(local.view,64);
        if(timing) bench("local32",local.view,64);
        memcpy(moduli,moduli+64,64*sizeof(*moduli));
        fg_drop(&local);
    }
    assert(!munmap(h,size));
}
int main(int argc,char **argv){
    if(argc==1){fuzz();return 0;}
    if(argc!=3 && argc!=4) return 2;
    if(argc==4 && strcmp(argv[3],"terminal")) fuzz();
    uint32_t x=1000003;
    for(unsigned i=0;i<K;i++){
        while(!prime(x)) x+=2;
        moduli[i]=x;x+=2;
    }
    if(argc==4 && !strcmp(argv[3],"terminal")){
        fixture("radix",argv[1],1); fixture("joint",argv[2],1);return 0;
    }
    fixture("packed-groups",argv[1],argc==3);fixture("groups",argv[2],argc==3);
    if(argc==4) return 0;
    for(unsigned i=0;i<65536;i++){
        uint32_t y=i<32?1:i+1-(rnd()%32);
        gates[i]=(Gate){i+1,y,rnd()&1};
    }
    ids[0]=65537;
    bench("mixed",(FGView){gates,65536,ids,1,0},64);
    return 0;
}
