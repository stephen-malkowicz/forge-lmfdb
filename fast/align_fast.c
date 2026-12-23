/* Reproducible eight-gate alignment kernel. Include the original DB65 state.h.
   Same seed, strata, RNG stream, output files and CSV as lanes/alignment/align.c.
   Pass an empty output directory and optionally "quick". Set FORGE_TRACE=1
   for JSONL accounting on stderr. No process-wide cache or affinity changes. */
#include "state.h"
#include <inttypes.h>
#include <time.h>
#include <sys/resource.h>

enum { N=22568, L=2659, K=420, W=(L+63)/64, P=1800, TRIALS=256 };
_Static_assert(HMAX==8 && N<UINT16_MAX && P*P<INT32_MAX,"eight gates only");
typedef struct {uint16_t v,h;} Edge;
typedef struct {uint16_t a,b;} Counts;
static int trace;
static double start_time,graph_time,pop_time,audit_time,matrix_time,shuffle_time,export_time;
static uint64_t tries,visits,writes,emitted;
static double now(void){
 struct timespec t; ENSURE(!clock_gettime(CLOCK_MONOTONIC,&t));
 return t.tv_sec+1.e-9*t.tv_nsec;
}
static double tick(void){return trace?now():0.;}
static void finish(void){
 if(!trace)return;
 struct rusage ru;ENSURE(!getrusage(RUSAGE_SELF,&ru));
 fprintf(stderr,
  "{\"name\":\"align_fast\",\"wall_s\":%.6f,\"graph_s\":%.6f,\"population_s\":%.6f,"
  "\"audit_s\":%.6f,\"shuffle_s\":%.6f,\"matrix_s\":%.6f,\"export_s\":%.6f,"
  "\"maxrss_kib\":%ld,\"minor\":%ld,\"major\":%ld,\"shuffle_trials\":%"PRIu64","
  "\"matrix_trials_with_original\":%"PRIu64",\"dirty_cells\":%"PRIu64","
  "\"exported_pairs\":%"PRIu64",\"user_s\":%.6f,\"system_s\":%.6f}\n",
  now()-start_time,graph_time,pop_time,audit_time,shuffle_time,matrix_time,export_time,
  ru.ru_maxrss,ru.ru_minflt,ru.ru_majflt,tries,visits,writes,emitted,
  ru.ru_utime.tv_sec+1.e-6*ru.ru_utime.tv_usec,ru.ru_stime.tv_sec+1.e-6*ru.ru_stime.tv_usec);
}

static uint64_t (*exists)[W];
static uint8_t (*early)[K];
static unsigned ids[L], back[N], sub[N], count, count6, price[N], deg[N], nb;
static Edge *adj;
static unsigned start[N+1],group[N+1],groups,key[N];
static uint16_t order[N];
static int replay;
static void brute(const State *,int);
static void visit(const State *z,int t){
 if(replay){brute(z,t);return;}
 unsigned u=z->id[t+1]; ENSURE(u<N);
 if(price[u]>(unsigned)t)price[u]=t;
 if(t<=7 && !back[u]){ENSURE(count<L);ids[count]=u;back[u]=++count;}
 if(t<=6 && !sub[u]){ENSURE(count6<K);sub[u]=++count6;}
 for(int i=0;i<t+1;i++){
  unsigned v=z->id[i],x=back[v]-1;
  ENSURE(x<L);
  uint64_t bit=UINT64_C(1)<<(x%64), *word=&exists[u][x/64];
  if(!(*word&bit)){*word|=bit;deg[v]++;deg[u]++;nb++;}
  if(t<=7){
   ENSURE(sub[v]);
   uint8_t *c=&early[back[u]-1][sub[v]-1];
   if(!*c || *c>t+1)*c=(uint8_t)(t+1);
  }
 }
}
static unsigned bits(Uint x){
 return x==BIG?129:x>>64?128-__builtin_clzll((uint64_t)(x>>64)):
         x?64-__builtin_clzll((uint64_t)x):0;
}
static int cmp(const void *a,const void *b){
 unsigned u=*(const uint16_t*)a,v=*(const uint16_t*)b;
 return key[u]!=key[v]?(int)key[u]-(int)key[v]:(int)u-(int)v;
}
static void graph(void){
 exists=zeros(N,sizeof(*exists));early=zeros(L,sizeof(*early));
 ids[0]=0;back[0]=++count;sub[0]=++count6;
 for(int i=1;i<N;i++)price[i]=9;
 run(); ENSURE(nv==N && count==L && count6==K && nb==537258);
 adj=zeros(nb,sizeof(*adj));unsigned a=0;
 for(unsigned i=0;i<N;i++){
  start[i]=a;
  for(unsigned w=0;w<W;w++)for(uint64_t mask=exists[i][w];mask;mask&=mask-1){
   unsigned j=ids[64*w+__builtin_ctzll(mask)];
   unsigned b=back[i]&&sub[j]?early[back[i]-1][sub[j]-1]:0;
   adj[a++]=(Edge){(uint16_t)j,(uint16_t)(b?b-1:8)};
  }
  key[i]=price[i]*100000+bits(pool[i])*100+bits(deg[i]);order[i]=i;
 }
 ENSURE(a==nb);start[N]=a;
 clearbuf(exists,N,sizeof(*exists));clearbuf(early,L,sizeof(*early));
 qsort(order,N,sizeof(*order),cmp);
 for(int i=0;i<N;i++)if(!i||key[order[i]]!=key[order[i-1]])group[groups++]=i;
 group[groups]=N;
}

