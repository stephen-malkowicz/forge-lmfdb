/* Differential checks against the original reader and qsort implementation.
   Also generates deterministic synthetic stress inputs. */
#define _GNU_SOURCE
#define FUZZ
#include "cover.c"
#define COVER_TEST
#include "cover_fast.c"

static uint64_t state=UINT64_C(0x1248d7ef0bad5555);
static uint32_t random_word(void){
    state^=state<<13;state^=state>>7;state^=state<<17;
    return state>>32;
}
static void make_rows(unsigned mode,uint32_t n,uint32_t m){
    uint32_t a=0,b=0;
    for(uint32_t i=0;i<m;i++){
        uint32_t h=random_word()%64+5;
        if(mode==1){a=(i/2)/n;b=(i/2)%n;}
        else if(mode==2){h=i;a=i/n;b=i%n;}
        else if(!(i%8==7)){a=random_word()%n;b=random_word()%n;}
        assert(a<n && b<n);
        printf("%u %u %u\n",h,a,b);
    }
}
static void compare(const char *buf,size_t len,uint32_t n,int dense){
    Row oracle[768];
    size_t k=0;
    int ok=parse(buf,buf+len,n,oracle,768,&k);
    Catalog a=create(n,len,dense);
    int valid=ingest(&a,buf,buf+len,dense);
    assert(valid==ok);
    if(valid){
        assert(k==a.rows);size_t distinct=collapse(oracle,k);
        compact(&a);group(&a);assert(distinct==a.distinct);
        size_t pos=0;
        if(a.hist){
            for(unsigned i=0;i<a.bins;i++)for(uint32_t j=0;j<a.hist[i];j++){
                assert(pos<distinct && a.lo+i==oracle[pos].h);++pos;
            }
        }else{
            for(;pos<distinct;pos++)assert(a.cost[pos]==oracle[pos].h);
        }
        assert(pos==distinct);
    }
    destroy(&a);
}
static void fuzz(void){
    char buf[32768];
    const char *cases[]={"","\n","0 0 0","1 0 0\n","4294967295 0 0","4294967296 0 0",
        "9999999999999999999 0 0","1 1 0\r\n","1 0 0\n\n","1 0 0\t","0 0","0 0 2",
        "000000000000 01 01\n4294967295 1 0\n0 1 0","-1 0 0"," 0 0 1","0  0 1"};
    for(size_t i=0;i<sizeof(cases)/sizeof(*cases);i++)for(int d=0;d<2;d++)
        compare(cases[i],strlen(cases[i]),2,d);
    for(unsigned it=0;it<50000;it++){
        size_t len=random_word()%256;
        if(it%2){
            static const char good[]="0 0 1\n4294967295 3 4\n4 1 1\n";
            len=sizeof(good)-1;memcpy(buf,good,len);buf[random_word()%len]^=1u<<(random_word()%8);
        }else for(size_t i=0;i<len;i++)buf[i]=(char)random_word();
        compare(buf,len,8,random_word()&1);
    }
    for(unsigned it=0;it<6000;it++){
        uint32_t n=(it%4)?1+random_word()%128:UINT32_MAX;
        uint32_t m=random_word()%768,len=0,h=0,a=0,b=0;
        for(uint32_t i=0;i<m;i++){
            h=(it%3)?random_word()%32:random_word();
            if(i%8!=7){
                a=random_word()%n;b=random_word()%n;
                if(it%5==0)a=n-1;
                if(it%7==0)b=n-1;
            }
            len+=(uint32_t)snprintf(buf+len,sizeof(buf)-len,"%u %u %u\n",h,a,b);
            assert(len<sizeof(buf));
        }
        if(len && it%2)len--;
        compare(buf,len,n,0);
        if(n<=128)compare(buf,len,n,1);
    }
    Prices p=prices(9,21);
    for(unsigned it=0;it<100000;it++){
        if(it==50000)p=prices(1u<<30,UINT32_MAX);
        if(it==75000)p=prices(4,1);
        uint32_t h=random_word(),m=it<50000?it+1:1+random_word()%MAX_ROWS;
        if(it>=50000 && it<50024)m=1u<<(it-50000);
        if(it==50024){m=MAX_ROWS;h=UINT32_MAX;}
        I x=term(p,h,m),y=fast_term(p,h,m);
        assert(x.l==y.l && x.u==y.u);
    }
    p=prices(9,21);
    printf("50000 parser mutations, 6000 minimum-cost catalogs and 100000 Q44 terms passed. B=9 N=21 h=8 M=441 margin ");
    bounds(margin(p,term(p,8,441)));putchar('\n');
}
int main(int argc,char **argv){
    if(argc==1){fuzz();return 0;}
    if(argc!=4)return 2;
    uint64_t mode=strtoull(argv[1],0,10),n=strtoull(argv[2],0,10),m=strtoull(argv[3],0,10);
    if(mode>2 || n==0 || n>UINT32_MAX || m>MAX_ROWS || (mode && m>n*n))return 2;
    make_rows((unsigned)mode,(uint32_t)n,(uint32_t)m);
    return ferror(stdout)||fflush(stdout)?1:0;
}
