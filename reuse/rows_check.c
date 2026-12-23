/* Small actual NQ rows. Independent arithmetic reference for Groups.md. */
#include <stdio.h>
#include <gmp.h>
#undef NDEBUG
#include <assert.h>
#define eq(x,y) assert(!mpz_cmp((x),(y)))
#define mul mpz_mul
#define add mpz_add
#define sub mpz_sub
#define mod mpz_mod
#define set mpz_set
#define zero(x) mpz_set_ui((x),0)
#define powi mpz_pow_ui
static mpz_t row[4],lift[4],X,Y,M,P,Q,K,C,E,W,R,H,inv,buf,tmp,one;
static mpz_t a[3],p[3],coef[3][3],entry[3][3],val[3][3],D,g,test,direct;
enum {SEL,WEIGHT,ROUND};
static const unsigned prec[]={2,2,1};
static void exact(mpz_t y,const mpz_t x,const mpz_t base) {
    assert(mpz_divisible_p(x,base));mpz_divexact(y,x,base);
}
static int prime(unsigned p0) {
    for(unsigned d=2;d*d<=p0;d++) if(!(p0%d)) return 0;
    return p0>=2;
}
static void init_rows(unsigned n) {
    /* NQ d=17 r=2 a=3 k=36. m=5*13, U=289, H=5. */
    unsigned found=0;
    mpz_set_ui(M,1);
    for(unsigned h=1;h<289 && found<n;h++) {
        if(h%65<=10 || !prime(65*h+1)) continue;
        mpz_set_ui(row[found],65*h+1);
        mul(M,M,row[found]);found++;
    }
    assert(found==n);
    mpz_ui_pow_ui(tmp,65,3*n);assert(mpz_cmp(M,tmp)<0);
    powi(P,M,36);mul(Q,P,P);mpz_ui_pow_ui(W,2,2*n);
    zero(X);zero(E);
    for(unsigned i=0;i<n;i++) {
        powi(buf,row[i],72);exact(lift[i],Q,buf);
        assert(mpz_invert(tmp,lift[i],buf));
        mul(lift[i],lift[i],tmp); /* CRT indicator for position i */
        mpz_sub_ui(tmp,row[i],1);mpz_addmul(X,lift[i],tmp);
        mpz_addmul_ui(E,lift[i],1u<<i);
    }
    mod(X,X,Q);mod(E,E,Q);set(Y,one);
    for(int round=0;round<2;round++) {
        zero(buf);
        for(unsigned i=3;i<=6;i++) {
            powi(tmp,X,i);powi(test,Y,6-i);mul(tmp,tmp,test);
            mpz_bin_uiui(test,6,i);mpz_addmul(buf,tmp,test);
        }
        add(tmp,X,Y);powi(tmp,tmp,6);sub(tmp,tmp,buf);
        mod(Y,tmp,Q);mod(X,buf,Q);
    }
    add(tmp,X,Y);exact(K,tmp,P);
    assert(mpz_invert(inv,K,P));
    assert(mpz_invert(buf,W,Q));mul(C,X,buf);mod(C,C,Q);
    mul(tmp,E,C);mul(tmp,tmp,inv);mod(R,tmp,P);
    mul(H,K,R);mpz_submul(H,E,C);exact(H,H,P);
}
/* Compute B_d(I,J;t) from the other factor, with no division. */
static void cross(mpz_t out,unsigned I,unsigned J,unsigned r) {
    assert(!(I&J));zero(out);
    for(unsigned i=0;i<3;i++) if((I>>i)&1)
        for(unsigned j=0;j<3;j++) if((J>>j)&1) {
            unsigned k=3-i-j;
            if(prec[r]==2) mul(tmp,a[k],a[k]); else mul(tmp,a[k],p[i]);
            mul(tmp,tmp,coef[SEL][i]);mpz_addmul(out,tmp,coef[r][j]);
        }
}
static void projection(unsigned J,unsigned r) {
    cross(D,7^J,J,r);cross(buf,J,7^J,r);sub(D,D,buf);
}
static void trial(unsigned n,unsigned x,unsigned y) {
    const unsigned result[]={x,y,(1u<<n)-1};
    for(unsigned j=0;j<3;j++) {set(a[j],one);zero(val[SEL][j]);}
    for(unsigned i=0;i<n;i++) {
        unsigned j=((x>>i)&1)?0:((y>>i)&1)?1:2;
        mul(a[j],a[j],row[i]);
        for(unsigned l=j;l<2;l++) add(val[SEL][l],val[SEL][l],lift[i]);
    }
    set(val[SEL][2],one);
    for(unsigned j=0;j<3;j++) {
        powi(a[j],a[j],36);exact(p[j],P,a[j]);
        mod(val[SEL][j],val[SEL][j],Q);
        mul(tmp,val[SEL][j],E);mod(val[WEIGHT][j],tmp,Q);
        mul(tmp,val[WEIGHT][j],C);mul(tmp,tmp,inv);mod(val[ROUND][j],tmp,P);
        mul(tmp,W,val[ROUND][j]);mpz_cdiv_q(tmp,tmp,P);
        assert(!mpz_cmp_ui(tmp,result[j]));
        for(unsigned l=0;l<3;l++) {
            if(j) sub(entry[l][j],val[l][j],val[l][j-1]);
            else set(entry[l][j],val[l][j]);
            powi(tmp,p[j],prec[l]);exact(coef[l][j],entry[l][j],tmp);
            powi(tmp,a[j],prec[l]);assert(mpz_cmpabs(coef[l][j],tmp)<0);
        }
    }
    eq(val[ROUND][2],R);
    for(unsigned j=0;j<2;j++) {
        unsigned J=j?3:1;
        mpz_srcptr s=val[SEL][j],u=val[WEIGHT][j],z=val[ROUND][j];
        cross(buf,J,7^J,SEL);mul(tmp,s,s);sub(tmp,s,tmp);mul(test,buf,Q);eq(tmp,test);
        projection(J,WEIGHT);mpz_neg(g,D);assert(mpz_sgn(g)>=0);
        mul(tmp,s,E);sub(tmp,tmp,u);mul(test,g,Q);eq(tmp,test);
        projection(J,ROUND);mul(tmp,s,R);sub(tmp,z,tmp);mul(test,D,P);eq(tmp,test);
        mul(test,K,D);mpz_addmul(test,s,H);mul(buf,C,g);mpz_addmul(test,P,buf);
        add(direct,X,Y);mul(direct,direct,z);mul(tmp,u,C);mpz_submul(direct,tmp,P);
        mul(test,test,Q);eq(test,direct);
    }
    cross(buf,1,4,SEL);mul(test,buf,Q);
    mul(tmp,val[SEL][0],val[SEL][1]);sub(tmp,val[SEL][0],tmp);eq(tmp,test);
}
#include "row_dag.h"
int main(int argc,char **argv) {
    if(argc>2 || (argc==2 && strcmp(argv[1],"binary") && strcmp(argv[1],"groups") && strcmp(argv[1],"packed") && strcmp(argv[1],"packed-groups"))) return 2;
    mpz_inits(X,Y,M,P,Q,K,C,E,W,R,H,inv,buf,tmp,one,D,g,test,direct,NULL);
    mpz_set_ui(one,1);
    for(int i=0;i<4;i++) mpz_inits(row[i],lift[i],NULL);
    for(int i=0;i<3;i++) {
        mpz_inits(a[i],p[i],NULL);
        for(int j=0;j<3;j++) mpz_inits(coef[i][j],entry[i][j],val[i][j],NULL);
    }
    unsigned trials=0;
    for(unsigned n=1;n<=4;n++) {
        init_rows(n);
        for(unsigned y=n==1?0:(1u<<(n-1));y<(1u<<n);y++)
            for(unsigned x=0;x<=y;x++) if(!(x&~y)) {trial(n,x,y);trials++;}
    }
    assert(trials==81);if(argc==1) printf("%u actual NQ word inclusions passed\n",trials);
    trial(4,5,13);
    if(argc==1 || !strcmp(argv[1],"binary")) compile_example(1,argc==2);
    if(argc==1 || !strcmp(argv[1],"groups")) compile_example(0,argc==2);
    window=8;
    if(argc==1 || !strcmp(argv[1],"packed")) compile_example(1,argc==2);
    if(argc==1 || !strcmp(argv[1],"packed-groups")) compile_example(0,argc==2);
    for(int i=0;i<3;i++) {
        mpz_clears(a[i],p[i],NULL);
        for(int j=0;j<3;j++) mpz_clears(coef[i][j],entry[i][j],val[i][j],NULL);
    }
    for(int i=0;i<4;i++) mpz_clears(row[i],lift[i],NULL);
    mpz_clears(X,Y,M,P,Q,K,C,E,W,R,H,inv,buf,tmp,one,D,g,test,direct,NULL);
}
