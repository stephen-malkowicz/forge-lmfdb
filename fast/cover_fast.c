/* Ordered-pair coverage, same immutable input and Q44 prices as lanes/crossing.
   Build: cc -std=gnu11 -O3 -Ilanes/crossing fast/cover_fast.c -o cover_fast */
#define _GNU_SOURCE
#ifndef COVER_TEST
#include "price.h"
#endif
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

enum { MAX_ROWS = 16000000, MAX_FILE = 256 * 1024 * 1024, MAX_BINS = 1 << 20 };
typedef struct { uint32_t i,j,h; } Entry;
typedef struct {
    uint32_t n, rows, used, distinct, lo, hi, bins;
    size_t cap;
    int dense, sorted;
    Entry *data;
    uint64_t *seen;
    uint32_t *cost, *hist;
} Catalog;

static inline int next_u32(const char **sp,const char *end,uint32_t *v){
    const char *p=*sp;
    if(p==end || (unsigned)(*p-'0')>9)return 0;
    uint32_t x=0;
    do {
        unsigned d=(unsigned)(*p++-'0');
        if(x>UINT32_MAX/10 || (x==UINT32_MAX/10 && d>UINT32_MAX%10))return 0;
        x=x*10+d;
    } while(p<end && (unsigned)(*p-'0')<=9);
    *sp=p;*v=x;return 1;
}
static void *scratch(size_t bytes){
    if(!bytes)return NULL;
    void *p=mmap(NULL,bytes,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    if(p==MAP_FAILED){perror("coverage scratch");exit(2);}
    return p;
}
static void drop(void *p,size_t bytes){
    if(p && munmap(p,bytes)){perror("coverage munmap");exit(2);}
}
static size_t bitmap_bytes(size_t cap){return ((cap+63)/64)*sizeof(uint64_t);}
static Catalog create(uint32_t n,size_t len,int use_dense){
    /* Shortest complete line is six bytes, except for an optional final LF.
       Anonymous mappings only fault as rows are used. */
    size_t worst=(len+1)/6;
    Catalog a={.n=n,.sorted=1,.dense=use_dense,.lo=UINT32_MAX};
    if(a.dense){
        a.cap=(size_t)n*n;assert(a.cap<=MAX_ROWS);
        a.seen=scratch(bitmap_bytes(a.cap));
        a.cost=scratch(a.cap*sizeof(*a.cost));
    }else{
        a.cap=worst<MAX_ROWS?worst:MAX_ROWS;
        a.data=scratch(a.cap*sizeof(*a.data));
    }
    return a;
}
static void destroy(Catalog *a){
    drop(a->hist,a->bins*sizeof(*a->hist));
    drop(a->data,a->cap*sizeof(*a->data));drop(a->seen,bitmap_bytes(a->cap));
    drop(a->cost,(a->dense?a->cap:a->used)*sizeof(*a->cost));
}
static inline uint64_t pair_key(Entry a){return ((uint64_t)a.i<<32)|a.j;}
static inline int ingest(Catalog *a,const char *s,const char *end,int dense){
    /* Calling with a constant dense flag lets GCC specialize the two hot loops. */
    uint32_t n=a->n;
    while(s<end){
        Entry x;
        if(a->rows>=MAX_ROWS || !next_u32(&s,end,&x.h) || s==end || *s++!=' ' ||
           !next_u32(&s,end,&x.i) || x.i>=n || s==end || *s++!=' ' ||
           !next_u32(&s,end,&x.j) || x.j>=n || (s!=end && *s++!='\n'))return 0;
        a->rows++;
        if(dense){
            uint32_t k=x.i*n+x.j;
            uint64_t b=UINT64_C(1)<<(k&63);
            uint64_t *v=&a->seen[k>>6];
            if(!(*v&b) || x.h<a->cost[k])a->cost[k]=x.h;
            *v|=b;
        }else{
            if(a->used){
                Entry *prev=&a->data[a->used-1];
                uint64_t px=pair_key(*prev),key=pair_key(x);
                if(px==key){if(x.h<prev->h)prev->h=x.h;continue;}
                if(px>key)a->sorted=0;
            }
            if(a->used>=a->cap)return 0;
            a->data[a->used++]=x;
        }
    }
    return 1;
}
static inline unsigned byte(Entry r,int shift){return (unsigned)(pair_key(r)>>shift)&255u;}
/* In-place MSD radix partition. Each displaced row goes to the first free
   slot of its bucket. Recursion depth is bounded by eight key bytes. */
static void partition(Entry *v,uint32_t n,int shift){
    if(n<2 || shift<0)return;
    if(n<=32){
        for(uint32_t k=1;k<n;k++){
            Entry x=v[k];uint32_t j=k;
            while(j && pair_key(v[j-1])>pair_key(x)){v[j]=v[j-1];--j;}
            v[j]=x;
        }
        return;
    }
    uint32_t head[256]={0},tail[256],m=0;
    uint64_t first=pair_key(v[0]),diff=0;
    for(uint32_t k=0;k<n;k++)diff|=first^pair_key(v[k]);
    if(!diff)return;
    shift=(63-__builtin_clzll(diff))&~7;
    for(uint32_t k=0;k<n;k++)head[byte(v[k],shift)]++;
    for(int i=0;i<256;i++){
        uint32_t f=head[i];head[i]=m;m+=f;tail[i]=m;
    }
    for(unsigned i=0;i<256;i++){
        while(head[i]<tail[i]){
            uint32_t pos=head[i];Entry x=v[pos];
            unsigned b=byte(x,shift);
            while(b!=i){
                uint32_t k=head[b]++;
                Entry tmp=v[k];v[k]=x;x=tmp;b=byte(x,shift);
            }
            v[pos]=x;head[i]++;
        }
    }
    if(shift)for(unsigned i=0,j=0;i<256;j=tail[i++]){
        if(tail[i]>j+1)partition(v+j,tail[i]-j,shift-8);
    }
}
static inline void keep(Catalog *a,uint32_t h){
    a->cost[a->distinct++]=h;
    if(h<a->lo)a->lo=h;
    if(h>a->hi)a->hi=h;
}
static void compact(Catalog *a){
    if(a->dense){
        /* Ascending set bits let us overwrite the consumed prefix in place. */
        for(size_t w=0;w<(a->cap+63)/64;w++)
            for(uint64_t m=a->seen[w];m;m&=m-1)
                keep(a,a->cost[64*w+__builtin_ctzll(m)]);
        drop(a->seen,bitmap_bytes(a->cap));a->seen=NULL;
    }else{
        if(!a->sorted)partition(a->data,a->used,56);
        a->cost=scratch(a->used*sizeof(*a->cost));
        for(uint32_t i=0,j;i<a->used;i=j){
            Entry x=a->data[i];
            j=i+1;
            while(j<a->used && pair_key(a->data[j])==pair_key(x)){
                if(a->data[j].h<x.h)x.h=a->data[j].h;
                ++j;
            }
            keep(a,x.h);
        }
        drop(a->data,a->cap*sizeof(*a->data));a->data=NULL;
    }
}
static int cmp32(const void *p,const void *q){
    uint32_t x=*(const uint32_t *)p,y=*(const uint32_t *)q;
    return (x>y)-(x<y);
}
static void group(Catalog *a){
    if(!a->distinct)return;
    uint64_t range=(uint64_t)a->hi+1-a->lo;
    if(range<=MAX_BINS && range<=4*a->distinct+256u){
        a->bins=(uint32_t)range;a->hist=scratch(a->bins*sizeof(*a->hist));
        for(uint32_t i=0;i<a->distinct;i++)++a->hist[a->cost[i]-a->lo];
    }else{
        qsort(a->cost,a->distinct,sizeof(*a->cost),cmp32);
    }
}
/* price.h::term with a specialized lg(num(M)). M <= 16M, so M/2^e
   has an exact Q44 mantissa. All series factors are nonnegative. Thus
   outward multiplication only needs low*low and high*high, and the
   geometric tail gets the same last-bit increment as in series(). */
static I fast_term(Prices p,uint32_t h,uint32_t M){
    _Static_assert(Q==((wide)1<<44) && MAX_ROWS<(1<<24),"Q44 bounded-count specialization");
    if(M<=1 || M>MAX_ROWS)return term(p,h,M);
    typedef unsigned __int128 U;
    unsigned e=31u-__builtin_clz(M);
    uint64_t m=(uint64_t)M<<(44-e),q=UINT64_C(1)<<44;
    U a=(U)(m-q)*q;
    uint64_t lo=a/(m+q),hi=(a+m+q-1)/(m+q);
    uint64_t l2=((U)lo*lo)>>44,u2=((U)hi*hi+q-1)>>44;
    uint64_t sl=0,su=0;
    for(unsigned k=1;k<37;k+=2){
        sl+=lo/k;su+=(hi+k-1)/k;
        lo=((U)lo*l2)>>44;hi=((U)hi*u2+q-1)>>44;
    }
    I l=add(num(e),divi((I){2*sl,2*su+1},ln2i));
    return add(mul(p.R,sub(p.cap,num(h))),sub(l,p.den));
}
#ifndef COVER_TEST
typedef struct {wide best;uint32_t at,win,layers;} Result;
static void output(Prices p,uint32_t h,uint32_t seen,uint32_t count,Result *r){
    I z=fast_term(p,h,seen);
    printf("%u,%u,%u,",h,seen,count);bounds(z);putchar(',');bounds(margin(p,z));putchar('\n');
    ++r->layers;
    if(z.l>r->best){r->best=z.l;r->at=h;r->win=seen;}
}
static Result analyze(const Catalog *a,uint32_t B){
    Prices p=prices(B,a->n);
    Result r={0};
    puts("h,ordered_pairs,new_pairs,term_lo,term_hi,margin_lo,margin_hi");
    if(a->hist){
        uint32_t total=0;
        for(uint32_t i=0;i<a->bins;i++){
            uint32_t count=a->hist[i];if(!count)continue;
            total+=count;output(p,a->lo+i,total,count,&r);
        }
    }else{
        for(uint32_t i=0,j;i<a->distinct;i=j){
            j=i+1;while(j<a->distinct&&a->cost[j]==a->cost[i])j++;
            output(p,a->cost[i],j,j-i,&r);
        }
    }
    fprintf(stderr,"best lower endpoint h=%u M=%u (M=0 denotes baseline)\n",r.at,r.win);
    return r;
}
static uint32_t arg(const char *s){
    uint32_t x=0;const char *z=s+strlen(s);
    return next_u32(&s,z,&x)&&s==z?x:0;
}
static uint64_t ns(void){
    struct timespec t;if(clock_gettime(CLOCK_MONOTONIC,&t)){perror("clock");exit(2);}
    return t.tv_sec*UINT64_C(1000000000)+t.tv_nsec;
}
static uint64_t us(struct timeval t){return (uint64_t)t.tv_sec*1000000+t.tv_usec;}
int main(int argc,char **argv){
    if(argc!=4){fprintf(stderr,"usage: cover_fast B N rows.txt\n");return 2;}
    uint32_t B=arg(argv[1]),n=arg(argv[2]);
    if(B<4||B>(1u<<30)||!n){fprintf(stderr,"invalid scale\n");return 2;}
    const char *flag=getenv("FORGE_COVER_TRACE");
    int trace=flag&&!strcmp(flag,"1");
    uint64_t t[8]={0};struct rusage before,after;
    if(trace){if(getrusage(RUSAGE_SELF,&before))return 2;t[0]=ns();}
    int fd=open(argv[3],O_RDONLY|O_NONBLOCK);struct stat s;
    if(fd<0||fstat(fd,&s)||!S_ISREG(s.st_mode)||s.st_size<0||s.st_size>MAX_FILE){
        fprintf(stderr,"need immutable regular file up to 256 MiB\n");return 2;
    }
    size_t len=(size_t)s.st_size;
    if(trace)t[1]=ns();
    char *map=len?mmap(NULL,len,PROT_READ,MAP_PRIVATE,fd,0):NULL;close(fd);
    if(map==MAP_FAILED){perror("mmap");return 2;}
    if(trace)t[2]=ns();
    uint64_t cells=(uint64_t)n*n;
    Catalog a=create(n,len,cells<=MAX_ROWS && cells<=len/8+64);
    if(trace)t[3]=ns();
    if(len && !(a.dense?ingest(&a,map,map+len,1):ingest(&a,map,map+len,0))){
        fprintf(stderr,"bad row or over 16M rows\n");destroy(&a);drop(map,len);return 2;
    }
    drop(map,len);if(trace)t[4]=ns();
    compact(&a);if(trace)t[5]=ns();
    group(&a);if(trace)t[6]=ns();
    Result r=analyze(&a,B);destroy(&a);
    if(ferror(stdout)||fflush(stdout))return 1;
    if(trace){
        t[7]=ns();if(getrusage(RUSAGE_SELF,&after))return 2;
        fprintf(stderr,"{\"event\":\"cover_fast\",\"backend\":\"%s\",\"cost_group\":\"%s\","
           "\"B\":%u,\"N\":%u,\"bytes\":%zu,\"rows\":%u,\"unique\":%u,\"layers\":%u,"
           "\"open_ns\":%" PRIu64 ",\"map_ns\":%" PRIu64 ",\"scratch_ns\":%" PRIu64 ","
           "\"parse_reduce_ns\":%" PRIu64 ",\"compact_ns\":%" PRIu64 ",\"group_ns\":%" PRIu64 ","
           "\"score_output_cleanup_ns\":%" PRIu64 ",\"elapsed_ns\":%" PRIu64 ","
           "\"user_us\":%" PRIu64 ",\"sys_us\":%" PRIu64 ",\"maxrss_kib\":%ld,"
           "\"minor_faults\":%ld,\"major_faults\":%ld,\"vol_switches\":%ld,\"invol_switches\":%ld}\n",
           a.dense?"dense":a.sorted?"ordered":"radix",a.bins?"histogram":"sorted",
           B,n,len,a.rows,a.distinct,r.layers,t[1]-t[0],t[2]-t[1],t[3]-t[2],t[4]-t[3],
           t[5]-t[4],t[6]-t[5],t[7]-t[6],t[7]-t[0],
           us(after.ru_utime)-us(before.ru_utime),us(after.ru_stime)-us(before.ru_stime),after.ru_maxrss,
           after.ru_minflt-before.ru_minflt,after.ru_majflt-before.ru_majflt,
           after.ru_nvcsw-before.ru_nvcsw,after.ru_nivcsw-before.ru_nivcsw);
    }
    return 0;
}
#endif
