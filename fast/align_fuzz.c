/* Exercise exact arithmetic and sparse histogram rollback, including cells
   improved several times. Compiling this file includes the optimized source. */
#define main align_entry
#include "align_fast.c"
#undef main

static uint64_t fuzz_seed = UINT64_C(0x729c284835acd3e5);
static uint64_t word(void){
 fuzz_seed+=UINT64_C(0x9e3779b97f4a7c15);
 return mix64(fuzz_seed);
}
static void check_rem(void){
 for(unsigned k=2;k<=UINT16_MAX;k++){
  uint64_t inv=recip(k),end=UINT64_MAX-UINT64_MAX%k;
  uint64_t a[]={0,1,k-1,k,k+1,end-1,end,UINT64_MAX};
  for(unsigned j=0;j<sizeof(a)/sizeof(*a);j++)ENSURE(rem64(a[j],k,inv)==a[j]%k);
  for(unsigned j=0;j<32;j++){
   uint64_t x=word();unsigned r=rem64(x,k,inv);
   ENSURE(r==x%k);
   unsigned f=rem64(r*r+1,k,inv);
   ENSURE((f==0)==(((uint64_t)r*r+1)%k==0));
   ENSURE((f==r)==(((uint64_t)r*r+1+k-r)%k==0));
   ENSURE((f==k-r)==(((uint64_t)r*r+1+r)%k==0));
  }
 }
}
static void check_histogram(void){
 enum {SIDE=64,SIZE=SIDE*SIDE};
 static uint8_t ref[SIZE],cells[SIZE],original[SIZE];
 static unsigned changed[SIZE];
 same=original; mat=cells; dirty=changed;
 for(unsigned trial=0;trial<4096;trial++){
  n=1+word()%SIDE;
  unsigned out[10]={0},expected_count[10]={0};
  for(unsigned i=0;i<n*n;i++){
   same[i]=mat[i]=ref[i]=word()%10;
   out[same[i]]++;
  }
  for(unsigned j=0;j<32;j++){
   Set left={.n=word()%17},right={.n=word()%17};
   for(unsigned i=0;i<left.n;i++)left.x[i]=word()%n;
   for(unsigned i=0;i<right.n;i++)right.x[i]=word()%n;
   unsigned h=word()%9;
   mark(&left,&right,h,out);
   for(unsigned i=0;i<left.n;i++)for(unsigned k=0;k<right.n;k++){
    unsigned c=left.x[i]*n+right.x[k];
    if(h<ref[c])ref[c]=h;
   }
  }
  unsigned touched=0;
  for(unsigned i=0;i<n*n;i++){
   expected_count[ref[i]]++;
   touched+=same[i]!=ref[i];
  }
  ENSURE(touched==dirty_n);
  ENSURE(!memcmp(expected_count,out,sizeof(out))&&!memcmp(mat,ref,n*n));
  restore();
  ENSURE(!dirty_n&&!memcmp(mat,same,n*n));
 }
}
int main(void){
 check_rem();
 check_histogram();
 puts("Exact residues, predicate comparisons and histogram rollback passed");
 return 0;
}
