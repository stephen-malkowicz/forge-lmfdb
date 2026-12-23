/* Build an auditable positive FG01 program from the small NQ row fixture.
   GMP plans constants and checks values. The emitted program has only 0,1,+,*.
   The previous reference is a single translation unit, used unchanged. */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wreturn-type"
#define main previous_fixture_entry
#include "../reuse/rows_check.c"
#undef main
#pragma GCC diagnostic pop
#include "schedule.h"
#include <errno.h>
#include <limits.h>
#include <inttypes.h>
#include <time.h>

enum { FIELDS=9, UPPER=2048, HASH_CAP=32768, MAX_STEPS=32768 };
static unsigned nr, mx,my,base;
static mpz_t src[FIELDS],bi[4],carryK,carryW[3],expected[19];
static int masks[3][4];
static unsigned bit(unsigned x,unsigned i) {return (x>>i)&1;}
static void init_data(void) {
    mpz_inits(X,Y,M,P,Q,K,C,E,W,R,H,inv,buf,tmp,one,D,g,test,direct,carryK,NULL);
    mpz_set_ui(one,1);
    for(int i=0;i<4;i++) mpz_inits(row[i],lift[i],bi[i],NULL);
    for(int i=0;i<3;i++) {
        mpz_inits(a[i],p[i],carryW[i],NULL);
        for(int j=0;j<3;j++) mpz_inits(coef[i][j],entry[i][j],val[i][j],NULL);
    }
    for(int i=0;i<FIELDS;i++) mpz_init(src[i]);
    for(int i=0;i<19;i++) mpz_init(expected[i]);
}
static void clear_data(void) {
    mpz_clears(X,Y,M,P,Q,K,C,E,W,R,H,inv,buf,tmp,one,D,g,test,direct,carryK,NULL);
    for(int i=0;i<4;i++) mpz_clears(row[i],lift[i],bi[i],NULL);
    for(int i=0;i<3;i++) {
        mpz_clears(a[i],p[i],carryW[i],NULL);
        for(int j=0;j<3;j++) mpz_clears(coef[i][j],entry[i][j],val[i][j],NULL);
    }
    for(int i=0;i<FIELDS;i++) mpz_clear(src[i]);
    for(int i=0;i<19;i++) mpz_clear(expected[i]);
}
static void prepare(unsigned n,unsigned x,unsigned y) {
    nr=n;mx=x;my=y;
    init_rows(n); trial(n,x,y);
    set(expected[0],P);set(expected[1],K);set(expected[2],C);
    set(expected[3],H);set(expected[4],E);set(expected[5],R);
    for(unsigned j=0;j<2;j++) {
        mpz_t *v=&expected[6+j*6];
        set(v[0],val[SEL][j]);set(v[1],val[WEIGHT][j]);set(v[2],val[ROUND][j]);
        mul(tmp,v[0],v[0]);sub(tmp,tmp,v[0]);exact(v[3],tmp,Q);
        mul(tmp,v[0],E);sub(tmp,tmp,v[1]);exact(v[4],tmp,Q);
        mul(tmp,K,v[2]);mpz_submul(tmp,v[1],C);exact(v[5],tmp,P);
    }
    mul(tmp,val[SEL][0],val[SEL][1]);sub(tmp,tmp,val[SEL][0]);exact(expected[18],tmp,Q);
    mpz_t ri[4],li[4],ti[4],sum,ag,lc;
    mpz_inits(sum,ag,lc,NULL);
    for(unsigned i=0;i<n;i++) {
        mpz_inits(ri[i],li[i],ti[i],NULL);
        masks[0][i]=bit(x,i);masks[1][i]=bit(y,i);masks[2][i]=1;
        powi(ri[i],row[i],36);exact(li[i],P,ri[i]);
        mul(tmp,ri[i],ri[i]);mod(ti[i],X,tmp);exact(ti[i],ti[i],W);
        assert(mpz_cmp(ti[i],ri[i])<0);
    }
    /* Fold whole Qs into individual indicators for exact nested sums. */
    for(int j=0;j<3;j++) {
        int ids[4],m=0;
        zero(sum);
        for(unsigned i=0;i<n;i++) if(masks[j][i] && (!j || !masks[j-1][i])) {
            ids[m++]=(int)i;add(sum,sum,lift[i]);
        }
        sub(sum,sum,entry[SEL][j]);exact(sum,sum,Q);
        assert(mpz_sgn(sum)>=0 && mpz_cmp_ui(sum,(unsigned)m)<=0);
        for(unsigned k0=0;k0<mpz_get_ui(sum);k0++) {
            int i=ids[k0];sub(lift[i],lift[i],Q);
        }
    }
    zero(sum);zero(ag);zero(lc);zero(carryK);
    for(int j=0;j<3;j++) mpz_neg(carryW[j],val[WEIGHT][j]);
    for(unsigned i=0;i<n;i++) {
        mul(tmp,li[i],li[i]);exact(bi[i],lift[i],tmp);
        mul(tmp,W,ri[i]);mpz_tdiv_qr(src[2*i],src[2*i+1],bi[i],tmp);
        add(ag,ag,src[2*i]);add(sum,sum,lift[i]);
        mpz_addmul(carryK,li[i],bi[i]);mpz_addmul(lc,lift[i],ti[i]);
        for(int j=0;j<3;j++) if(masks[j][i]) mpz_addmul_ui(carryW[j],lift[i],1u<<i);
    }
    eq(sum,one);
    for(int j=0;j<3;j++) exact(carryW[j],carryW[j],Q);
    sub(carryK,carryK,K);exact(carryK,carryK,P);mpz_submul(carryK,W,ag);
    sub(lc,lc,C);exact(lc,lc,Q);sub(src[2*n],lc,ag);
    for(unsigned i=0;i<n;i++) mpz_clears(ri[i],li[i],ti[i],NULL);
    mpz_clears(sum,ag,lc,NULL);
}
typedef uint32_t ID;
typedef struct {uint16_t field,start,rhs,op;} Token;
static Token stream[MAX_STEPS];
static ID life[MAX_STEPS+1],table0[UPPER+1],wire[FIELDS],amount;
static ID slots[HASH_CAP],endlen;
static unsigned digit[8192];
static uint64_t timer_ns(void) {
    struct timespec ts; assert(!clock_gettime(CLOCK_MONOTONIC,&ts));
    return (uint64_t)ts.tv_sec*1000000000u+ts.tv_nsec;
}
static void push_token(unsigned j,unsigned seed,unsigned operand,unsigned op) {
    assert(amount<MAX_STEPS);
    stream[amount]=(Token){j,seed,operand,op};
    life[amount+1]=life[amount]+(seed!=0);
    amount++;
}
#include "residues.h"
#include "products.h"
#include "beam.h"
static Token sorted0[MAX_STEPS];
static void tokenize(void) {
    amount=0;
    unsigned starts[FIELDS+1]={0},count=0,order[FIELDS];
    for(unsigned j=0;j<=2*nr;j++) {
        starts[j]=amount;
        mpz_abs(tmp,src[j]);
        if(mpz_cmp_ui(tmp,base)<=0) continue;
        if(adaptive==2) {beam_field(j);continue;}
        if(adaptive) {variable_field(j);continue;}
        unsigned k0=0;
        while(mpz_sgn(tmp)) {
            assert(k0<sizeof digit/sizeof *digit);
            digit[k0++]=(unsigned)mpz_tdiv_q_ui(tmp,tmp,base);
        }
        unsigned seed=digit[--k0];
        while(k0) {
            if(seed==1) seed=base;
            else {push_token(j,seed,base,TIMES);seed=0;}
            unsigned dig=digit[--k0];
            if(dig) {push_token(j,seed,dig,PLUS);seed=0;}
        }
        assert(seed==0);
    }
    starts[2*nr+1]=amount;
    for(unsigned j=0;j<=2*nr;j++) {
        unsigned size=starts[j+1]-starts[j];
        if(!size) continue;
        unsigned at=count++;
        while(at && starts[order[at-1]+1]-starts[order[at-1]]<size) {
            order[at]=order[at-1];at--;
        }
        order[at]=j;
    }
    unsigned off=0;
    for(unsigned index=0;index<count;index++) {
        unsigned j=order[index],size=starts[j+1]-starts[j];
        memcpy(sorted0+off,stream+starts[j],size*sizeof(Token));off+=size;
    }
    assert(off==amount);
    for(unsigned t=0;t<amount;t++) {
        stream[t]=sorted0[t];life[t+1]=life[t]+(stream[t].start!=0);
    }
}
static ID put(ID a0,ID b0,ID op) {
    assert(len<LIMIT && a0<len+2 && b0<len+2);
    ops[len++]=(Gate){a0,b0,op};return len+1;
}
/* Identity folding and exact tuple matching in the last kernel only. */
static ID combine(ID u,ID v,unsigned op) {
    if(u>v) {ID t=u;u=v;v=t;}
    if(!u) return op?0:v;
    if(u==1 && op) return v;
    uint32_t addr=(u*0x9e3779b1u + v*0x85ebca6bu + op*0x27d4eb2du);
    addr=((addr^(addr>>15))*0xc2b2ae35u)>>17;
    while(slots[addr]) {
        ID z=slots[addr];Gate q=ops[z-2];
        if(q.a==u && q.b==v && q.op==op) return z;
        addr=(addr+1)&(HASH_CAP-1);
    }
    assert(len-endlen<HASH_CAP/2);
    return slots[addr]=put(u,v,op);
}
static Pair pos(ID z) {return (Pair){z,0};}
static Pair triadd(Pair l,Pair r) {
    ID u=combine(l.pos,r.pos,PLUS);ID v=combine(l.neg,r.neg,PLUS);
    return (Pair){u,v};
}
static Pair trimul(Pair l,Pair r) {
    ID aa=combine(l.pos,r.pos,TIMES);ID bb=combine(l.neg,r.neg,TIMES);
    ID ab=combine(l.pos,r.neg,TIMES);ID ba=combine(l.neg,r.pos,TIMES);
    ID u=combine(aa,bb,PLUS);ID v=combine(ab,ba,PLUS);
    return (Pair){u,v};
}
static Pair diff(Pair l,Pair r) {return triadd(l,minus(r));}
static Pair val0(uint32_t z) {
    if(z<=base) return pos(table0[z]);
    Pair q=val0(z/base);
    q=trimul(q,pos(table0[base]));
    return triadd(q,pos(table0[z%base]));
}
static Pair smallz(mpz_srcptr z) {
    assert(mpz_cmpabs_ui(z,UINT32_MAX)<=0);
    Pair c=val0((uint32_t)mpz_get_ui(z));return mpz_sgn(z)<0?minus(c):c;
}
static Pair paidz(unsigned i) {
    if(mpz_cmpabs_ui(src[i],base)<=0) return smallz(src[i]);
    assert(wire[i]>1);
    return mpz_sgn(src[i])<0?minus(pos(wire[i])):pos(wire[i]);
}
static Pair square0(Pair z) {return trimul(z,z);}
static Pair cube0(Pair z) {Pair sq=square0(z);return trimul(z,sq);}
static Pair poly3(Pair z,Pair y) {
    Pair m6=val0(6),m15=val0(15),m20=val0(20);
    Pair s=triadd(z,trimul(m6,y));
    Pair y2=square0(y);s=triadd(trimul(s,z),trimul(m15,y2));
    return triadd(trimul(s,z),trimul(m20,trimul(y2,y)));
}
static void record(Pair r) {
    assert(used+2<=64);out[used++]=r.pos;out[used++]=r.neg;
}
/* True row powers and terminal quotients. No division, shifts, literal
   input gates or comparisons are introduced in the emitted graph. */
