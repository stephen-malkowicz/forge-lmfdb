#define FUZZ
#include "cover.c"
#include <math.h>
static uint64_t z=14321561;
static uint32_t rand32(void){
 z^=z<<13;z^=z>>7;z^=z<<17;return (uint32_t)(z>>9);
}
static int contains(I a,long double x){return a.l<=x*Q&&x*Q<=a.u;}
int main(void){
 Row rows[128];char mut[120];size_t k;
 const char *bad[]={"4294967296 0 1","1 1 1\n\n","1 -1 0","1 0 2","1 1 0 ","1 0","1 0 0\r\n"};
 for(size_t i=0;i<sizeof(bad)/sizeof(*bad);i++)
  assert(!parse(bad[i],bad[i]+strlen(bad[i]),2,rows,128,&k));
 for(int it=0;it<50000;it++){
  size_t len=rand32()%sizeof(mut);
  for(size_t i=0;i<len;i++)mut[i]=(char)rand32();
  if(it&1){
   memcpy(mut,"4294967295 1 1\n0 0 0\n",21);len=21;
   mut[rand32()%len]^=(char)(1u<<(rand32()&7));
  }
  if(parse(mut,mut+len,2,rows,128,&k)){
   size_t y;assert(parse(mut,mut+len,2,NULL,128,&y)&&k==y);
   for(size_t r=0;r<k;r++)assert(rows[r].i<2&&rows[r].j<2);
  }
 }
 for(int it=0;it<10000;it++){
  unsigned n=1+rand32()%12,a=rand32()%129;uint32_t ref[12][12];memset(ref,255,sizeof(ref));
  for(unsigned i=0;i<a;i++){
   unsigned h=rand32()%30,x=rand32()%n,y=rand32()%n;
   rows[i]=(Row){h,x,y};if(ref[x][y]>h)ref[x][y]=h;
  }
  size_t m=collapse(rows,a),nref=0;
  for(unsigned i=0;i<n;i++)for(unsigned j=0;j<n;j++)nref+=ref[i][j]!=UINT32_MAX;
  assert(m==nref);
  for(size_t i=0;i<m;i++){
   Row r=rows[i];assert(r.h==ref[r.i][r.j]);ref[r.i][r.j]=UINT32_MAX;
   if(i)assert(rows[i-1].h<=r.h);
  }
 }
 for(int i=0;i<20000;i++){
  uint32_t B=i==0?4:i==1?1u<<30:4+rand32()%((1u<<30)-3);
  uint32_t n=i<2?UINT32_MAX:rand32()|1,h=i<2?UINT32_MAX:rand32();
  uint64_t M=i<2?(uint64_t)n*n:1+((((uint64_t)rand32()<<32)|rand32())%((uint64_t)n*n));
  Prices p=prices(B,n);I t=term(p,h,M);
  long double l=log2l(B),u=log2l(l),b=-log2l(expl(1)*(1-logl(2))),L=B/l;
  long double r=(l-u+1+b)*(2*L*(1+u/l)-h)+log2l(M)-2*log2l(n);
  assert(contains(t,r));assert(contains(margin(p,t),r/L-2*(1+b)));
 }
 printf("50000 parser mutations, 10000 random catalogs, 20000 price comparisons passed. beta interval ");
 bounds(sub(divi(prices(9,21).C,num(2)),num(1)));putchar('\n');
}
