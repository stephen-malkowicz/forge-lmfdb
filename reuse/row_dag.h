/* Included by rows_check.c after the independent NQ control.
   Positive Forge compiler for ONE native subcalculation. Test code only. */
#include "gates.h"
#include <string.h>
#include <stdlib.h>
enum { LIMIT=250000 };
typedef struct { uint32_t pos,neg; } Pair;
static Gate ops[LIMIT];
static uint32_t len,out[64],used;
static mpz_t oracle[LIMIT+2];
static int literal;
static uint32_t window;
/* Compare every signed reading with the original compiled DAG. */
static void rewritten(int local) {
    FGView f={ops,len,out,24,used-24};
    FGPlan plan={0};
    uint32_t cap=window?2000:9100;
    FGProfile pr;
    assert(!fg_profile(f,cap,16,&pr));
    if(local && !pr.have_best) return;
    assert(!(local?fg_optimize_local(f,pr.cut[0],pr.cut[1],&plan):fg_optimize(f,&plan)));
    f=plan.view;
    mpz_t *v=malloc((2+f.n)*sizeof(*v));
    assert(v);
    mpz_init_set_ui(v[0],0);mpz_init_set_ui(v[1],1);
    for(size_t i=0;i<f.n;i++) {
        Gate g0=f.g[i];
        assert(g0.a<i+2 && g0.b<i+2);
        mpz_init(v[i+2]);
        if(g0.op==PLUS) add(v[i+2],v[g0.a],v[g0.b]);
        else mul(v[i+2],v[g0.a],v[g0.b]);
    }
    assert(f.left+f.right==used);
    for(unsigned i=0;i<used;i++) {
        assert(f.out[i]<f.n+2);eq(v[f.out[i]],oracle[out[i]]);
    }
    for(size_t i=0;i<f.n+2;i++) mpz_clear(v[i]);
    free(v);fg_drop(&plan);
}
static uint32_t step(uint32_t l,uint32_t r,uint32_t op) {
    assert(len<LIMIT && l<len+2 && r<len+2);
    uint32_t at=len+2;
    ops[len++]=(Gate){l,r,op};
    mpz_init(oracle[at]);
    if(op==PLUS) add(oracle[at],oracle[l],oracle[r]);
    else mul(oracle[at],oracle[l],oracle[r]);
    return at;
}
static uint32_t table[257],reset;
static uint32_t pack(mpz_srcptr x) {
    size_t bits=mpz_sizeinbase(x,2),count=(bits+window-1)/window;
    uint32_t v=0;
    while(count) {
        count--;
        if(!reset || len+2>=reset) {
            reset=reset?reset+2000:2000;
            table[1]=1;
            for(unsigned i=2;i<=1u<<window;i++) table[i]=step(table[i-1],1,PLUS);
        }
        uint32_t digit=0;
        for(unsigned j=0;j<window;j++) digit|=(uint32_t)mpz_tstbit(x,window*count+j)<<j;
        if(v) v=step(v,table[1u<<window],TIMES);
        if(digit) v=v?step(v,table[digit],PLUS):table[digit];
    }
    return v;
}
static Pair paid(mpz_srcptr x) {
    if(!mpz_sgn(x)) return (Pair){0,0};
    mpz_abs(tmp,x);
    if(window) {
        uint32_t r=pack(tmp);
        return mpz_sgn(x)>0?(Pair){r,0}:(Pair){0,r};
    }
    uint32_t v=1;
    for(size_t b=mpz_sizeinbase(tmp,2)-1;b;b--) {
        v=step(v,v,PLUS);
        if(mpz_tstbit(tmp,b-1)) v=step(v,1,PLUS);
    }
    return mpz_sgn(x)>0?(Pair){v,0}:(Pair){0,v};
}
static Pair minus(Pair x) {return (Pair){x.neg,x.pos};}
static Pair plus(Pair x,Pair y) {
    uint32_t pos=step(x.pos,y.pos,PLUS);
    return (Pair){pos,step(x.neg,y.neg,PLUS)};
}
static Pair times(Pair x,Pair y) {
    uint32_t a0=step(x.pos,y.pos,TIMES),b0=step(x.neg,y.neg,TIMES);
    uint32_t c0=step(x.pos,y.neg,TIMES),d0=step(x.neg,y.pos,TIMES);
    uint32_t pos=step(a0,b0,PLUS);
    return (Pair){pos,step(c0,d0,PLUS)};
}
static void emit(Pair x,mpz_srcptr expect) {
    if(literal) x=paid(expect);
    sub(tmp,oracle[x.pos],oracle[x.neg]);eq(tmp,expect);
    assert(used+2<=64);out[used++]=x.pos;out[used++]=x.neg;
}
static Pair factor[3],comp[3],cf[3][3],part[3][3];
static Pair block(unsigned I,unsigned J,unsigned r) {
    Pair sum={0,0};
    for(unsigned i=0;i<3;i++) if((I>>i)&1)
        for(unsigned j=0;j<3;j++) if((J>>j)&1) {
            unsigned k=3-i-j;
            Pair x=times(factor[k],r==ROUND?comp[i]:factor[k]);
            sum=plus(sum,times(times(x,cf[SEL][i]),cf[r][j]));
        }
    return sum;
}
static Pair delta(unsigned J,unsigned r) {
    Pair l=block(7^J,J,r);
    return plus(l,minus(block(J,7^J,r)));
}
static void compile_example(int raw,int write_file) {
    len=used=reset=0;literal=raw;
    mpz_init_set_ui(oracle[0],0);mpz_init_set_ui(oracle[1],1);
    Pair none={0,0},pk=none,pc=none,ph=none,pp=none;
    if(!literal) {
        for(int i=0;i<3;i++) factor[i]=paid(a[i]);
        pp=times(times(factor[0],factor[1]),factor[2]);
        pk=paid(K);pc=paid(C);ph=paid(H);
        for(int i=0;i<3;i++) {
            comp[i]=times(factor[(i+1)%3],factor[(i+2)%3]);
            Pair square=times(comp[i],comp[i]);
            for(int r=0;r<3;r++) {
                cf[r][i]=paid(coef[r][i]);
                part[r][i]=times(r==ROUND?comp[i]:square,cf[r][i]);
            }
        }
    }
    emit(pp,P);emit(pk,K);emit(pc,C);emit(ph,H);
    for(int r=WEIGHT;r<=ROUND;r++) {
        Pair total=none;
        if(!literal) for(int i=0;i<3;i++) total=plus(total,part[r][i]);
        emit(total,val[r][2]);
    }
    uint32_t split=0;
    for(unsigned j=0;j<2;j++) {
        unsigned J=j?3:1;
        Pair result[3]={none,none,none};
        for(int r=0;r<3;r++) {
            if(!literal) result[r]=j?plus(part[r][0],part[r][1]):part[r][0];
            emit(result[r],val[r][j]);
        }
        mpz_srcptr s=val[SEL][j],u=val[WEIGHT][j],z=val[ROUND][j];
        mul(direct,s,s);sub(direct,direct,s);exact(direct,direct,Q);
        emit(literal?none:minus(block(J,7^J,SEL)),direct);
        mul(direct,s,E);sub(direct,direct,u);exact(direct,direct,Q);
        Pair gg=literal?none:minus(delta(J,WEIGHT));emit(gg,direct);
        add(direct,X,Y);mul(direct,direct,z);mul(tmp,u,C);mpz_submul(direct,tmp,P);
        exact(direct,direct,Q);
        Pair hq=none;
        if(!literal) {
            hq=times(pk,delta(J,ROUND));
            hq=plus(hq,times(result[SEL],ph));
            hq=plus(hq,times(times(pp,pc),gg));
        }
        emit(hq,direct);
        if(!j) split=used;
    }
    mul(direct,val[SEL][0],val[SEL][1]);sub(direct,direct,val[SEL][0]);exact(direct,direct,Q);
    emit(literal?none:minus(block(1,4,SEL)),direct);
    assert(used==38);
    if(!write_file) {rewritten(0);rewritten(1);}
    if(write_file) {
        uint32_t header[]={0x31304746u,len,split,used-split};
        assert(fwrite(header,4,4,stdout)==4);
        assert(fwrite(ops,sizeof(Gate),len,stdout)==len);
        assert(fwrite(out,4,used,stdout)==used);
        assert(!fflush(stdout) && !ferror(stdout));
    }
    fprintf(stderr,"{\"construction\":\"%s\",\"gates\":%u,\"readings\":%u}\n",
            window?(raw?"packed":"packed-groups"):(raw?"binary":"groups"),len,used/2);
    for(unsigned i=0;i<len+2;i++) mpz_clear(oracle[i]);
}
