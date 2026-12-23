#include "state.h"
#include <inttypes.h>
enum{N=22568,L=2659,W=(L+63)/64,P=1800,TRIALS=256};
typedef __uint128_t V;
static uint8_t (*edges)[L];
static unsigned ids[L], back[N], count, price[N],deg[N],nb,order[N],key[N],p[P],n;
typedef struct{uint16_t n,x[32];} Set; typedef struct {Set a,b;} Label; static Label labels[N], perm[N];
static int verify;static void brute(const State *,int);
static void visit(const State *z,int t){
 if(verify){brute(z,t);return;}
 unsigned u=z->id[t+1];ENSURE(u<N);
 if(price[u]>(unsigned)t)price[u]=t;
 if(t<=7 && !back[u]){ENSURE(count<L);ids[count]=u;back[u]=++count;}
 for(int i=0;i<t+1;i++){
   unsigned v=z->id[i];ENSURE(back[v]);unsigned x=back[v]-1;
   if(edges[u][x]>t){if(edges[u][x]==9){deg[v]++;deg[u]++;nb++;}edges[u][x]=t;}
 }
}
static uint64_t seed=53753482;
static uint64_t rng(void){seed+=UINT64_C(0x9e3779b97f4a7c15);return mix64(seed);}
static unsigned uniform(unsigned k){uint64_t t=(UINT64_C(0)-k)%k,x;do x=rng();while(x<t);return x%k;}
static unsigned bits(V x){return x==BIG?129:x>>64?128-__builtin_clzll((uint64_t)(x>>64)):x?64-__builtin_clzll((uint64_t)x):0;}
static int cmp(const void *p1,const void *p2){
 unsigned u=*(const unsigned*)p1,v=*(const unsigned*)p2;
 return key[u]!=key[v]?(int)key[u]-(int)key[v]:(int)u-(int)v;
}
static int prime(unsigned v){for(unsigned k=2;k*k<=v;k++)if(!(v%k))return 0;return 1;}
typedef struct {uint16_t v; uint8_t h;} Edge;
static Edge *adj;
static unsigned start[N+1];
static uint8_t (*mat)[P],(*same)[P],(*ref)[P];
static void graph(void){
 edges=zeros(N,sizeof(*edges));memset(edges,9,N*sizeof(*edges));
 ids[count]=0;back[0]=++count;
 for(int i=1;i<N;i++)price[i]=9;
 run();ENSURE(nv==N && count==L && nb==537258);
 adj=zeros(nb,sizeof(*adj));unsigned a=0;
 for(unsigned i=0;i<N;i++){
  start[i]=a;
  for(unsigned j=0;j<L;j++)if(edges[i][j]<9)
    adj[a++]=(Edge){(uint16_t)ids[j],edges[i][j]};
  key[i]=price[i]*100000+bits(pool[i])*100+bits(deg[i]);order[i]=i;
 }
 ENSURE(a==nb);start[N]=a;
 clearbuf(edges,N,sizeof(*edges));
 qsort(order,N,sizeof(unsigned),cmp);
 mat=zeros(P,sizeof(*mat));same=zeros(P,sizeof(*same));ref=zeros(P,sizeof(*ref));
}
static void shuffle(void){
 memcpy(perm,labels,sizeof(labels));
 for(unsigned i=0,j;i<N;i=j){
  for(j=i+1;j<N&&key[order[j]]==key[order[i]];j++){}
  for(unsigned r=j;r>i+1;r--){
   unsigned u=order[r-1],v=order[i+uniform(r-i)];
   Label tmp=perm[u];perm[u]=perm[v];perm[v]=tmp;
  }
 }
}
static void append(Set *a,unsigned i){ENSURE(a->n<32);a->x[a->n++]=i;}
static void populate(unsigned B,int cross){
 n=0;memset(labels,0,sizeof(labels));
 for(unsigned v=(1u<<(B-1))+1;v<(1u<<B);v+=4)
  if(prime(v)&&(!cross||v%3==1)){ENSURE(n<P);p[n++]=v;}
 for(int i=0;i<N;i++)for(unsigned j=0;j<n;j++){
  uint64_t r=residue(pool[i],p[j]);
  if((r*r+1)%p[j]==0)append(&labels[i].a,j);
  if((r*r+(cross==2?p[j]-r:cross?r:0)+1)%p[j]==0)append(&labels[i].b,j);
 }
}
static inline void mark(uint8_t (*m)[P],const Set *a,const Set *b,unsigned h){
 for(unsigned i=0;i<a->n;i++)for(unsigned j=0;j<b->n;j++){
  uint8_t *z=&m[a->x[i]][b->x[j]];if(*z>h)*z=h;
 }
}
static void matrix(const Label *a,unsigned *out,int original){
 memset(mat,9,n*sizeof(*mat));
 if(original)memset(same,9,n*sizeof(*same));
 for(unsigned i=0;i<N;i++){
  if(!a[i].a.n&&!a[i].b.n)continue;
  if(original)mark(same,&a[i].a,&a[i].b,price[i]);
  mark(mat,&a[i].a,&a[i].b,price[i]);
  for(unsigned e=start[i];e<start[i+1];e++){
   unsigned v=adj[e].v,h=adj[e].h;
   mark(mat,&a[i].a,&a[v].b,h);mark(mat,&a[v].a,&a[i].b,h);
  }
 }
 memset(out,0,10*sizeof(unsigned));
 for(unsigned i=0;i<n;i++)for(unsigned j=0;j<n;j++){
  ++out[mat[i][j]];ENSURE(mat[i][j]<=same[i][j]);
 }
 for(int k=1;k<9;k++)out[k]+=out[k-1];
}
/* Independently union all wire pairs directly in every generated state. */
static void brute(const State *s,int t){
 for(int i=0;i<t+2;i++){
  Set *a=&labels[s->id[i]].a;if(!a->n)continue;
  for(int j=0;j<t+2;j++){
   Set *b=&labels[s->id[j]].b;
   for(unsigned k=0;k<a->n;k++)for(unsigned l=0;l<b->n;l++){
    uint8_t *r=&ref[a->x[k]][b->x[l]];if(*r>t)*r=t;
   }
  }
 }
}
static void audit(void){
 memset(ref,9,n*sizeof(*ref));verify=1;
 State z={.x={0,1},.id={0,1}};
 walk(&z,0);verify=0;
 ENSURE(!memcmp(ref,mat,n*sizeof(*ref)));
}
int main(int argc,char **argv){
 ENSURE(argc==2 || argc==3);
 int quick=argc==3 && !strcmp(argv[2],"quick");ENSURE(argc==2||quick);
 unsigned runs=quick?4:TRIALS;
 graph();
 puts("family,B,N,h,M,same,shuffle_sum,trials,low,high,at_least_actual");
 for(int cross=0;cross<=2;cross++)for(int B=9;B<=(quick?12:16);B++){
  populate(B,cross);unsigned obs[10],sm[10]={0};
  matrix(labels,obs,1);if(B==9||B==12)audit();
  if(!cross&&B==9)ENSURE(obs[8]==441);
  if(!cross&&B==12)ENSURE(obs[8]==3875);
  char name[512];int size=snprintf(name,sizeof(name),"%s/%s%d.txt",argv[1],cross==2?"sixth":cross?"mixed":"gauss",B);
  ENSURE(size>0 && (size_t)size<sizeof(name));
  FILE *f=fopen(name,"wx");ENSURE(f);
  for(unsigned i=0;i<n;i++)for(unsigned j=0;j<n;j++){
   sm[same[i][j]]++;
   if(mat[i][j]<=8)ENSURE(fprintf(f,"%u %u %u\n",mat[i][j],i,j)>0);
  }
  ENSURE(fclose(f)==0);
  uint64_t sum[9]={0};unsigned lo[9],hi[9]={0},ge[9]={0};
  for(int h=0;h<9;h++)lo[h]=UINT32_MAX;
  for(unsigned k=0;k<runs;k++){
   shuffle();unsigned x[10];matrix(perm,x,0);
   for(int h=0;h<9;h++){
    sum[h]+=x[h];ge[h]+=x[h]>=obs[h];
    if(lo[h]>x[h])lo[h]=x[h];
    if(hi[h]<x[h])hi[h]=x[h];
   }
  }
  for(int h=0;h<9;h++){
   if(h)sm[h]+=sm[h-1];
   printf("%s,%d,%u,%d,%u,%u,%" PRIu64 ",%u,%u,%u,%u\n",cross==2?"sixth":cross?"mixed":"gauss",B,n,h,obs[h],sm[h],sum[h],runs,lo[h],hi[h],ge[h]);
  }
  fflush(stdout);
 }
 release();clearbuf(adj,nb,sizeof(*adj));
 clearbuf(mat,P,sizeof(*mat));clearbuf(same,P,sizeof(*same));clearbuf(ref,P,sizeof(*ref));
}
