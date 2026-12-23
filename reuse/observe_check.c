/* Deterministic valid parser oracles, truncated / corrupt records, and a
   threaded child for the integration tests. */
#define main observe_entry
#include "observe.c"
#undef main
#undef NDEBUG
#include <assert.h>
#include <pthread.h>
#include <sys/mman.h>
static uint32_t seed=1744829;
static uint32_t rnd(void) {
    seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
    return seed;
}
static void *worker(void *arg) {
    (void)arg;
    assert(!prctl(PR_SET_NAME,"test)\nthread"));
    I end=ns(CLOCK_MONOTONIC)+150000000;
    volatile unsigned v=0;
    while (ns(CLOCK_MONOTONIC)<end)
        for (int i=0;i<20000;i++) v+=17;
    return NULL;
}
static void threaded(void) {
    assert(!prctl(PR_SET_NAME,"secret)\nname"));
    unsigned char *b=mmap(NULL,8u<<20,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    assert(b!=MAP_FAILED);
    memset(b,1,8u<<20);
    pthread_t th[2];
    for (int i=0;i<2;i++) assert(!pthread_create(&th[i],NULL,worker,NULL));
    worker(NULL);
    for (int i=0;i<2;i++) assert(!pthread_join(th[i],NULL));
    assert(write(STDOUT_FILENO,b,8192)==8192);
    assert(!munmap(b,8u<<20));
}
int main(int argc,char **argv) {
    if (argc>1 && !strcmp(argv[1],"child")) {threaded();return 0;}
    assert(number("",0)==-1 && number("+5",0)==-1);
    assert(number("9223372036854775807",0)==LLONG_MAX);
    assert(number("9223372036854775808",0)==-1);
    assert(number("18446744073709551615",0)==-1);
    assert(field("abc: 2\nread_bytes:\t120\n","read_bytes:")==120);
    assert(field("read_bytes:2","read_bytes:")==-1);
    assert(field("abc:2\n","read_bytes:")==-1);
    uint64_t checksum=0;
    for (unsigned trial=0;trial<50000;trial++) {
        char buf[1024]="12 (t)\n(s) t) R ";
        int n=(int)strlen(buf);
        I f[40]={0};
        for (int i=4;i<=39;i++) {
            f[i]=(I)rnd()+1;
            n+=snprintf(buf+n,sizeof buf-(size_t)n,"%lld ",f[i]);
        }
        assert(n>0 && n<1000);
        Stat q;
        assert(!parse_stat(buf,&q));
        assert(q.user==f[14] && q.sys==f[15] && q.threads==f[20] &&
               q.start==f[22] && q.rss==f[24] && q.cpu==f[39]);
        size_t z=rnd()%(unsigned)n;
        char saved=buf[z];
        buf[z]=0;
        assert(parse_stat(buf,&q)<0);
        buf[z]=saved;
        for (unsigned i=0;i<10;i++) buf[rnd()%(unsigned)n]=(char)rnd();
        checksum+=(uint64_t)(parse_stat(buf,&q)==0);
        checksum+=(uint64_t)(field(buf,"rchar:")>=0);
        checksum+=(uint64_t)(number(buf,0)>=0);
        z=rnd()%512;
        for (size_t i=0;i<z;i++) buf[i]=(char)rnd();
        buf[z]=0;
        checksum+=(uint64_t)(parse_stat(buf,&q)==0);
        checksum+=(uint64_t)(number(buf,' ' )>=0);
        checksum+=(uint64_t)(field(buf,"read_bytes:")>=0);
        unsigned long long u=((unsigned long long)rnd()<<32)|rnd();
        snprintf(buf,sizeof buf,"%llu",u);
        assert(number(buf,0)==(u<=LLONG_MAX?(I)u:-1));
    }
    printf("50000 stat records, 50000 truncations, 100000 mutations and 50000 integer inputs. Checksum %llu\n",
           (unsigned long long)checksum);
    return 0;
}
