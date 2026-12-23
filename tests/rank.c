#include "../src/probe.c"
#undef NDEBUG
#include <assert.h>
#include <stdlib.h>
static unsigned reference(const uint64_t *x, unsigned n, int f) {
  unsigned r=0;
  int a[64][64];
  for(unsigned i=0;i<n;i++)for(unsigned j=0;j<n;j++)a[i][j]=(int)((x[i]>>j)&1);
  for(unsigned j=0;j<n;j++) {
    unsigned k=r; while(k<n&&!a[k][j])k++;
    if(k==n)continue;
    for(unsigned c=0;c<n;c++) {int b=a[k][c];a[k][c]=a[r][c];a[r][c]=b;}
    int inv=a[r][j]; for(unsigned c=0;c<n;c++)a[r][c]=a[r][c]*inv%f;
    for(unsigned i=r+1;i<n;i++) {
      int b=a[i][j]; if(!b)continue;
      for(unsigned c=0;c<n;c++)a[i][c]=(a[i][c]+f*f-b*a[r][c])%f;
    }
    r++;
  }
  return r;
}
static void check(const uint64_t *x, unsigned n){
  uint64_t b2[64]={0};
  Ternary b3[64]={0};
  unsigned r2=0, r3=0;
  for(unsigned i=0;i<n;i++){r2+=insert2(b2,x[i]);r3+=insert3(b3,x[i]);}
  assert(r2==reference(x,n,2)); assert(r3==reference(x,n,3));
}
int main(void) {
  uint64_t x[64];
  for(unsigned i=0;i<65536;i++) {
    for (unsigned j=0;j<4;j++) x[j]=(i>>(4*j))&15;
    check(x,4);
  }
  srand(42);
  for(unsigned k=0;k<1000;k++) {
    for(unsigned j=0;j<64;j++)x[j]=((uint64_t)rand()<<33)^((uint64_t)rand()<<2)^((uint64_t)rand()&3);
    check(x,64);
  }
  puts("verified 65536 binary 4x4 + 1000 binary 64x64 support matrices against independent scalar references in both fields");
}
