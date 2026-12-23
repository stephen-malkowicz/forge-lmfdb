#include "schedule.h"
#include <stddef.h>
#include <errno.h>

static uint32_t least(uint32_t a,uint32_t b) {return a<b?a:b;}
static uint32_t most(uint32_t a,uint32_t b) {return a>b?a:b;}
static int invalid(void) {errno=EINVAL;return -1;}
static uint32_t saved(uint32_t t,const uint32_t *live,uint32_t w,uint32_t d) {
    return least(d,w-live[t]);
}
int schedule3(uint32_t n,const uint32_t *live,uint32_t d,uint32_t k,
              uint32_t w,Schedule *out) {
    if(!out || !live || (uint64_t)n+3ULL*d+k>(1U<<30) || live[0]) return invalid();
    const uint64_t bound=(uint64_t)n+3ULL*d+k;
    uint32_t last=0;
    for(uint32_t t=1;t<=n;t++) {
        if(live[t]-live[t-1]>1) return invalid();
        if(live[t]<=w) last=t;
    }
    /* k + saved(k) is nondecreasing in the progress k. */
    uint32_t low=most(d,(uint32_t)((bound-2*least(w,d)+2)/3)),high=(uint32_t)bound;
    while(low<high) {
        uint32_t h=low+(high-low)/2;
        uint32_t a=least(last,h-d);
        uint32_t b=least(last,a+(h-d)+saved(a,live,w,d));
        if(n-b+k+d-saved(b,live,w,d)<=h) high=h;
        else low=h+1;
    }
    /* For a fixed cap choose the earliest possible b for stage 3.
       Then find the earliest a that can reach that b. */
    uint32_t h=low,lo=0,hi=last;
    while(lo<hi) {
        uint32_t m=(lo+hi)/2;
        if(n-m+k+d-saved(m,live,w,d)<=h) hi=m;
        else lo=m+1;
    }
    uint32_t b=lo;
    lo=0;hi=b;
    while(lo<hi) {
        uint32_t m=(lo+hi)/2;
        if(b-m+d-saved(m,live,w,d)<=h) hi=m;
        else lo=m+1;
    }
    uint32_t a=lo,sa=saved(a,live,w,d),sb=saved(b,live,w,d);
    if(a+d>h || b-a+d-sa>h || n-b+k+d-sb>h) return invalid();
    *out=(Schedule){a,b,h,(uint32_t)bound-sa-sb,{sa,sb}};
    return 0;
}