static unsigned kernel(void) {
    endlen=len;used=0;memset(slots,0,sizeof slots);
    Pair z=pos(0),unity=pos(1),ww=val0(1u<<(nr*2));
    Pair rr[4],tt[4],hi[4],lo0[4],bb[4],ell[4],ei[4],zz[4],hh[4],qq[4][4];
    Pair pp=unity,aggregate=z;
    for(unsigned i=0;i<nr;i++) {
        unsigned r=(unsigned)mpz_get_ui(row[i]);
        Pair half=val0((r-1)/2),s=val0(2),r1=trimul(s,half);
        Pair v=triadd(r1,unity);
        Pair p6=square0(cube0(v));
        rr[i]=square0(cube0(p6));pp=trimul(pp,rr[i]);
        Pair scaled=trimul(cube0(half),poly3(r1,unity));
        Pair xx=trimul(val0(8),scaled);
        Pair yy=triadd(unity,trimul(r1,triadd(val0(6),trimul(r1,val0(15)))));
        Pair high=trimul(cube0(scaled),val0(1u<<(9-2*nr)));
        tt[i]=trimul(high,poly3(xx,yy));
        hi[i]=paidz(2*i);lo0[i]=paidz(2*i+1);
        aggregate=triadd(aggregate,hi[i]);
        bb[i]=triadd(trimul(trimul(hi[i],ww),rr[i]),lo0[i]);
    }
    Pair shift=smallz(carryK),lk=triadd(trimul(ww,aggregate),shift);
    Pair lc=triadd(aggregate,paidz(2*nr));
    Pair q=square0(pp),kk=minus(trimul(shift,pp)),cc=minus(trimul(lc,q));
    for(unsigned i=0;i<nr;i++) {
        ell[i]=unity;
        for(unsigned j=0;j<nr;j++) if(i!=j) ell[i]=trimul(ell[i],rr[j]);
        ei[i]=trimul(square0(ell[i]),bb[i]);
        kk=triadd(kk,trimul(ell[i],lo0[i]));
        cc=triadd(cc,trimul(ei[i],tt[i]));
        zz[i]=trimul(ell[i],tt[i]);
    }
    Pair cj[4]={0},dip[4]={0};
    for(unsigned i=0;i<nr;i++) for(unsigned j=i+1;j<nr;j++) {
        Pair l=unity;
        for(unsigned k0=0;k0<nr;k0++) if(k0!=i && k0!=j) l=trimul(l,rr[k0]);
        Pair aa=trimul(l,bb[j]),ab=trimul(l,bb[i]);
        cj[i]=triadd(cj[i],aa);cj[j]=triadd(cj[j],ab);
        qq[i][j]=qq[j][i]=trimul(aa,ab);
        Pair delta0=trimul(diff(tt[i],tt[j]),qq[i][j]);
        dip[i]=triadd(dip[i],delta0);dip[j]=diff(dip[j],delta0);
    }
    for(unsigned i=0;i<nr;i++) {
        Pair first=diff(trimul(cj[i],tt[i]),trimul(lk,zz[i]));
        Pair corr=triadd(trimul(lc,ei[i]),dip[i]);
        hh[i]=trimul(val0(1u<<i),triadd(first,trimul(pp,corr)));
        zz[i]=trimul(val0(1u<<i),zz[i]);
    }
    Pair sel[3],prod[3],selz[3],selh[3],ids[3],gq[3];
    Pair crossq=z;
    for(unsigned m=0;m<3;m++) {
        Pair carry=smallz(carryW[m]);
        sel[m]=z;prod[m]=minus(trimul(q,carry));selz[m]=z;
        selh[m]=trimul(carry,trimul(pp,cc));ids[m]=z;
        if(m<2) gq[m]=carry;
        for(unsigned i=0;i<nr;i++) if(masks[m][i]) {
            sel[m]=triadd(sel[m],ei[i]);
            prod[m]=triadd(prod[m],trimul(ei[i],val0(1u<<i)));
            selz[m]=triadd(selz[m],zz[i]);selh[m]=triadd(selh[m],hh[i]);
            if(!m) for(unsigned j=0;j<nr;j++) if(!masks[1][j])
                crossq=diff(crossq,qq[i][j]);
            for(unsigned j=0;j<nr;j++) if(!masks[m][j]) {
                ids[m]=diff(ids[m],qq[i][j]);
                int delta0=(1<<j)-(1<<i);
                Pair v=trimul(qq[i][j],val0((unsigned)abs(delta0)));
                gq[m]=triadd(gq[m],delta0>0?v:minus(v));
            }
        }
        if(m<2) gq[m]=diff(gq[m],trimul(smallz(carryW[2]),sel[m]));
    }
    record(pp);record(kk);record(cc);record(selh[2]);record(prod[2]);record(selz[2]);
    for(int j=0;j<2;j++) {
        record(sel[j]);record(prod[j]);record(selz[j]);
        record(ids[j]);record(gq[j]);record(selh[j]);
    }
    record(crossq);assert(used==38);
    return len-endlen;
}
#include "newkernel.h"
static int revised=0;
typedef struct {unsigned radix,k,body; Schedule plan;} Choice;
static Choice candidate(unsigned r,unsigned width) {
    base=r;
    tokenize();
    for(unsigned i=0;i<=r;i++) table0[i]=i;
    len=r-1;
    for(unsigned i=0;i<=2*nr;i++) wire[i]=++len+1;
    unsigned k0=revised?opt_kernel():kernel();
    Schedule sc;
    assert(!schedule3(amount,life,r-1,k0,width,&sc));
    return (Choice){r,k0,amount,sc};
}
static Choice search(unsigned width,unsigned *tested) {
    Choice best={.plan={.h=UINT32_MAX}};
    unsigned r;
    for(r=adaptive==2?30:adaptive?16:2;r<=(adaptive==2?72:adaptive?128:UPPER) && r-1<=best.plan.h;r++) {
        Choice p0=candidate(r,width);
        if(p0.plan.h<best.plan.h || (p0.plan.h==best.plan.h &&
           p0.plan.total<best.plan.total)) best=p0;
    }
    assert(adaptive || r-1>best.plan.h);*tested=r-(adaptive==2?30:adaptive?16:2);
    return best;
}
static uint32_t brk[2];
/* Even a variable sequence of multipliers at most r grows no faster
   than r^(operations+1). Use exact integer comparisons for every field. */
