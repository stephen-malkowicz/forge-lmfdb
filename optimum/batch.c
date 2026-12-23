/* Replay only. Compaction here does not change a submitted DAG's gate cost. */
#define _GNU_SOURCE
#include "batch.h"
#include <sys/mman.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__)) && !defined(FG_NO_SIMD)
# include <immintrin.h>
# define IFMA 1
# define TARGET __attribute__((target("avx2,avx512f,avx512ifma")))
#endif
#define NONE UINT32_MAX
enum { CHUNK=512, IMM=2, RUN=3 };
typedef struct {uint32_t a,b,dst,n,sh;} Step;
typedef struct {uint32_t value,slot; unsigned char small,many;} Wire;
/* many=0,1,2 counts consumers with saturation. */
#include "mixed.h"
static inline void consume(Wire *x){x->many+=x->many<2;}
static int fail(int e){errno=e;return -1;}
static void *allocate(size_t bytes){
    return mmap(NULL,bytes,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
}
static unsigned pow2(Wire x){
    if(!x.small || x.value<2 || (x.value&(x.value-1))) return 0;
    return (unsigned)__builtin_ctz(x.value);
}
/* Recognize multiplication by 2^k, including doubling. */
static unsigned shift(Gate g,const Wire *w,uint32_t *base){
    if(g.op==PLUS){
        if(g.a!=g.b) return 0;
        *base=g.a; return 1;
    }
    unsigned k=pow2(w[g.b]);
    if(k){*base=g.a;return k;}
    k=pow2(w[g.a]); *base=g.b;
    return k;
}
/* Pop one low digit if the shifted wire is private to this sum. */
static unsigned tail(const Gate *g,const Wire *w,uint32_t id,uint32_t *base,uint32_t *digit){
    Gate v=g[id-2];
    *digit=0;
    if(v.op==TIMES || v.a==v.b) return shift(v,w,base);
    for(int j=0;j<2;j++){
        uint32_t x=j?v.b:v.a,y=j?v.a:v.b;
        if(x<2 || !w[y].small || w[x].many!=1) continue;
        unsigned k=shift(g[x-2],w,base);
        if(k && w[y].value<(UINT32_C(1)<<k)){
            *digit=w[y].value;
            return k;
        }
    }
    return 0;
}
typedef struct {uint32_t *free,top,peak;} Pool;
static uint32_t get(Pool *q,Wire *w,uint32_t id){
    if(w[id].slot==NONE) w[id].slot=q->top?q->free[--q->top]:q->peak++;
    return w[id].slot;
}
static void pack(uint16_t *d,uint32_t *pos,uint64_t *bits,unsigned *have,
                 uint32_t x,unsigned k){
    *bits|=(uint64_t)x<<*have;
    *have+=k;
    while(*have>=16){ d[(*pos)++]=(uint16_t)*bits; *bits>>=16; *have-=16; }
}
void fg_batch_drop(FGBatch *b){
    if(!b) return;
    if(b->_plan) munmap(b->_plan,b->_mapbytes);
    if(b->_scratch) munmap(b->_scratch,b->workspace_bytes);
    *b=(FGBatch){0};
}
static int prepare(FGBatch *b,FGView v,int fuse){
    if(!b || b->_plan || b->_scratch || (!v.g && v.n) || !v.out) return fail(EINVAL);
    if(v.n>8000000 || v.left>8000000 || v.right>8000000-v.left) return fail(E2BIG);
    size_t n=v.n+2,m=v.left+v.right;
    if(!m) return fail(EINVAL);
    size_t bytes=n*(sizeof(Wire)+sizeof(uint32_t));
    Wire *w=allocate(bytes);
    if(w==MAP_FAILED) return -1;
    FGBatch c={.outputs=m,.gates=v.n};
    /* Each nonterminal consumes <=31 bits, and each run can end at
       a shared 32-bit constant. 4 words per consumed gate suffice. */
    c._mapbytes=m*4+n*(sizeof(Step)+8);
    c._plan=allocate(c._mapbytes);
    if(c._plan==MAP_FAILED){int e=errno;munmap(w,bytes);return fail(e);}
    uint32_t *ids=c._plan;
    Step *t=(Step *)(ids+m);
    uint16_t *digits=(uint16_t *)(t+n);
    Pool q={.free=(uint32_t *)(w+n)};
    w[0]=(Wire){.slot=NONE,.small=1};
    w[1]=(Wire){.slot=NONE,.small=1,.value=1};
    for(uint32_t i=2;i<n;i++){
        Gate g=v.g[i-2];
        if(g.op>TIMES || g.a>=i || g.b>=i) goto bad;
        consume(w+g.a);
        if(g.a!=g.b) consume(w+g.b);
        w[i].slot=NONE;
        if(fuse && w[g.a].small && w[g.b].small){
            uint64_t x=w[g.a].value,y=w[g.b].value;
            uint64_t z=g.op==PLUS?x+y:x*y;
            if(z<=UINT32_MAX){w[i].small=1;w[i].value=(uint32_t)z;}
        }
    }
    for(size_t j=0;j<m;j++){
        uint32_t id=v.out[j];
        if(id>=n) goto bad;
        consume(w+id);
        ids[j]=get(&q,w,id);
    }
    uint32_t pos=0;
    for(uint32_t i=(uint32_t)n;i--;){
        if(w[i].slot==NONE) continue;
        Step s={.dst=w[i].slot};
        q.free[q.top++]=s.dst; /* Values read before the gate's store. */
        if(w[i].small){
            s.n=IMM;s.a=w[i].value;
        }else{
            uint32_t id=i,start=pos;
            unsigned count=fuse==2 ? mixed_literal(v.g,w,i,digits+pos) : 0;
            if(count){
                s.a=NONE;s.n=RUN+count;s.b=pos;pos+=count;
                if(count>c.max_digits) c.max_digits=count;
                c.runs++;t[c.steps++]=s;continue;
            }
            unsigned have=0; uint64_t bits=0;
            while(fuse){
                uint32_t base=0,digit;
                unsigned k=tail(v.g,w,id,&base,&digit);
                if(!k) break;
                pack(digits,&pos,&bits,&have,digit,k);
                id=base;
                if(w[id].small || w[id].many!=1) break;
            }
            if(id==i){
                Gate g=v.g[i-2];
                s.n=g.op;
                s.a=get(&q,w,g.a);
                s.b=get(&q,w,g.b);
            }else{
                if(w[id].small){
                    pack(digits,&pos,&bits,&have,w[id].value,32);
                    s.a=NONE;
                }else{
                    s.a=get(&q,w,id);
                    s.sh=have;
                }
                if(have) digits[pos++]=(uint16_t)bits;
                if(s.a==NONE) while(pos>start+1 && !digits[pos-1]) pos--;
                s.n=RUN+pos-start;s.b=start;
                if(pos-start>c.max_digits) c.max_digits=pos-start;
                c.runs++;
            }
        }
        t[c.steps++]=s;
    }
    c.digits=pos;c.slots=q.peak;
    c.tape_bytes=m*4+c.steps*sizeof(Step)+2*c.digits;
    c.workspace_bytes=c.slots*64;
    munmap(w,bytes);
    memmove(t+c.steps,digits,2*c.digits);
    long page=sysconf(_SC_PAGESIZE);
    if(page>0 && c.tape_bytes<=SIZE_MAX-(size_t)page){
        size_t end=(c.tape_bytes+(size_t)page-1)/(size_t)page*(size_t)page;
        if(end<c._mapbytes && !munmap((char *)c._plan+end,c._mapbytes-end))
            c._mapbytes=end;
    }
    if(mprotect(c._plan,c._mapbytes,PROT_READ)){
        int e=errno;munmap(c._plan,c._mapbytes);return fail(e);
    }
    c._scratch=allocate(c.workspace_bytes);
    if(c._scratch==MAP_FAILED){
        int e=errno;munmap(c._plan,c._mapbytes);return fail(e);
    }
    *b=c;return 0;
bad:
    munmap(w,bytes);
    munmap(c._plan,c._mapbytes);
    return fail(EINVAL);
}
int fg_batch_prepare(FGBatch *b,FGView v){return prepare(b,v,1);}
int fg_batch_prepare_mixed(FGBatch *b,FGView v){return prepare(b,v,2);}
int fg_batch_prepare_plain(FGBatch *b,FGView v){return prepare(b,v,0);}
/* q=floor(x*floor((2^64-1)/p)/2^64) misses floor(x/p) by <=1. */
static inline uint32_t reduce64(uint64_t x,uint32_t p,uint64_t inv){
#if defined(__SIZEOF_INT128__)
    uint64_t q=(uint64_t)(((__uint128_t)x*inv)>>64);
    uint64_t r=x-q*p;
    return (uint32_t)(r>=p?r-p:r);
#else
    (void)inv;
    return (uint32_t)(x%p);
#endif
}
static void scalar(const FGBatch *b,uint32_t p,uint32_t *out,size_t stride){
    const uint32_t *ids=b->_plan;
    const Step *t=(const Step *)(ids+b->outputs);
    const uint16_t *d=(const uint16_t *)(t+b->steps);
    uint32_t *w=b->_scratch;
    uint64_t inv=UINT64_MAX/p;
    for(size_t j=b->steps;j--;){
        Step s=t[j];uint32_t v;
        if(s.n==PLUS){
            uint64_t x=(uint64_t)w[s.a]+w[s.b];
            v=(uint32_t)(x>=p?x-p:x);
        }else if(s.n==TIMES){
            v=reduce64((uint64_t)w[s.a]*w[s.b],p,inv);
        }else if(s.n==IMM){
            v=reduce64(s.a,p,inv);
        }else{
            uint32_t count=s.n-RUN;
            const uint16_t *a=d+s.b;
            v=s.a==NONE?0:w[s.a];
            if(s.sh) v=reduce64(((uint64_t)v<<s.sh)+a[--count],p,inv);
            if(count&1) v=reduce64(((uint64_t)v<<16)+a[--count],p,inv);
            while(count){
                count-=2;
                v=reduce64(((uint64_t)v<<32)+((uint32_t)a[count+1]<<16)+a[count],p,inv);
            }
        }
        w[s.dst]=v;
    }
    for(size_t j=0;j<b->outputs;j++) out[j*stride]=w[ids[j]];
}

#ifdef IFMA
/* For 2 <= p < 2^32 and x < 2^52, one high-half multiply plus
   one conditional subtraction is exact, including even p. */
static inline TARGET __m512i reduce52(__m512i x,__m512i p,__m512i inv){
    __m512i q=_mm512_madd52hi_epu64(_mm512_setzero_si512(),x,inv);
    __m512i prod=_mm512_madd52lo_epu64(_mm512_setzero_si512(),q,p);
    __m512i r=_mm512_sub_epi64(x,prod);
    return _mm512_min_epu64(r,_mm512_sub_epi64(r,p));
}
/* For a full 64-bit intermediate reduce the top 52 bits first.
   Their provisional residue is below 2p, so the remaining dividend
   fits in 45 bits after restoring the low 12 bits. */
static inline TARGET __m512i reduce_vec(__m512i x,__m512i p,__m512i inv,int wide){
    if(wide){
        __m512i q=_mm512_madd52hi_epu64(_mm512_setzero_si512(),_mm512_srli_epi64(x,12),inv);
        __m512i prod=_mm512_madd52lo_epu64(_mm512_setzero_si512(),q,p);
        x=_mm512_sub_epi64(x,_mm512_slli_epi64(prod,12));
    }
    return reduce52(x,p,inv);
}
static inline TARGET __m512i term(__m512i acc,__m512i power,uint16_t digit){
    return _mm512_madd52lo_epu64(acc,power,_mm512_set1_epi64(digit));
}
/* At most 512 products < 2^48 each, or < 2^42 on the narrow path. */
static inline TARGET __m512i dot(const __m512i *power,const uint16_t *d,size_t k){
    __m512i x=_mm512_setzero_si512(),y=x,z=x,u=x;
    size_t i=0;
    for(;i+4<=k;i+=4){
        x=term(x,power[i],d[i]); y=term(y,power[i+1],d[i+1]);
        z=term(z,power[i+2],d[i+2]); u=term(u,power[i+3],d[i+3]);
    }
    x=_mm512_add_epi64(x,y); z=_mm512_add_epi64(z,u);
    for(;i<k;i++) x=term(x,power[i],d[i]);
    return _mm512_add_epi64(x,z);
}
static inline TARGET __attribute__((always_inline)) void kernel8(
        const FGBatch *b,const uint32_t *moduli,uint32_t *out,
        size_t stride,unsigned take,int wide){
    const uint32_t *ids=b->_plan;
    const Step *t=(const Step *)(ids+b->outputs);
    const uint16_t *d=(const uint16_t *)(t+b->steps);
    __m512i *w=b->_scratch;
    uint64_t ps[8],rs[8];
    for(unsigned i=0;i<8;i++){
        ps[i]=i<take?moduli[i]:2;
        rs[i]=((UINT64_C(1)<<52)-1)/ps[i];
    }
    const __m512i p=_mm512_loadu_si512(ps),inv=_mm512_loadu_si512(rs);
    const __m512i zero=_mm512_setzero_si512();
    __m512i power[CHUNK+1];
    power[0]=_mm512_set1_epi64(1);
    size_t max=b->max_digits>CHUNK?CHUNK:b->max_digits;
    for(size_t i=1;i<=max && i<=8;i++)
        power[i]=reduce52(_mm512_slli_epi64(power[i-1],16),p,inv);
    for(size_t i=9;i<=max;i++)
        power[i]=reduce_vec(_mm512_mul_epu32(power[i-8],power[8]),p,inv,wide);
    for(size_t j=b->steps;j--;){
        Step s=t[j]; __m512i v;
        if(s.n==PLUS){
            __m512i x=_mm512_add_epi64(w[s.a],w[s.b]);
            v=_mm512_min_epu64(x,_mm512_sub_epi64(x,p));
        }else if(s.n==TIMES){
            v=reduce_vec(_mm512_mul_epu32(w[s.a],w[s.b]),p,inv,wide);
        }else if(s.n==IMM){
            v=reduce52(_mm512_set1_epi64(s.a),p,inv);
        }else{
            size_t count=s.n-RUN;
            const uint16_t *a=d+s.b;
            v=s.a==NONE?zero:w[s.a];
            if(s.sh){
                __m512i z=_mm512_sllv_epi64(v,_mm512_set1_epi64(s.sh));
                v=reduce52(_mm512_add_epi64(z,_mm512_set1_epi64(a[--count])),p,inv);
            }
            int fresh=s.a==NONE;
            while(count){
                size_t k=count<CHUNK?count:CHUNK;
                count-=k;
                __m512i sum=reduce_vec(dot(power,a+count,k),p,inv,wide);
                if(fresh){v=sum;fresh=0;}
                else{
                    __m512i z=wide?_mm512_add_epi64(sum,_mm512_mul_epu32(v,power[k])):
                                     _mm512_madd52lo_epu64(sum,v,power[k]);
                    v=reduce_vec(z,p,inv,wide);
                }
            }
        }
        w[s.dst]=v;
    }
    for(size_t j=0;j<b->outputs;j++)
        _mm512_mask_cvtepi64_storeu_epi32(out+j*stride,(__mmask8)((1u<<take)-1),w[ids[j]]);
}
static TARGET void vector8(const FGBatch *b,const uint32_t *p,uint32_t *out,
                           size_t stride,unsigned take){
    for(unsigned i=0;i<take;i++) if(p[i]>(1u<<26)){
        kernel8(b,p,out,stride,take,1);return;
    }
    kernel8(b,p,out,stride,take,0);
}
#endif
int fg_batch_ifma(void){
#ifdef IFMA
    return !!(__builtin_cpu_supports("avx2") && __builtin_cpu_supports("avx512f")
               && __builtin_cpu_supports("avx512ifma"));
#else
    return 0;
#endif
}
int fg_batch_run(FGBatch *b,const uint32_t *p,size_t k,uint32_t *out,
                 size_t out_count,int mode){
    if(!b || !b->_plan || !b->_scratch || !k || !out || !p ||
       (mode!=FG_AUTO && mode!=FG_SCALAR)) return fail(EINVAL);
    if(k>SIZE_MAX/sizeof(*out)/b->outputs || out_count/k<b->outputs) return fail(EOVERFLOW);
    for(size_t i=0;i<k;i++) if(p[i]<2) return fail(EINVAL);
    b->scalar_moduli=b->vector_blocks=0;
    size_t i=0;
#ifdef IFMA
    int simd=mode==FG_AUTO && fg_batch_ifma();
#endif
    while(i<k){
#ifdef IFMA
        if(simd && k-i>=4){
            unsigned take=k-i>8?8:(unsigned)(k-i);
            vector8(b,p+i,out+i,k,take);
            i+=take;
            b->vector_blocks++;
            continue;
        }
#endif
        scalar(b,p[i],out+i,k);
        i++;b->scalar_moduli++;
    }
    return 0;
}
