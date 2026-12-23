/* Exact integer checks of Native.md, selected-sum block only. */
#include <gmp.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
static void require(int v){if(!v){fputs("selected sum check failed\n",stderr);exit(1);}}
static uint32_t seed=0xf8bd2c51;
static uint32_t draw(void){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
int main(void){
    mpz_t R,W,M,P,Q,H,U,V,X,Y,C,E,a,x,y,S,T,G,f,t,Z,l,r,tmp,sq;
    mpz_inits(R,W,M,P,Q,H,U,V,X,Y,C,E,a,x,y,S,T,G,f,t,Z,l,r,tmp,sq,NULL);
    unsigned cases=0;
    for(unsigned n=2;n<=80;n++){
        mpz_ui_pow_ui(R,2,n);mpz_sub_ui(R,R,1);
        mpz_ui_pow_ui(W,2,2*n);
        mpz_mul(M,W,R);mpz_mul_ui(M,M,n);mpz_add_ui(M,M,1);
        mpz_pow_ui(P,M,2*n);mpz_mul(Q,P,P);
        mpz_sub_ui(tmp,P,1);mpz_divexact(H,tmp,W);mpz_divexact_ui(U,tmp,n);mpz_divexact(V,tmp,R);
        mpz_mul_ui(X,tmp,n);mpz_add(Y,Q,P);mpz_sub(Y,Y,X);mpz_mul_ui(C,H,n);
        mpz_mul(l,C,W);require(!mpz_cmp(l,X)&&mpz_cmp(Y,Q)<0&&mpz_sgn(Y)>0);
        unsigned b=(unsigned)mpz_fdiv_q_ui(a,R,n);
        require(b!=0);mpz_add(E,a,P);mpz_submul_ui(E,U,b);
        require(mpz_cmp(E,P)<0&&mpz_sgn(E)>0);
        for(unsigned it=0;it<20;it++){
            mpz_set_ui(x,draw());mpz_mod(x,x,R);mpz_add_ui(x,x,1);
            mpz_set_ui(y,draw());mpz_mod(y,y,R);mpz_add_ui(y,y,1);
            if(!it){mpz_set_ui(x,1);mpz_set(y,R);}
            if(mpz_cmp(x,y)>0)mpz_swap(x,y);
            mpz_set(S,P);mpz_submul(S,x,V);mpz_set(T,P);mpz_submul(T,y,V);
            if(mpz_cmp(x,R)<0){mpz_mul(sq,S,S);mpz_sub(sq,sq,S);require(mpz_sgn(sq)>0&&mpz_cmp(sq,Q)<0);}
            for(unsigned which=0;which<4;which++){
                if(!which){mpz_set_ui(G,1);mpz_set_ui(f,n);mpz_set_ui(t,0);}
                else if(which==1){mpz_set(G,E);mpz_set(f,R);mpz_set_ui(t,n-b);}
                else{
                    mpz_srcptr m=which==2?S:T;
                    mpz_mul(G,E,m);mpz_set(f,which==2?x:y);
                    mpz_sub(t,R,f);mpz_addmul_ui(t,m,n-b);
                }
                mpz_mul_ui(l,G,n);mpz_mul(r,P,t);mpz_add(r,r,f);
                require(!mpz_cmp(l,r)&&mpz_cmp(G,Q)<0);
                mpz_mul(Z,f,H);require(mpz_cmp(Z,P)<0&&mpz_sgn(Z)>0);
                mpz_add(l,X,Y);mpz_mul(l,l,Z);mpz_mul(tmp,C,P);mpz_submul(l,tmp,G);
                mpz_set(r,Z);mpz_submul(r,H,t);mpz_mul(r,r,Q);
                require(!mpz_cmp(l,r));
                mpz_mul(l,W,Z);mpz_cdiv_q(r,l,P);require(!mpz_cmp(r,f));
                cases++;
            }
        }
    }
    mpz_clears(R,W,M,P,Q,H,U,V,X,Y,C,E,a,x,y,S,T,G,f,t,Z,l,r,tmp,sq,NULL);
    printf("{\"widths\":79,\"selected_sum_checks\":%u}\n",cases);
    return 0;
}