static unsigned lower(unsigned width, unsigned *arg) {
    unsigned best=UINT32_MAX;
    for(unsigned r=2;r<=UPPER && r-1<=best;r++) {
        base=r;
        unsigned size[FIELDS]={0},n=0;
        for(unsigned i=0;i<=2*nr;i++) {
            mpz_set_ui(tmp,r);
            while(mpz_cmpabs(tmp,src[i])<0) {
                mpz_mul_ui(tmp,tmp,r);size[i]++;
            }
        }
        for(unsigned j=0;j<=2*nr;j++) {
            unsigned id=0;
            for(unsigned i=1;i<=2*nr;i++) if(size[i]>size[id]) id=i;
            for(unsigned i=0;i<size[id];i++) {assert(n<MAX_STEPS);life[n+1]=life[n]+(i==0);n++;}
            size[id]=0;
        }
        for(unsigned i=0;i<=r;i++) table0[i]=i;
        len=r-1;
        for(unsigned i=0;i<=2*nr;i++) wire[i]=++len+1;
        unsigned k0=kernel();
        Schedule sc;
        assert(!schedule3(n,life,r-1,k0,width,&sc));
        if(sc.h<best){best=sc.h;*arg=r;}
    }
    assert(best<UPPER);return best;
}
static FGView build(Choice ch) {
    base=ch.radix;tokenize();
    len=0;memset(wire,0,sizeof wire);
    table0[0]=0;table0[1]=1;
    const uint32_t ends[3]={ch.plan.a,ch.plan.b,ch.body};
    for(unsigned t=0,i=0;t<3;t++) {
        unsigned f=t?ch.plan.carry[t-1]:0;
        for(unsigned j=f+2;j<=base;j++) table0[j]=put(table0[j-1],1,PLUS);
        for(;i<ends[t];i++) {
            Token v=stream[i];
            ID left=v.start?table0[v.start]:wire[v.field];assert(left);
            wire[v.field]=put(left,table0[v.rhs],v.op);
        }
        if(t<2) brk[t]=len;
    }
    unsigned k0=revised?opt_kernel():kernel();assert(k0==ch.k && len==ch.plan.total);
    assert(brk[0]<=ch.plan.h && brk[1]-brk[0]<=ch.plan.h && len-brk[1]<=ch.plan.h);
    return (FGView){ops,len,out,24,14};
}
static mpz_t labels[38];
enum { SAVE, MATCH, STANDALONE };
static void replay_exact(FGView v,int mode) {
    assert(v.n<LIMIT && v.left==24 && v.right==14);
    mpz_init_set_ui(oracle[0],0);mpz_init_set_ui(oracle[1],1);
    for(size_t i=0;i<v.n;i++) {
        Gate o=v.g[i];assert(o.a<i+2 && o.b<i+2 && o.op<=TIMES);
        mpz_init(oracle[i+2]);
        if(o.op==PLUS) add(oracle[i+2],oracle[o.a],oracle[o.b]);
        else mul(oracle[i+2],oracle[o.a],oracle[o.b]);
        assert(mpz_sizeinbase(oracle[i+2],2)<=65536);
    }
    for(unsigned j=0;j<38;j++) {
        assert(v.out[j]<v.n+2);
        if(mode==SAVE) mpz_init_set(labels[j],oracle[v.out[j]]);
        if(mode==MATCH) {
            assert(!mpz_cmp(labels[j],oracle[v.out[j]]));
            mpz_clear(labels[j]);
        }
    }
    for(unsigned i=0;i<19;i++) {
        unsigned l=v.out[i*2],r=v.out[i*2+1];
        assert(l<v.n+2 && r<v.n+2);
        sub(tmp,oracle[l],oracle[r]);
        if(mpz_cmp(tmp,expected[i])) {
            fprintf(stderr,"bad output %u n=%u x=%u y=%u\n",i,nr,mx,my);abort();
        }
    }
    for(size_t i=0;i<v.n+2;i++) mpz_clear(oracle[i]);
}
static uint32_t live_at(FGView v,uint32_t cut) {
    static unsigned char used0[LIMIT+2];
    memset(used0,0,cut+2);
    for(size_t i=cut;i<v.n;i++) {
        Gate t=v.g[i];
        if(t.a<=cut+1) used0[t.a]=1;
        if(t.b<=cut+1) used0[t.b]=1;
    }
    for(size_t i=0;i<v.left+v.right;i++)
        if(v.out[i]<=cut+1) used0[v.out[i]]=1;
    uint32_t count=0;
    for(unsigned i=2;i<=cut+1;i++) count+=used0[i];
    return count;
}
static void write_fg(FGView v) {
    const uint32_t hdr[]={0x31304746u,(uint32_t)v.n,(uint32_t)v.left,(uint32_t)v.right};
    assert(fwrite(hdr,4,4,stdout)==4 && fwrite(v.g,sizeof(Gate),v.n,stdout)==v.n);
    assert(fwrite(v.out,4,38,stdout)==38 && !fflush(stdout) && !ferror(stdout));
}
static FGProfile mincap(FGView v,unsigned w,unsigned *cap) {
    FGProfile pr;
    unsigned low=(unsigned)((v.n+2)/3),high=(unsigned)v.n;
    while(low<high) {
        unsigned h=low+(high-low)/2;
        assert(!fg_profile(v,h,w,&pr));
        if(pr.feasible) high=h;else low=h+1;
    }
    *cap=low;assert(!fg_profile(v,low,w,&pr) && pr.feasible);
    return pr;
}
static void run(unsigned width,int file) {
    unsigned bound_r=0,floor_h=lower(width,&bound_r);
    uint64_t t0=timer_ns();
    unsigned steps;
    Choice ch=search(width,&steps);
    uint64_t t1=timer_ns();
    FGView fg=build(ch);uint64_t t2=timer_ns();
    assert(live_at(fg,brk[0])<=width && live_at(fg,brk[1])<=width);
    replay_exact(fg,SAVE);
    FGPlan local={0};
    assert(!fg_optimize_local(fg,brk[0],brk[1],&local));
    replay_exact(local.view,MATCH);
    unsigned h=0;
    FGProfile profile=mincap(local.view,width,&h);
    assert(h<=ch.plan.h);
    fprintf(file?stderr:stdout,
        "{\"growth_floor\":%u,\"floor_radix\":%u,\"width\":%u,\"radices\":%u,\"best_radix\":%u,\"body\":%u,\"tail\":%u,"
        "\"dictionary_cap\":%u,\"dictionary_gates\":%u,\"cuts\":[%u,%u],"
        "\"carry\":[%u,%u],\"local_gates\":%zu,\"volume_floor\":%zu,"
        "\"min_cap\":%u,\"local_cuts\":[%u,%u],\"live\":[%u,%u],"
        "\"peak\":%u,\"pairs_at_min\":%"PRIu64",\"search_ns\":%"PRIu64","
        "\"build_ns\":%"PRIu64"}\n",floor_h,bound_r,width,steps,ch.radix,ch.body,ch.k,ch.plan.h,
        ch.plan.total,brk[0],brk[1],ch.plan.carry[0],ch.plan.carry[1],
        local.view.n,(local.view.n+2)/3,h,profile.cut[0],profile.cut[1],profile.live[0],
        profile.live[1],profile.thirds.peak,profile.feasible,t1-t0,t2-t1);
    if(file) write_fg(local.view);
    fg_drop(&local);
}
static void check_all(void) {
    residue_check();
    unsigned cases=0;
    for(unsigned n=1;n<=4;n++) {
        for(unsigned y=n==1?0:(1u<<(n-1));y<(1u<<n);y++)
        for(unsigned x=0;x<=y;x++) if(!(x&~y)) {
            prepare(n,x,y);
            for(unsigned j=0;j<8;j++) {
                unsigned r=(unsigned[]){2,3,7,32,67,128,255,521}[j];
                if(adaptive) r=16+j*16;
                unsigned w=(unsigned[]){0,1,2,4,8,16,32,64}[j];
                Choice ch=candidate(r,w);
                FGView fg=build(ch);replay_exact(fg,SAVE);
                assert(live_at(fg,brk[0])<=w && live_at(fg,brk[1])<=w);
                FGPlan local={0};
                assert(!fg_optimize_local(fg,brk[0],brk[1],&local));
                replay_exact(local.view,MATCH);
                assert(live_at(local.view,local.cut[0])<=w && live_at(local.view,local.cut[1])<=w);
                fg_drop(&local);
                cases++;
            }
        }
    }
    assert(cases==648);
    printf("%u terminal plans verified before and after local rewriting\n",cases);
}
#include "split.h"
#include "sparse.h"
#include "floor.h"
#include "bands.h"
static void verify_saved(int joint) {
    prepare(4,5,13);
    uint32_t h[4];
    FILE *fp=fopen(joint?"joint.fg":"word.fg","rb");
    assert(fp && fread(h,4,4,fp)==4 && h[0]==0x31304746u &&
           h[1]==(joint?1140u:1244u) && h[2]==24 && h[3]==14);
    assert(fread(ops,sizeof(Gate),h[1],fp)==h[1] && fread(out,4,38,fp)==38);
    assert(fgetc(fp)==EOF && !ferror(fp) && !fclose(fp));
    FGView v={ops,h[1],out,h[2],h[3]};
    unsigned cap;
    FGProfile p0=mincap(v,16,&cap);
    assert(cap==(joint?380u:415u) && p0.feasible==1 && p0.cut[0]==cap && p0.cut[1]==2*cap);
    assert(p0.live[0]==(joint?16u:14u) && p0.live[1]==16 && !p0.dead && p0.shared==(joint?1092u:1166u));
    assert(live_at(v,cap)==p0.live[0] && live_at(v,2*cap)==16);
    replay_exact(v,STANDALONE);
    printf("%s verified: 19 exact signed readings, %u gates, unique cuts %u/%u at width 16\n",
           joint?"joint.fg":"word.fg",h[1],cap,cap*2);
}
int main(int argc,char **argv) {
    init_data();
    if(argc==3 && !strcmp(argv[1],"bands")){
        if(strlen(argv[2])!=2 || argv[2][0]!='1' || argv[2][1]<'2' || argv[2][1]>'6') return 2;
        unsigned n=10+argv[2][1]-'0';
        prepare(4,5,13);bands_run(n);clear_data();return 0;
    }
    init_residues();
    if(argc==2 && !strcmp(argv[1],"floor")){
        prepare(4,5,13);floor_run();clear_data();return 0;
    }
    if(argc>=3 && !strcmp(argv[1],"joint") && strlen(argv[2])==1 && argv[2][0]>='4' && argv[2][0]<='7'){
        horizon=argv[2][0]-'0';argc--;argv[2]=argv[3];
    }
    if(argc>=2 && (!strcmp(argv[1],"sparse") || !strcmp(argv[1],"joint"))) {
        if(argc>3 || (argc==3 && strcmp(argv[2],"emit"))) return 2;
        prepare(4,5,13);sparse_run(argc==3,!strcmp(argv[1],"joint"));clear_data();return 0;
    }
    if(argc==2 && !strcmp(argv[1],"verify")) {
        verify_saved(0);verify_saved(1);clear_data();return 0;
    }
    if(argc>=2 && (!strcmp(argv[1],"defer") || !strcmp(argv[1],"split") || !strcmp(argv[1],"quick"))) {
        if(argc>3 || (argc==3 && strcmp(argv[2],"emit"))) return 2;
        prepare(4,5,13);split_run(16,argc==3,!strcmp(argv[1],"defer")?2:!strcmp(argv[1],"split"));clear_data();return 0;
    }
    if(argc>=2 && !strcmp(argv[1],"products")) {adaptive=1;argc--;argv++;}
    else if(argc>=2 && !strcmp(argv[1],"beam")) {adaptive=2;argc--;argv++;}
    if(argc==2 && !strcmp(argv[1],"check")) {if(!adaptive) check_edges();check_all();revised=1;check_all();}
    else if(argc==1 || (argc==3 && !strcmp(argv[1],"emit"))) {
        prepare(4,5,13);
        if(argc==1) {
            const unsigned widths[]={0,1,2,3,4,5,6,7,8,9,10,12,16,20,32,64,128,256};
            for(size_t i=0;i<sizeof widths/sizeof *widths;i++) run(widths[i],0);
        } else {
            errno=0;char *end;
            unsigned long w=strtoul(argv[2],&end,10);
            if(!*argv[2] || *end || errno || w>65536 || strspn(argv[2],"0123456789")!=strlen(argv[2])) return 2;
            run((unsigned)w,1);
        }
    } else {fputs("usage: terminal [products|beam] [check | emit WIDTH]\n",stderr);return 2;}
    clear_data();return 0;
}
