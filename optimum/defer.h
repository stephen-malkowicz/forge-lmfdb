/* Small suffix search in the final dictionary {0,...,8}. */
enum { SUFFIX=7, STATES=32768 };
static unsigned horizon=4;
typedef struct { Token head[512],tail[SUFFIX];unsigned n; } Option;
typedef struct { mpz_t z; unsigned cost; Token suffix[SUFFIX]; } Residual;
static Residual states[FIELDS][STATES];
static unsigned state_count[FIELDS];
static Option menu[FIELDS][SUFFIX+1];
static void start_residuals(void) {
    mpz_t v;mpz_init(v);
    for(unsigned j=0;j<FIELDS;j++) {
        static unsigned hash[65536];memset(hash,0,sizeof hash);
        Residual *q=states[j];mpz_init(q[0].z);mpz_abs(q[0].z,src[j]);
        unsigned n=1;
        for(unsigned i=0;i<n;i++) {
            if(q[i].cost==horizon) break;
            for(unsigned op=0;op<=1;op++) for(unsigned d=op?2:1;d<=8;d++) {
                if(op) {if(mpz_tdiv_q_ui(v,q[i].z,d)) continue;}
                else mpz_sub_ui(v,q[i].z,d);
                /* Every step strictly decreases the positive input, so
                   the initial state need not occupy a bucket. */
                unsigned k0=((uint64_t)mpz_get_ui(v)*UINT64_C(11400714819323198485))>>48;
                while(hash[k0] && mpz_cmp(v,q[hash[k0]].z)) k0=(k0+1)&65535;
                if(hash[k0]) continue;
                assert(n<STATES && mpz_cmp_ui(v,128)>0);
                hash[k0]=n;
                mpz_init_set(q[n].z,v);q[n].cost=q[i].cost+1;
                q[n].suffix[0]=(Token){j,0,d,op};
                memcpy(q[n].suffix+1,q[i].suffix,q[i].cost*sizeof(Token));n++;
            }
        }
        state_count[j]=n;
    }
    mpz_clear(v);
}
static void drop_residuals(void) {
    for(unsigned j=0;j<FIELDS;j++)
        for(unsigned i=0;i<state_count[j];i++) mpz_clear(states[j][i].z);
}
#include "memo.h"
enum { NUMC=FIELDS*SUFFIX+1 };
static unsigned paths[FIELDS+1][NUMC],taken[FIELDS+1][NUMC];
static void select_menu(void) {
    for(unsigned j=0;j<=FIELDS;j++)
        for(unsigned c=0;c<NUMC;c++) paths[j][c]=MAX_STEPS;
    paths[0][0]=0;
    for(unsigned j=0;j<FIELDS;j++) for(unsigned c=0;c<NUMC;c++) {
        for(unsigned t=0;t<=SUFFIX && c+t<NUMC;t++) {
            unsigned f=menu[j][t].n;
            if(f && paths[j][c]+f<paths[j+1][c+t]) {
                paths[j+1][c+t]=paths[j][c]+f;taken[j+1][c+t]=t;
            }
        }
    }
}
static unsigned restore(unsigned c,Token *suffix) {
    unsigned order[FIELDS],choice[FIELDS],n=0;
    for(unsigned i=FIELDS;i;i--) {
        unsigned j=i-1,t=taken[i][c];choice[j]=t;c-=t;
        unsigned at=n++;
        while(at && menu[order[at-1]][choice[order[at-1]]].n<menu[j][t].n) {
            order[at]=order[at-1];at--;
        }
        order[at]=j;
    }
    amount=0;unsigned total=0;
    for(unsigned i=0;i<n;i++) {
        unsigned j=order[i],t=choice[j];Option *o=&menu[j][t];
        for(unsigned u=0;u<o->n;u++) {
            stream[amount]=o->head[u];amount++;life[amount]=i+1;
        }
        for(unsigned u=0;u<t;u++) suffix[total++]=o->tail[u];
    }
    return total;
}
