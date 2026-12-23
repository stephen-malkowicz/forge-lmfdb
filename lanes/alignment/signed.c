/* B=12. Compare sign reversal, raw-pointer swap and signed difference cost. */
#include "state.h"
#include <inttypes.h>
enum {P=62,N=22568,H=1<<20};
typedef struct {uint64_t a,b,c,negB,negC;} Mask;
static struct Entry {unsigned key;Mask m;} *cache;
static unsigned p[P],mod[N][P],known[N],used;
static Mask path[9],raw[9];
static uint64_t rows[4][9][P];
static void init(unsigned v){
 if(known[v])return;
 for(int j=0;j<P;j++)mod[v][j]=residue(pool[v],p[j]);
 known[v]=1;
}
static Mask test(unsigned u,unsigned v){
 unsigned key=u*N+v;ENSURE(key);
 unsigned index=mix64(key)&(H-1);
 while(cache[index].key && cache[index].key!=key)index=(index+1)&(H-1);
 struct Entry *e=cache+index;
 if(!e->key){
  e->key=key;ENSURE(++used<H);
  for(int j=0;j<P;j++){
   unsigned x=(mod[u][j]+p[j]-mod[v][j])%p[j],y=(p[j]-x)%p[j];
   uint64_t bit=UINT64_C(1)<<j;
   if((x*x+1)%p[j]==0)e->m.a|=bit;
   if((x*x+1+x)%p[j]==0)e->m.b|=bit;
   if((x*x+1+p[j]-x)%p[j]==0)e->m.c|=bit;
   if((y*y+1+y)%p[j]==0)e->m.negB|=bit;
   if((y*y+1+p[j]-y)%p[j]==0)e->m.negC|=bit;
  }
  ENSURE(e->m.b==e->m.negC && e->m.c==e->m.negB);
 }
 return e->m;
}
static void cover(int lane,int t,uint64_t x,uint64_t y){
 while(x){rows[lane][t][__builtin_ctzll(x)]|=y;x&=x-1;}
}
static void visit(const State *s,int t){
 unsigned u=s->id[t+1];ENSURE(u<N);init(u);
 if(t){path[t]=path[t-1];raw[t]=raw[t-1];}
 for(int i=0;i<t+1;i++){
  Mask a=test(u,s->id[i]);
  path[t].a|=a.a;path[t].b|=a.b|a.negB;path[t].c|=a.c|a.negC;
  if(i==0){raw[t].a|=a.a;raw[t].b|=a.b;raw[t].c|=a.c;}
 }
 cover(0,t,raw[t].a,raw[t].b);cover(1,t,raw[t].a,raw[t].c);
 cover(2,t,path[t].a,path[t].b);cover(3,t,path[t].a,path[t].c);
}
int main(void){
 int n=0;
 for(unsigned x=2049;x<4096;x++)if(x%12==1){
  unsigned j=2;while(j*j<=x&&x%j)j++;
  if(j*j>x){ENSURE(n<P);p[n++]=x;}
 }
 ENSURE(n==P);cache=zeros(H,sizeof(*cache));run();ENSURE(nv==N&&used==537258);
 puts("h,natural_phi3,natural_phi6,intersection,signed_phi3,signed_phi6");
 for(int t=0;t<=8;t++){
  int cnt[4]={0},both=0;
  for(int i=0;i<P;i++){
   for(int k=0;k<4;k++){
    if(t)rows[k][t][i]|=rows[k][t-1][i];
    cnt[k]+=__builtin_popcountll(rows[k][t][i]);
   }
   ENSURE(rows[2][t][i]==rows[3][t][i]);
   if(t)ENSURE(!(rows[0][t-1][i]&~rows[1][t][i]));
   both+=__builtin_popcountll(rows[0][t][i]&rows[1][t][i]);
  }
  printf("%d,%d,%d,%d,%d,%d\n",t,cnt[0],cnt[1],both,cnt[2],cnt[3]);
 }
 release();clearbuf(cache,H,sizeof(*cache));
}
