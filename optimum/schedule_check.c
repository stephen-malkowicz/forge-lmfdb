#include "schedule.h"
#include <stdio.h>
#include <string.h>
#undef NDEBUG
#include <assert.h>

static unsigned largest(unsigned x,unsigned y) {return x>y?x:y;}
static unsigned seed=0xbf762ad1;
static unsigned rng(void) {
    seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;
}
static void brute(void){
    uint32_t v[40]={0};
    Schedule s;
    for(int r=0;r<30000;r++) {
        unsigned n=rng()%40,d=rng()%9,k=rng()%20,w=rng()%13;
        for(unsigned i=1;i<=n;i++) v[i]=v[i-1]+(rng()%3==0);
        unsigned best=~0u,total=~0u;
        for(unsigned a=0;a<=n;a++) for(unsigned b=a;b<=n;b++)
            for(unsigned x=0;x<=d && x+v[a]<=w;x++)
                for(unsigned y=0;y<=d && y+v[b]<=w;y++) {
                    unsigned h=largest(a+d,largest(b-a+d-x,n-b+d-y+k));
                    unsigned cost=n+3*d-x-y+k;
                    if(h<best || (h==best && cost<total)) {best=h;total=cost;}
                }
        assert(!schedule3(n,v,d,k,w,&s));
        assert(s.total==total && s.h==best && s.a<=s.b && s.b<=n);
        assert(s.carry[0]+v[s.a]<=w && s.carry[1]+v[s.b]<=w);
    }
    assert(schedule3(1,NULL,0,0,1,&s)<0);
    v[0]=0;v[1]=2;assert(schedule3(1,v,0,0,1,&s)<0);
    v[1]=1;v[2]=0;assert(schedule3(2,v,1,2,4,&s)<0);
    assert(schedule3(UINT32_MAX,v,1,0,0,&s)<0);
    assert(schedule3(0,v,UINT32_MAX,0,0,&s)<0);
    assert(schedule3(0,v,0,0,0,NULL)<0);
}
static unsigned horner(unsigned n,unsigned r) {
    if(n<=r) return 0;
    return horner(n/r,r)+(n/r!=1)+(n%r!=0);
}
static void scalar(void){
    enum { MAX=8192 };
    unsigned dist[MAX+1];
    for(unsigned r=2;r<=128;r++) {
        memset(dist,0xff,sizeof dist);
        for(unsigned i=0;i<=r;i++) dist[i]=0;
        for(unsigned i=1;i<=MAX;i++){
            assert(horner(i,r)==dist[i]);
            for(unsigned j=1;j<=r && i+j<=MAX;j++)
                if(dist[i+j]>dist[i]+1) dist[i+j]=dist[i]+1;
            if(i*r<=MAX && dist[i*r]>dist[i]+1) dist[i*r]=dist[i]+1;
        }
    }
}
int main(void) {
    brute();scalar();
    puts("30000 exhaustive cut and retention controls, 1040384 fixed-radix shortest paths passed");
}