/* For k > 1 and a 64-bit word x, floor(x * floor(2^64/k) / 2^64)
   underestimates the quotient by at most one. Use one correction. */
static uint64_t recip(unsigned k){return (uint64_t)(((Uint)1<<64)/k);}
static inline unsigned rem64(uint64_t x,unsigned k,uint64_t inverse){
 uint64_t q=(uint64_t)(((Uint)x*inverse)>>64);
 unsigned r=(unsigned)(x-q*k); /* k <= 65535 */
 return r>=k?r-k:r;
}
/* Compare (r^2+1) mod p with 0, p-r and r. All moduli are below 2^16,
   so the square plus one fits in uint32_t. Keep the reference 128-bit
   residue function for wide scalars and the sentinel for 2^128. */
typedef struct {uint16_t n,x[32];} Set;
typedef struct {Set a,b;} Label;
static Label *labels;
enum{BATCH=16};static uint16_t permuted[BATCH][N],identity[N];
static unsigned n;
static int prime(unsigned v){
 for(unsigned k=2;k*k<=v;k++)if(!(v%k))return 0;
 return 1;
}
static void append(Set *a,unsigned i){ENSURE(a->n<32);a->x[a->n++]=i;}
static void populate(unsigned B,int cross){
 unsigned p[P]; uint64_t inverse[P]; n=0;
 for(unsigned v=(1u<<(B-1))+1;v<(1u<<B);v+=4)
  if(prime(v)&&(!cross||v%3==1)){ENSURE(n<P);inverse[n]=recip(v);p[n++]=v;}
 for(int i=0;i<N;i++){
  Label *a=&labels[i];a->a.n=a->b.n=0;
  Uint x=pool[i];
  for(unsigned j=0;j<n;j++){
   unsigned q=p[j],r=x<=UINT64_MAX?rem64((uint64_t)x,q,inverse[j]):residue(x,q);
   unsigned f=rem64(r*r+1,q,inverse[j]);
   if(!f)append(&a->a,j);
   if(cross&&f==(cross==2?r:q-r))append(&a->b,j);
  }
  if(!cross)a->b=a->a;
  identity[i]=(a->a.n||a->b.n)?(uint16_t)(i+1):0;
 }
}
/* Differential oracle, direct enumeration of every pair of wire supports.
   The six audited populations have <=127 primes. Iterate the DFS once and
   update all six bitset products. No compressed graph, permutation or sparse
   histogram participates in the direct check. */
enum {R=6,M=128};
typedef struct {Uint a,b;} Both;
static Both (*support)[R],path[9][R];
static Uint expected[R][9][M],actual[R][9][M];
static unsigned audits,audit_n[R];
static uint8_t *mat,*same;
static unsigned *dirty,dirty_n;
static Uint maskof(Set *s){
 Uint r=0;for(int i=0;i<s->n;i++)r|=(Uint)1<<s->x[i];return r;
}
static void prepare_audit(void){
 ENSURE(audits<R&&n<=M);
 int a=audits++;audit_n[a]=n;
 for(unsigned i=0;i<N;i++)support[i][a]=(Both){maskof(&labels[i].a),maskof(&labels[i].b)};
 for(unsigned i=0;i<n;i++)for(unsigned j=0;j<n;j++){
  unsigned h=mat[i*n+j];if(h<9)expected[a][h][i]|=(Uint)1<<j;
 }
}
static void brute(const State *s,int t){
 unsigned u=s->id[t+1];ENSURE(u<N);
 for(unsigned a=0;a<R;a++){
  Both x=support[u][a];
  if(t){x.a|=path[t-1][a].a;x.b|=path[t-1][a].b;}
  else {x.a|=support[0][a].a;x.b|=support[0][a].b;}
  path[t][a]=x;
  if(!x.b)continue;
  for(Uint q=x.a;q;q&=q-1){
   unsigned i=(uint64_t)q?__builtin_ctzll((uint64_t)q):
                           64+__builtin_ctzll((uint64_t)(q>>64));
   actual[a][t][i]|=x.b;
  }
 }
}
static void audit(void){
 ENSURE(audits==R);replay=1;
 State z={.x={0,1},.id={0,1}};
 walk(&z,0);replay=0;
 for(unsigned a=0;a<R;a++)for(unsigned i=0;i<audit_n[a];i++){
  Uint want=0,got=0;
  for(unsigned h=0;h<9;h++){
   want|=expected[a][h][i];got|=actual[a][h][i];ENSURE(want==got);
  }
 }
}

