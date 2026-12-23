/* Finite complete-state generator for DB65. The predicate and its coefficients
   belong to the verifier. A state contains only 0,1 and paid gate outputs.
   Implement visit(state,t) to read every reachable set of size t+2. */
#ifndef DB65_STATE_H
#define DB65_STATE_H
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <string.h>
#define ENSURE(x) do { if(!(x)) {fprintf(stderr,"%s:%d: failed %s\n",__FILE__,__LINE__,#x); abort();}}while(0)
#ifndef HMAX
#define HMAX 8
#endif
_Static_assert(HMAX>=5 && HMAX<=8, "Representation specific to at most eight gates");
typedef __uint128_t Uint;
#define BIG (~(Uint)0)
/* At gate 8 only, 2^128 is reachable. Represent it by 2^128-1, which cannot
   occur as a true value: both parents are <= 2^64, so every smaller product
   is <= 2^64*(2^64-1), and sums are <= 2^65. No parent uses the sentinel. */
static inline unsigned residue(Uint x,unsigned m){
  return x==BIG ? (unsigned)((BIG%m+1)%m):(unsigned)(x%m);
}
static inline Uint op(Uint x,Uint y,int mul){
  if(!mul) return x+y;
  if(x==((Uint)1<<64) && y==x) return BIG;
  return x*y;
}
static void *zeros(size_t n,size_t w){
  ENSURE(w && n<=SIZE_MAX/w);
  void *v=mmap(NULL,n*w,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
  ENSURE(v!=MAP_FAILED);
  return v;
}
static void clearbuf(void *p,size_t n,size_t w){ENSURE(!munmap(p,n*w));}
typedef struct {
   Uint x[HMAX+2];
   unsigned id[HMAX+2];
   unsigned a[HMAX+2], b[HMAX+2], mul[HMAX+2];
} State;
static void visit(const State *z,int t);
static uint64_t states[HMAX+1];
static uint64_t mix64(uint64_t x) {
  x^=x>>30;x*=UINT64_C(0xbf58476d1ce4e5b9);
  x^=x>>27;x*=UINT64_C(0x94d049bb133111eb);return x^(x>>31);
}
enum {MAXVAL=1<<18};
static Uint *pool;
static unsigned *table,nv;
static unsigned intern(Uint x) {
  unsigned i=mix64((uint64_t)x^mix64((uint64_t)(x>>64)))&(MAXVAL-1);
  while(table[i] && pool[table[i]-1]!=x) i=(i+1)&(MAXVAL-1);
  if(!table[i]){ENSURE(nv<MAXVAL-1);pool[nv]=x;table[i]=++nv;}
  return table[i]-1;
}
static void walk(State *z,int t){
  states[t]++;
  visit(z,t);
  if(t==HMAX) return;
  int ix=t+2;
  Uint seen[(HMAX+2)*(HMAX+2)]; int nn=0;
  for(int i=1;i<ix;i++)for(int j=1;j<=i;j++)for(int mul=0;mul<2;mul++){
    Uint x=op(z->x[i],z->x[j],mul);
    if(x<=z->x[ix-1]) continue;
    int k=0;while(k<nn && seen[k]!=x) k++;
    if(k<nn)continue;
    seen[nn++]=x;
    z->x[ix]=x;z->id[ix]=intern(x);
    z->a[ix]=i;z->b[ix]=j;z->mul[ix]=mul;
    walk(z,t+1);
  }
}
static void run(void){
  pool=zeros(MAXVAL,sizeof(Uint));table=zeros(MAXVAL,sizeof(unsigned));
  State z={.x={0,1}};
  z.id[0]=intern(0);z.id[1]=intern(1);
  walk(&z,0);
}
static void release(void){
  clearbuf(pool,MAXVAL,sizeof(Uint));clearbuf(table,MAXVAL,sizeof(unsigned));
}
#endif
