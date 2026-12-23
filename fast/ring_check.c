/* Direct scalar differential test. Compare every site and all four states,
   including positions outside the saved grid and the periodic seam. */
#define main ring_cli
#include "ring_fast.c"
#undef main
#include <stdlib.h>

static uint64_t seed=UINT64_C(0x6a09e667f3bcc909);
static B random_state(void){
    seed^=seed<<13;seed^=seed>>7;seed^=seed<<17;
    return (B)(seed>>62);
}
static B s[WIDTH],next_s[WIDTH];
int main(void){
    __m512i *v=aligned_alloc(64,WIDTH+5*64);
    if(!v)return 2;
    B *bytes=(B *)v;
    for(int t=0;t<32;t++){
        B rule[64],*a=s,*b=next_s;
        for(unsigned k=0;k<64;k++)
            rule[k]=t<3?(B)((k>>(2*t))&3):random_state();
        for(int i=0;i<WIDTH;i++){
            a[i]=random_state();
            bytes[64*(i%STRIDE)+i/STRIDE]=encode(i%STRIDE,a[i]);
        }
        for(int block=0;block<3;block++){
            evolve(v,rule,4);
            for(int j=0;j<4;j++){
                for(int i=0;i<WIDTH;i++){
                    unsigned l=a[(i+WIDTH-1)%WIDTH],c=a[i],r=a[(i+1)%WIDTH];
                    b[i]=rule[16*l+4*c+r];
                }
                B *tmp=a;a=b;b=tmp;
            }
            for(int i=0;i<WIDTH;i++){
                if(bytes[64*(i%STRIDE)+i/STRIDE]!=encode(i%STRIDE,a[i])){
                    fprintf(stderr,"trial=%d block=%d mismatch at %d\n",t,block,i);
                    free(v);return 1;
                }
            }
        }
    }
    free(v);
    puts("32 full-ring scalar checks passed at steps 4, 8 and 12.");
    return 0;
}