/* Preserve the original shuffle bit for bit. For k>1, floor(2^64/k) times a
   64-bit word divided by 2^64 underestimates its quotient by at most 1. */
static uint64_t seed=53753482, reciprocal[N+1],threshold[N+1];
static unsigned uniform(unsigned k){
 uint64_t x;
 do {seed+=UINT64_C(0x9e3779b97f4a7c15);x=mix64(seed);}while(x<threshold[k]);
 return rem64(x,k,reciprocal[k]);
}
static void shuffle(uint16_t *perm){
 memcpy(perm,identity,sizeof(identity));
 for(unsigned g=0;g<groups;g++){
  unsigned i=group[g],j=group[g+1];
  for(unsigned r=j;r>i+1;r--){
   unsigned u=order[r-1],v=order[i+uniform(r-i)];
   uint16_t tmp=perm[u];perm[u]=perm[v];perm[v]=tmp;
  }
 }
}

/* Since a stratum fixes the scalar price, every same-wire minimum is
   invariant. Start each trial from those minima and revert only touched
   entries. The tenth histogram bucket counts misses. */
static unsigned baseline[10];
static void init_base(void){
 memset(same,9,n*n);memset(baseline,0,sizeof(baseline));
 for(unsigned i=0;i<N;i++){
  const Label *a=&labels[i];
  for(unsigned j=0;j<a->a.n;j++)for(unsigned k=0;k<a->b.n;k++){
   uint8_t *cell=&same[a->a.x[j]*n+a->b.x[k]];
   if(*cell>price[i])*cell=price[i];
  }
 }
 for(unsigned i=0;i<n*n;i++)baseline[same[i]]++;
 memcpy(mat,same,n*n);dirty_n=0;
}
static inline void mark(const Set *a,const Set *b,unsigned h,unsigned *out){
 if(!a->n||!b->n)return;
 for(unsigned i=0;i<a->n;i++){
  unsigned offset=a->x[i]*n;
  for(unsigned j=0;j<b->n;j++){
   unsigned cell=offset+b->x[j],old=mat[cell];
   if(old>h){
    if(old==same[cell])dirty[dirty_n++]=cell;
    mat[cell]=h;out[old]--;out[h]++;
   }
  }
 }
}
/* A permutation may change a vertex's role only within its stratum. Keep
   each edge if either orientation can have complementary support. */
