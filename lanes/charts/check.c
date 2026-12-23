/* Finite local lifting and carry tests for the chart note, GNU C11. */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#define REQUIRE(b) do { if (!(b)) { fprintf(stderr,"check failed at %d\n", __LINE__); abort(); } } while (0)
typedef __int128 I;
static uint64_t state=UINT64_C(0x48fb5ad71b50b);
static uint64_t rng(void) {
    state^=state<<13;
    state^=state>>7;
    return state^=state<<17;
}
static I power(int p,int n) {
    I r=1;
    while (n-->0) r*=p;
    return r;
}
static I rem(I n,I m) { I r=n%m; return r<0?r+m:r; }
static I quo(I n,I m) { return (n-rem(n,m))/m; }
static void carries(void) {
    for (int it=0;it<100000;it++) {
        I D=1+rng()%1000003;
        I x=(I)(rng()>>6)-((I)1<<57);
        I y=(I)(rng()>>6)-((I)1<<57);
        I u=quo(x,D),v=quo(y,D),a=rem(x,D),b=rem(y,D);
        REQUIRE(quo(x+y,D)==u+v+quo(a+b,D));
        REQUIRE(quo(x-y,D)==u-v+quo(a-b,D));
        REQUIRE(quo(x*y,D)==D*u*v+a*v+b*u+quo(a*b,D));
    }
}
typedef struct { I base,q,cross,self,constant; int d; } Row;
static I eval(const Row *r,I y,I z) {
    return y*y-r->base*r->base+r->q*(r->cross*z+r->self*y+r->constant);
}
static void exceptional(int p) {
    Row f[2];
    int K=2;
    for (int i=0;i<2;i++) {
        Row *r=&f[i];
        r->base=(p==2||rng()%2)?1:p;
        r->d=(p==2||r->base==p);
        K+=2*r->d;
        r->cross=1+(rng()%17);
        r->self=(I)(rng()%31)-15;
        r->constant=(I)(rng()%41)-20;
    }
    /* y_i^2-base_i^2 has derivative valuation d_i. Both high rows
       are perturbed by signed p^(2K+1), with squared denominators. */
    int E=2*K+1;
    I y[2]={f[0].base,f[1].base};
    for (int i=0;i<2;i++) f[i].q=(rng()%2?1:-1)*power(p,E);
    for(int t=1;K+t<2*E;t++){
        I next[2]={y[0],y[1]},unit=power(p,K+t);
        for(int i=0;i<2;i++){
            Row *r=&f[i];
            int precision=K+t+r->d;
            if(precision>=2*E) continue;
            I modulus=power(p,precision+1);
            int count=0;
            for(int digit=0;digit<p;digit++){
                I z=y[i]+unit*digit;
                if(eval(r,z,y[1-i])%modulus==0){next[i]=z;count++;}
            }
            REQUIRE(count==1);
        }
        y[0]=next[0];y[1]=next[1];
    }
    for(int i=0;i<2;i++){
        REQUIRE((y[i]-f[i].base)%power(p,K)==0);
        REQUIRE(eval(&f[i],y[i],y[1-i])%power(p,2*E)==0);
    }
}
/* Simultaneous square of -1 and -5 at a good prime. */
static int roots(int p,int a) {
    for(int i=0;i<p;i++) if((i*i+a)%p==0) return 1;
    return 0;
}
static int good(void) {
    int n=0;
    for (int p=3;p<5000;p+=2) {
        int prime=1;
        for(int j=2;j*j<=p;j++) if(p%j==0) prime=0;
        if(!prime||p==5)continue;
        int a=roots(p,1),b=roots(p,5);
        REQUIRE(a==(p%4==1));
        REQUIRE((a==b)==(p%5==1||p%5==4));
        n++;
    }
    return n;
}
int main(void) {
    carries();
    for(int t=0;t<1000;t++){exceptional(2);exceptional(3);exceptional(5);}
    printf("good_primes=%d coupled_lifts=3000 signed_carries=300000\n",good());
}
