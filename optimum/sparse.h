/* Optimize all orders of a fixed nine-chain menu and a cut inside
   any one chain. Count a mandatory entry once per stage unless kept.
   Find the minimum in this relaxation, then synthesize both tables. */
typedef __uint128_t Dict;
enum { ALL=(1u<<FIELDS)-1 };
static unsigned pop(Dict u) {
    return __builtin_popcountll((uint64_t)u)+__builtin_popcountll((uint64_t)(u>>64));
}
static Dict member(unsigned u) {
    assert(u<=128);
    return u<2 ? 0 : (Dict)1<<(u-2);
}
static Dict inputs0(Token x) {return member(x.start)|member(x.rhs);}
typedef struct {
    unsigned h,total,r,stop,cost,carry,body;
    Dict d[2];
    Token seq[MAX_STEPS],suffix[NUMC];
} Winner;
static void propose(Winner *best,unsigned r,unsigned t,unsigned mask,unsigned mid,
                    unsigned at,unsigned stop,unsigned keep,Dict d1,Dict d2,
                    unsigned h,unsigned total,const Token *late,const unsigned *off) {
    *best=(Winner){.h=h,.total=total,.r=r,.body=amount,.stop=stop,
                    .cost=t,.carry=keep,.d={d1,d2}};
    unsigned n=0;
    for(unsigned stage=0;stage<2;stage++) {
        if(stage) {
            assert(n==stop);
            for(unsigned i=off[mid]+at;i<off[mid+1];i++) best->seq[n++]=stream[i];
        }
        for(unsigned j=0;j<FIELDS;j++) if(j!=mid && ((mask>>j)&1)!=stage) {
            for(unsigned i=off[j];i<off[j+1];i++) best->seq[n++]=stream[i];
        }
        if(!stage) for(unsigned i=0;i<at;i++) best->seq[n++]=stream[off[mid]+i];
    }
    assert(n==amount);memcpy(best->suffix,late,t*sizeof(Token));
}
static uint64_t evaluated,arrangements,lists;
static void place(Winner *best,unsigned r,unsigned t,unsigned k3) {
    Token late[NUMC];
    assert(restore(t,late)==t);
    unsigned off[FIELDS+1]={0};
    Dict uni[ALL+1]={0},pre[513],post[513];
    unsigned size[ALL+1]={0};
    const Dict low=127; /* 2..8 */
    for(unsigned j=0;j<FIELDS;j++){
        unsigned end=off[j]+1;
        while(end<amount && stream[end].start==0) end++;
        off[j+1]=end;
        assert(end-off[j]<=512);
        size[1u<<j]=end-off[j];
        for(unsigned i=off[j];i<end;i++) uni[1u<<j]|=inputs0(stream[i]);
    }
    assert(off[FIELDS]==amount);
    for(unsigned u=1;u<=ALL;u++){
        unsigned bit0=u&-u;
        uni[u]=uni[u^bit0]|uni[bit0];size[u]=size[u^bit0]+size[bit0];
    }
    lists++;
    arrangements+=(uint64_t)amount*(1u<<(FIELDS-1));
    if(k3+t>best->h || amount+pop(uni[ALL]|low)>2*best->h) return;
    for(unsigned j=0;j<FIELDS;j++){
        unsigned m=1u<<j,n=size[m];
        pre[0]=post[n]=low;
        for(unsigned i=0;i<n;i++) pre[i+1]=pre[i]|inputs0(stream[off[j]+i]);
        for(unsigned i=n;i;i--) post[i-1]=post[i]|inputs0(stream[off[j]+i-1]);
        for(unsigned mask=ALL^m;;mask=(mask-1)&(ALL^m)) {
            unsigned other=ALL^m^mask;
            unsigned free0=15-__builtin_popcount(mask);
            unsigned p=size[mask],q=size[other];
            Dict u=uni[mask],v=uni[other];
            unsigned left=p+pop(u|low),right=q+pop(v|low);
            if(left<best->h && right<=best->h+free0 &&
               left+right+n<=2*best->h+free0){
                unsigned a=right+n>best->h+free0?right+n-best->h-free0:1;
                for(;a<=n && left+a<=best->h;a++){
                    Dict d1=u|pre[a],d2=v|post[a];
                    unsigned one0=p+a+pop(d1);
                    if(one0>best->h) break;
                    unsigned keep=clip(free0,pop(d1&d2));
                    unsigned two0=q+n-a+pop(d2)-keep;
                    unsigned h=max0(one0,max0(two0,k3+t));
                    unsigned total=one0+two0+k3+t;
                    evaluated++;
                    if(h<best->h || (h==best->h && total<best->total))
                        propose(best,r,t,mask,j,a,p+a,keep,d1,d2,h,total,late,off);
                }
            }
            if(!mask) break;
        }
    }
}
static void sparse_table(Dict required,Dict carry) {
    Dict have=carry;
    for(unsigned i=2;i<=128;i++) if((required&member(i)) && !(carry&member(i))) {
        unsigned j;
        for(j=1;j<=i/2;j++) if((j==1 || (have&member(j))) &&
                           (i-j==1 || (have&member(i-j)))) break;
        if(j>i/2){
            for(j=2;j<=i/2;j++) if(i%j==0 && (have&member(j)) && (have&member(i/j))) break;
            if(j>i/2) fprintf(stderr,"unrealized entry %u after %u gates\n",i,len);
            assert(j<=i/2);table0[i]=put(table0[j],table0[i/j],TIMES);have|=member(i);continue;
        }
        table0[i]=put(table0[j],table0[i-j],PLUS);have|=member(i);
    }
    assert((required&have)==required);
}
static void sparse_body(const Winner *best,unsigned start,unsigned end) {
    for(unsigned i=start;i<end;i++) {
        Token v=best->seq[i];
        ID l=v.start?table0[v.start]:wire[v.field];assert(l);
        wire[v.field]=put(l,table0[v.rhs],v.op);
    }
}
#include "joint.h"
static void sparse_run(int output,int joint){
    const unsigned width=16;
    static Winner ans={.h=1024,.total=MAX_STEPS};
    if(joint) ans.h=391;
    (void)tail_cost(8);len=7+FIELDS;
    unsigned k3=opt_kernel();uint64_t t0=timer_ns();
    start_residuals();
    for(unsigned r=48;r<=128;r++){
        extend_menu(r);select_menu();
        if(joint){joint_place(&ans,r,k3);continue;}
        for(unsigned t=0;t<NUMC;t++) if(paths[FIELDS][t]<MAX_STEPS) place(&ans,r,t,k3);
    }
    drop_residuals();
    assert(ans.body);
    uint64_t t1=timer_ns();
    len=0;memset(wire,0,sizeof wire);
    table0[0]=0;table0[1]=1;
    Dict carry=0,common=ans.d[0]&ans.d[1];
    for(unsigned i=0;i<ans.carry;i++){
        assert(common);carry|=common&-common;common&=common-1;
    }
    sparse_table(ans.d[0],0);
    sparse_body(&ans,0,ans.stop);
    brk[0]=len;
    sparse_table(ans.d[1],carry);
    sparse_body(&ans,ans.stop,ans.body);
    brk[1]=len;
    base=8;
    for(unsigned j=0;j<ans.cost;j++) {
        Token v=ans.suffix[j];assert(v.rhs<=base);
        wire[v.field]=put(wire[v.field],table0[v.rhs],v.op);
    }
    assert(opt_kernel()==k3 && len==ans.total);
    assert(brk[0]<=ans.h && brk[1]-brk[0]<=ans.h && len-brk[1]<=ans.h);
    FGView fg={ops,len,out,24,14};
    assert(live_at(fg,brk[0])<=width && live_at(fg,brk[1])<=width);
    replay_exact(fg,SAVE);
    FGPlan lp={0};assert(!fg_optimize_local(fg,brk[0],brk[1],&lp));
    replay_exact(lp.view,MATCH);unsigned h;
    FGProfile pr=mincap(lp.view,width,&h);assert(h<=ans.h);
    fprintf(output?stderr:stdout,
        "{\"mode\":\"%s\",\"horizon\":%u,\"width\":16,\"body_base\":%u,\"kernel_base\":8,"
        "\"body\":%u,\"deferred\":%u,\"kernel\":%u,\"lists\":%"PRIu64","
        "\"placements\":%"PRIu64",\"evaluated\":%"PRIu64",\"dictionary\":[%u,%u],"
        "\"retained\":%u,\"cap\":%u,\"gates\":%u,\"cuts\":[%u,%u],"
        "\"local_gates\":%zu,\"min_cap\":%u,\"best_cuts\":[%u,%u],\"live\":[%u,%u],"
        "\"peak\":%u,\"pairs_at_min\":%"PRIu64",\"search_ns\":%"PRIu64"}\n",
        joint?"joint":"sparse",horizon,
        ans.r,ans.body,ans.cost,k3,joint?groups:lists,joint?partitions:arrangements,joint?joins:evaluated,pop(ans.d[0]),pop(ans.d[1]),
        ans.carry,ans.h,ans.total,brk[0],brk[1],lp.view.n,h,pr.cut[0],pr.cut[1],
        pr.live[0],pr.live[1],pr.thirds.peak,pr.feasible,t1-t0);
    if(output) write_fg(lp.view);
    fg_drop(&lp);
}
