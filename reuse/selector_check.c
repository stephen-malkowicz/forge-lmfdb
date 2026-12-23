/* GMP algebra oracle. Direct Euclidean divisions here are control operations. */
#include <gmp.h>
#include <stdio.h>
#include <stdint.h>
#undef NDEBUG
#include <assert.h>

#define add mpz_add
#define sub mpz_sub
#define mul mpz_mul
#define scale mpz_mul_ui
#define inc mpz_add_ui
#define dec mpz_sub_ui
#define eq(a,b) assert(mpz_cmp((a),(b))==0)
#define mod mpz_mod
static mpz_t P,Q,K,E,C,rho,H,U,D,A,B,b1,b2,V,aux,tmp,prod,unit,code,mult,CRT;
static mpz_t s[2],S[2],qs[3],full[3],z[2],h[2],err[3],lo,hi,w,cut,norm,v,expect;
static int trials;
static void f3(mpz_t out,const mpz_t x,int a,int b) {
    scale(out,x,(unsigned)(a<0?-a:a));
    if(a<0) mpz_neg(out,out);
    if(b<0) dec(out,out,(unsigned)-b); else inc(out,out,(unsigned)b);
}
static void errors(mpz_t out,const mpz_t r) {
    mul(out,r,w); mpz_neg(out,out); mod(out,out,P);
}
static void check(void) {
    ++trials;
    mul(Q,P,P);
    mpz_gcd(tmp,K,P);assert(mpz_cmp_ui(tmp,1)==0);
    assert(mpz_invert(unit,K,P));
    mul(prod,E,C);mul(tmp,prod,unit);mod(rho,tmp,P);
    mul(H,K,rho);sub(H,H,prod);assert(mpz_divisible_p(H,P));mpz_divexact(H,H,P);
    dec(lo,U,1);f3(hi,U,2,-1);mul(D,U,lo);mul(D,D,hi);
    assert(mpz_divisible_p(D,P));mpz_divexact(D,D,P);
    mul(s[0],lo,hi);mul(tmp,U,hi);mpz_ui_sub(s[1],1,tmp);
    f3(qs[0],U,2,-3);f3(qs[1],U,2,1);f3(qs[2],U,-2,1);
    for(int i=0;i<2;i++) {
        f3(tmp,s[i],-2,3);mul(S[i],s[i],s[i]);mul(S[i],S[i],tmp);
    }
    for(int i=0;i<3;i++) {
        int l=i==1,r=i!=0;
        mul(qs[i],qs[i],D);
        dec(tmp,s[r],1);mul(tmp,tmp,s[l]);mul(aux,qs[i],P);eq(aux,tmp);
        f3(lo,s[l],-2,3);f3(hi,s[r],2,1);
        mul(full[i],qs[i],qs[i]);mul(full[i],full[i],hi);
        mul(full[i],full[i],lo);mpz_neg(full[i],full[i]);
        dec(tmp,S[r],1);mul(tmp,tmp,S[l]);mul(aux,full[i],Q);eq(aux,tmp);
    }
    mul(tmp,U,rho);mpz_fdiv_qr(b1,A,tmp,P);
    mul(tmp,U,A);mpz_fdiv_qr(b2,B,tmp,P);
    mul(V,U,b1);add(V,V,b2);
    add(z[0],rho,B);add(z[0],z[0],B);mpz_submul_ui(z[0],A,3);
    add(z[1],rho,A);mpz_submul_ui(z[1],B,2);
    scale(h[0],b1,3);mpz_submul_ui(h[0],V,2);
    scale(h[1],V,2);sub(h[1],h[1],b1);
    mpz_set_ui(w,1);mpz_mul_2exp(w,w,2u*(1+trials%95));
    errors(err[2],rho);
    for(int i=0;i<2;i++) {
        mpz_fdiv_qr(cut,z[i],z[i],P);
        assert(mpz_cmp_si(cut,-3)>=0 && mpz_cmp_ui(cut,2)<=0);
        sub(h[i],h[i],cut);
        mul(tmp,s[i],rho);mpz_addmul(tmp,P,h[i]);eq(tmp,z[i]);
        f3(tmp,s[i],2,-1);mul(tmp,tmp,qs[i]);mul(tmp,tmp,rho);add(tmp,tmp,h[i]);
        mul(expect,tmp,K);mpz_addmul(expect,S[i],H);
        mul(tmp,z[i],K);mpz_submul(tmp,S[i],prod);
        mul(aux,expect,P);eq(tmp,aux);
        /* Normalize selector and then product, independently of formula. */
        mpz_fdiv_qr(cut,norm,S[i],Q);mul(aux,cut,prod);mpz_addmul(expect,aux,P);
        mul(tmp,norm,E);mpz_fdiv_qr(v,norm,tmp,Q);
        mul(aux,v,C);mpz_addmul(expect,aux,P);
        mul(tmp,z[i],K);mpz_submul(tmp,norm,C);mul(tmp,tmp,P);
        mul(aux,expect,Q);eq(tmp,aux);
        errors(err[i],z[i]);
    }
    sub(err[2],err[2],err[1]);sub(err[1],err[1],err[0]);
    mul(tmp,err[0],err[1]);mul(tmp,tmp,err[2]);assert(mpz_divisible_p(tmp,Q));
}
int main(void) {
    mpz_inits(P,Q,K,E,C,rho,H,U,D,A,B,b1,b2,V,aux,tmp,prod,unit,code,mult,CRT,
              lo,hi,w,cut,norm,v,expect,NULL);
    for(int i=0;i<2;i++) mpz_inits(s[i],S[i],z[i],h[i],NULL);
    for(int i=0;i<3;i++) mpz_inits(qs[i],full[i],err[i],NULL);
    const unsigned bases[]={3,5,7,11,13};
    gmp_randstate_t rng;gmp_randinit_default(rng);gmp_randseed_ui(rng,7129);
    for(unsigned power=1;power<=128;power*=2) {
        for(unsigned c=0;c<243;c++) {
            mpz_set_ui(U,0);mpz_set_ui(P,1);
            unsigned mask=c;
            for(unsigned i=0;i<5;i++,mask/=3) {
                mpz_ui_pow_ui(mult,bases[i],power);
                mpz_set_ui(code,mask%3==2);
                if(mask%3==1){inc(code,mult,1);mpz_fdiv_q_2exp(code,code,1);}
                assert(mpz_invert(CRT,P,mult));
                sub(tmp,code,U);mul(tmp,tmp,CRT);mod(tmp,tmp,mult);
                mpz_addmul(U,P,tmp);mul(P,P,mult);
            }
            for(unsigned variant=0;variant<6;variant++) {
                mpz_urandomm(E,rng,P);mpz_urandomm(C,rng,P);
                if(!variant) mpz_set_ui(C,0);
                if(variant==1) inc(K,P,1);
                else do {mpz_urandomm(K,rng,P);mpz_gcd(tmp,K,P);} while(mpz_cmp_ui(tmp,1));
                check();
            }
        }
    }
    printf("%d selector controls passed\n",trials);
    for(int i=0;i<3;i++) mpz_clears(qs[i],full[i],err[i],NULL);
    for(int i=0;i<2;i++) mpz_clears(s[i],S[i],z[i],h[i],NULL);
    mpz_clears(P,Q,K,E,C,rho,H,U,D,A,B,b1,b2,V,aux,tmp,prod,unit,code,mult,CRT,
               lo,hi,w,cut,norm,v,expect,NULL);
    gmp_randclear(rng);
}