static Edge *screened;static unsigned first[N+1];
static void screen(void){
 unsigned roles[N],a=0;
 for(unsigned g=0;g<groups;g++){
  unsigned x=0;
  for(unsigned i=group[g];i<group[g+1];i++){
   Label *l=labels+order[i];x|=(l->a.n!=0)+2u*(l->b.n!=0);
  }
  for(unsigned i=group[g];i<group[g+1];i++)roles[order[i]]=x;
 }
 for(unsigned i=0;i<N;i++){
  first[i]=a;
  unsigned mask=((roles[i]&1)<<1)|(roles[i]>>1);
  if(mask)for(unsigned e=start[i];e<start[i+1];e++)if(roles[adj[e].v]&mask)screened[a++]=adj[e];
 }
 first[N]=a;
}
static void matrix(const uint16_t *index,unsigned *out){
 memcpy(out,baseline,sizeof(baseline));visits++;
 for(unsigned i=0;i<N;i++)if(index[i]){
  const Label *u=labels+index[i]-1;
  for(unsigned e=first[i];e<first[i+1];e++){
   unsigned j=index[screened[e].v];if(!j)continue;
   const Label *v=labels+j-1;
   mark(&u->a,&v->b,screened[e].h,out);mark(&v->a,&u->b,screened[e].h,out);
  }
 }
 for(int i=1;i<9;i++)out[i]+=out[i-1];
 ENSURE(out[8]+out[9]==n*n);
}
static void restore(void){
 writes+=dirty_n;
 for(unsigned i=0;i<dirty_n;i++){unsigned k=dirty[i];mat[k]=same[k];}
 dirty_n=0;
}
static void report(const char *dir,int cross,unsigned B,unsigned runs){
 static const char *const name[]={"gauss","mixed","sixth"};
 unsigned obs[10];double t=tick();
 populate(B,cross);pop_time+=tick()-t;
 t=tick();init_base();screen();matrix(identity,obs);matrix_time+=tick()-t;
 if(B==9||B==12){t=tick();prepare_audit();audit_time+=tick()-t;}
 if(!cross&&B==9)ENSURE(obs[8]==441);
 if(!cross&&B==12)ENSURE(obs[8]==3875);
 t=tick();
 char file[512];int size=snprintf(file,sizeof(file),"%s/%s%u.txt",dir,name[cross],B);
 ENSURE(size>0 && (size_t)size<sizeof(file));
 FILE *f=fopen(file,"wx");ENSURE(f);
 for(unsigned i=0;i<n;i++)for(unsigned j=0;j<n;j++){
  unsigned c=mat[i*n+j];
  if(c<=8)ENSURE(fprintf(f,"%u %u %u\n",c,i,j)>0);
 }
 ENSURE(fclose(f)==0);emitted+=obs[8];export_time+=tick()-t;
 restore();
 uint64_t sum[9]={0};unsigned lo[9],hi[9]={0},ge[9]={0};
 for(int h=0;h<9;h++)lo[h]=UINT32_MAX;
 for(unsigned off=0;off<runs;off+=BATCH){
  unsigned cnt=runs-off<BATCH?runs-off:BATCH;
  t=tick();for(unsigned k=0;k<cnt;k++)shuffle(permuted[k]);shuffle_time+=tick()-t;tries+=cnt;
  t=tick();
  for(unsigned k=0;k<cnt;k++){
   unsigned x[10];matrix(permuted[k],x);restore();
   for(int h=0;h<9;h++){
    sum[h]+=x[h];ge[h]+=x[h]>=obs[h];
    if(lo[h]>x[h])lo[h]=x[h];
    if(hi[h]<x[h])hi[h]=x[h];
   }
  }
  matrix_time+=tick()-t;
 }
 unsigned sm=0;
 for(int h=0;h<9;h++){
  sm+=baseline[h];
  ENSURE(printf("%s,%u,%u,%d,%u,%u,%" PRIu64 ",%u,%u,%u,%u\n",
          name[cross],B,n,h,obs[h],sm,sum[h],runs,lo[h],hi[h],ge[h])>0);
 }
 ENSURE(!fflush(stdout));
}
int main(int argc,char **argv){
 ENSURE(argc==2||argc==3);
 int quick=argc==3&&!strcmp(argv[2],"quick");ENSURE(argc==2||quick);
 const char *env=getenv("FORGE_TRACE");trace=env&&!strcmp(env,"1");
 start_time=tick();graph();graph_time=tick()-start_time;
 screened=zeros(nb,sizeof(*screened));support=zeros(N,sizeof(*support));labels=zeros(N,sizeof(*labels));
 mat=zeros(P*P,sizeof(*mat));same=zeros(P*P,sizeof(*same));dirty=zeros(P*P,sizeof(*dirty));
 for(unsigned k=2;k<=N;k++){
  reciprocal[k]=recip(k);threshold[k]=(UINT64_C(0)-k)%k;
 }
 puts("family,B,N,h,M,same,shuffle_sum,trials,low,high,at_least_actual");
 for(int cross=0;cross<=2;cross++)for(unsigned B=9;B<=(quick?12:16);B++)
  report(argv[1],cross,B,quick?4:TRIALS);
 double t=tick();audit();audit_time+=tick()-t;
 release();clearbuf(screened,nb,sizeof(*screened));clearbuf(adj,nb,sizeof(*adj));clearbuf(support,N,sizeof(*support));
 clearbuf(labels,N,sizeof(*labels));clearbuf(mat,P*P,sizeof(*mat));
 clearbuf(same,P*P,sizeof(*same));clearbuf(dirty,P*P,sizeof(*dirty));
 finish();return 0;
}
