/* Outward rounded Q44 prices. 4 <= B <= 2^30, N and h <= 2^32-1. */
#include <assert.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
typedef __int128 wide;
#define Q ((wide)1<<44)
typedef struct {wide l,u;} I;
static wide down(wide a,wide b){assert(b>0);return a/b-(a%b<0);}
static wide up(wide a,wide b){return -down(-a,b);}
static I num(wide a){return (I){a*Q,a*Q};}
static I add(I a,I b){return (I){a.l+b.l,a.u+b.u};}
static I sub(I a,I b){return (I){a.l-b.u,a.u-b.l};}
static I mul(I a,I b){
 wide t[]={a.l*b.l,a.l*b.u,a.u*b.l,a.u*b.u},l=t[0],u=t[0];
 for(int i=1;i<4;i++){if(t[i]<l)l=t[i];if(t[i]>u)u=t[i];}
 return (I){down(l,Q),up(u,Q)};
}
static I divi(I a,I b){
 assert(b.l>0);
 return (I){down(a.l*Q,a.l<0?b.l:b.u),up(a.u*Q,a.u<0?b.u:b.l)};
}
static I series(I m){
 assert(m.l>=Q && m.u<=2*Q);
 I y=divi(sub(m,num(1)),add(m,num(1))),v=y,y2=mul(y,y),s=num(0);
 for(int k=1;k<37;k+=2){s=add(s,divi(v,num(k)));v=mul(v,y2);}
 s=add(s,s);s.u++;return s; /* tail <= 2*3^(-37)/(37*(1-1/9)) */
}
static I ln2i;
static I scalar_log(wide x){
 assert(x>0);
 int e=0;
 while(x<Q){x*=2;--e;}
 wide d=1;
 while(x>=2*Q*d){d*=2;++e;}
 I m={down(x,d),up(x,d)};
 return add(num(e),divi(series(m),ln2i));
}
static I lg(I x){return (I){scalar_log(x.l).l,scalar_log(x.u).u};}
typedef struct {I R,cap,L,C,den;} Prices;
static Prices prices(uint32_t B,uint32_t n){
 assert(B>=4 && B<=((uint32_t)1<<30) && n);
 ln2i=series(num(2));
 I lam=lg(num(B)),mu=lg(lam),L=divi(num(B),lam),D=divi(L,lam);
 I beta=sub(num(0),add(divi(num(1),ln2i),lg(sub(num(1),ln2i))));
 I r=add(sub(lam,mu),add(num(1),beta));
 I g=add(L,mul(mu,D));
 return (Prices){r,add(g,g),L,mul(num(2),add(num(1),beta)),mul(num(2),lg(num(n)))};
}
static I term(Prices p,uint32_t h,uint64_t M){
 assert(M);return add(mul(p.R,sub(p.cap,num(h))),sub(lg(num(M)),p.den));
}
static I margin(Prices p,I score){return sub(divi(score,p.L),p.C);}
static void decimal(wide x){
 if(x<0){putchar('-');x=-x;}
 printf("%" PRIu64 ".%08u",(uint64_t)(x/100000000),(unsigned)(x%100000000));
}
static void bounds(I x){
 decimal(down(x.l*100000000,Q));putchar(',');decimal(up(x.u*100000000,Q));
}
