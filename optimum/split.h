/* First two stages build all nine accumulators. The last stage gets a
   new, possibly smaller dictionary. Used only on the four-row fixture. */
static unsigned clip(unsigned a0,unsigned b0) {return a0<b0?a0:b0;}
static unsigned max0(unsigned a0,unsigned b0) {return a0>b0?a0:b0;}
static unsigned tail_cost(unsigned radix) {
    base=radix;len=radix-1;
    for(unsigned j=0;j<FIELDS;j++) {
        assert(mpz_cmpabs_ui(src[j],radix)>0);
        wire[j]=++len+1;
    }
    for(unsigned i=0;i<=base;i++) table0[i]=i;
    return kernel();
}
#include "defer.h"
static void split_run(unsigned width,int output,int thorough) {
    assert(nr==4 && mx==5 && my==13 && width>=FIELDS);
    const unsigned maxR=128;
    static Token fields[FIELDS][1024],winner[MAX_STEPS];
    unsigned sizes[FIELDS],order[FIELDS];
    for(unsigned i=0;i<FIELDS;i++) sizes[i]=UINT_MAX;
    unsigned kbest=UINT_MAX,rbest=0,tailprice=0,gatebest=UINT_MAX,hbest=UINT_MAX;
    unsigned wbase=0,wfinal=0,tailbest=0,wbody=0,a0=0,f1=0,f2=0;
    uint64_t t0=timer_ns();
    Token suffix[NUMC],selected[NUMC];unsigned late=0;
    if(thorough==2) start_residuals();
    for(unsigned r=2;r<=maxR;r++) {
        if(thorough==2 && r>=48) {
            unsigned k3=tail_cost(8);extend_menu(r);select_menu();
            for(unsigned t=0;t<NUMC;t++) {
                if(paths[FIELDS][t]==MAX_STEPS) continue;
                unsigned cnt=restore(t,suffix);assert(cnt==t);
                for(unsigned j=0;j<=amount;j++) {
                    unsigned keep=clip(r-1,width-life[j]);
                    unsigned cap=max0(k3+t,max0(r-1+j,r-1+amount-j-keep));
                    unsigned space=amount+2*(r-1)-keep+k3+t;
                    if(cap>hbest || (cap==hbest && space>=gatebest)) continue;
                    hbest=cap;gatebest=space;wbase=r;wfinal=8;tailbest=k3;
                    a0=j;wbody=amount;f1=keep;f2=7;late=t;
                    memcpy(winner,stream,amount*sizeof(Token));
                    memcpy(selected,suffix,t*sizeof(Token));
                }
            }
        }
        if(thorough==2) continue;
        unsigned cost=tail_cost(r);
        unsigned save2=clip(r-1,width-FIELDS);
        unsigned k0=cost+(r-1)-save2;
        if(k0<kbest) {kbest=k0;rbest=r;tailprice=cost;}
        if(r<16) continue;
        for(unsigned mode=1;mode<=(thorough?2u:1u);mode++) {
            adaptive=mode;base=r;tokenize();
            for(unsigned t=0;t<amount;) {
                unsigned id=stream[t].field,begin=t;
                do t++;while(t<amount && stream[t].field==id);
                if(t-begin<sizes[id]) {
                    sizes[id]=t-begin;assert(sizes[id]<=1024);
                    memcpy(fields[id],stream+begin,sizes[id]*sizeof(Token));
                }
            }
        }
        for(unsigned j=0;j<FIELDS;j++) {
            unsigned at=j;
            while(at && sizes[order[at-1]]<sizes[j]) {order[at]=order[at-1];at--;}
            order[at]=j;
        }
        amount=0;
        for(unsigned j=0;j<FIELDS;j++) {
            unsigned id=order[j];
            for(unsigned i=0;i<sizes[id];i++){
                stream[amount]=fields[id][i];amount++;life[amount]=j+1;
            }
        }
        for(unsigned a0i=0;a0i<=amount;a0i++) {
            unsigned keep=clip(r-1,width-life[a0i]);
            unsigned cap=max0(kbest,max0(a0i+r-1,amount-a0i+r-1-keep));
            unsigned space=amount+2*(r-1)-keep+kbest;
            if(cap>hbest || (cap==hbest && space>=gatebest)) continue;
            hbest=cap;gatebest=space;wbase=r;wfinal=rbest;tailbest=tailprice;
            a0=a0i;wbody=amount;f1=keep;f2=clip(rbest-1,width-FIELDS);
            memcpy(winner,stream,amount*sizeof(Token));
        }
    }
    uint64_t t1=timer_ns();
    if(thorough==2) drop_residuals();
    unsigned lower0=UINT_MAX;
    for(unsigned r=2;r<=hbest+1;r++) {
        unsigned tag=tail_cost(r)+(r-1)-clip(r-1,width-FIELDS);
        lower0=clip(lower0,tag);
    }
    uint64_t t2=timer_ns();
    len=0;memset(wire,0,sizeof wire);
    table0[0]=0;table0[1]=1;
    for(unsigned t=0,i=0;t<3;t++) {
        base=t<2?wbase:wfinal;
        unsigned keep=t==0?0:t==1?f1:f2;
        for(unsigned j=keep+2;j<=base;j++) table0[j]=put(table0[j-1],1,PLUS);
        for(;i<(t?wbody:a0);i++) {
            Token v=winner[i];ID l=v.start?table0[v.start]:wire[v.field];
            assert(l && v.start<=wbase && v.rhs<=wbase);
            wire[v.field]=put(l,table0[v.rhs],v.op);
        }
        if(t<2) brk[t]=len;
    }
    for(unsigned j=0;j<late;j++){
        Token v=selected[j];assert(v.rhs<=base);
        wire[v.field]=put(wire[v.field],table0[v.rhs],v.op);
    }
    unsigned k0=kernel();assert(k0==tailbest && len==gatebest);
    assert(brk[0]<=hbest && brk[1]-brk[0]<=hbest && len-brk[1]<=hbest);
    uint64_t t3=timer_ns();
    FGView fg={ops,len,out,24,14};
    assert(live_at(fg,brk[0])<=width && live_at(fg,brk[1])<=width);
    replay_exact(fg,SAVE);
    FGPlan lp={0};assert(!fg_optimize_local(fg,brk[0],brk[1],&lp));
    replay_exact(lp.view,MATCH);unsigned h;
    FGProfile pr=mincap(lp.view,width,&h);assert(h<=hbest);
    fprintf(output?stderr:stdout,
        "{\"mode\":\"%s\",\"width\":%u,\"body_base\":%u,\"kernel_base\":%u,"
        "\"body\":%u,\"deferred\":%u,\"kernel\":%u,\"tail_floor\":%u,\"cap\":%u,\"gates\":%u,"
        "\"cuts\":[%u,%u],\"carry\":[%u,%u],\"local_gates\":%zu,"
        "\"min_cap\":%u,\"best_cuts\":[%u,%u],\"live\":[%u,%u],\"peak\":%u,"
        "\"pairs_at_min\":%"PRIu64",\"search_ns\":%"PRIu64",\"emit_ns\":%"PRIu64"}\n",
        thorough==2?"defer":thorough?"split":"quick",width,wbase,wfinal,wbody,late,tailbest,lower0,hbest,
        gatebest,brk[0],brk[1],f1,f2,lp.view.n,h,pr.cut[0],pr.cut[1],pr.live[0],
        pr.live[1],pr.thirds.peak,pr.feasible,t1-t0,t3-t2);
    if(output) write_fg(lp.view);
    fg_drop(&lp);
}
