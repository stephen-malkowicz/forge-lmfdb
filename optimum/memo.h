/* Independent searches share only the read-only base. Cache the next
   exact step on a per-field basis. A collision evicts an entry, never
   substitutes one residual or dictionary for another. */
#ifdef _OPENMP
#include <omp.h>
#endif
enum { CACHE_SIZE=8192 };
typedef struct {mpz_t value; Chunk step; unsigned ready;} CacheEntry;
static void extend_one(unsigned j){
    CacheEntry *cache=calloc(CACHE_SIZE,sizeof(*cache));
    assert(cache);
    mpz_t z;mpz_init(z);
    Chunk path[512];
    for(unsigned i=0;i<state_count[j];i++){
        Residual *s=&states[j][i];
        Option *o=&menu[j][s->cost];
        unsigned m=0,cost=0;
        mpz_set(z,s->z);
        while(mpz_cmp_ui(z,base)>0){
            /* At most one multiplication can be absorbed by the seed. */
            if(o->n && cost>o->n) break;
            unsigned hash=(unsigned)((uint64_t)mpz_get_ui(z)*UINT64_C(11400714819323198485)>>51);
            CacheEntry *entry=&cache[hash];
            if(!entry->ready){mpz_init(entry->value);entry->ready=1;}
            if(mpz_cmp(entry->value,z)){
                entry->step=choose_step(z);mpz_set(entry->value,z);
            }
            Chunk c=entry->step;
            assert(m<512);path[m++]=c;
            cost+=c.n+(c.addend!=0);
            mpz_sub_ui(z,z,c.addend);
            mpz_divexact_ui(z,z,c.product);
        }
        if(o->n && cost>o->n) continue;
        unsigned seed=mpz_get_ui(z);
        assert(seed && seed<=base && cost>0);
        cost-=seed==1;
        if(o->n && cost>=o->n) continue;
        assert(cost && cost<=512);
        unsigned n=0;
        while(m){
            Chunk c=path[--m];
            for(unsigned u=0;u<c.n;u++){
                if(seed==1) seed=c.fac[u];
                else {o->head[n++]=(Token){j,seed,c.fac[u],TIMES};seed=0;}
            }
            if(c.addend){o->head[n++]=(Token){j,seed,c.addend,PLUS};seed=0;}
        }
        assert(n==cost && !seed);
        o->n=n;memcpy(o->tail,s->suffix,s->cost*sizeof(Token));
    }
    for(unsigned i=0;i<CACHE_SIZE;i++) if(cache[i].ready) mpz_clear(cache[i].value);
    free(cache);mpz_clear(z);
}
static void extend_menu(unsigned r) {
    base=r;
#ifdef _OPENMP
    int threads=omp_get_max_threads();
    if(threads>FIELDS) threads=FIELDS;
#pragma omp parallel for num_threads(threads) schedule(dynamic,1)
#endif
    for(unsigned j=0;j<FIELDS;j++) extend_one(j);
}
