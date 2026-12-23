/* Minimum absolute nonempty {-1,0,1} sum of 19 targets. */
typedef struct {mpz_t v;int empty;} SignedSum;
static int compare_sum(const void *a0,const void *b0){
    const SignedSum *u=a0,*v=b0;
    return mpz_cmp(u->v,v->v);
}
static void sums(SignedSum *v,unsigned n,unsigned start,unsigned count) {
    mpz_init_set_ui(v[0].v,0);v[0].empty=1;
    unsigned m=1;
    for(unsigned j=start;j<start+count;j++){
        for(unsigned i=0;i<m;i++){
            mpz_init(v[i+m].v);mpz_init(v[i+2*m].v);
            add(v[i+m].v,v[i].v,expected[j]);
            sub(v[i+2*m].v,v[i].v,expected[j]);
        }
        m*=3;
    }
    assert(m==n);qsort(v,n,sizeof(*v),compare_sum);
}
static void floor_run(void){
    enum {M1=19683,M2=59049};
    SignedSum *u=calloc(M1,sizeof(*u)),*v=calloc(M2,sizeof(*v));
    assert(u&&v);
    sums(u,M1,0,9);sums(v,M2,9,10);
    mpz_t gap,x0;mpz_inits(gap,x0,NULL);
    mpz_abs(gap,expected[0]);
    for(unsigned i=0,j=0;i<M1;i++){
        while(j<M2 && mpz_cmp(v[j].v,u[i].v)<0) j++;
        for(unsigned k0=j?j-1:0;k0<M2 && k0<=j+1;k0++){
            if(u[i].empty && v[k0].empty) continue;
            sub(x0,u[i].v,v[k0].v);mpz_abs(x0,x0);
            if(mpz_cmp(x0,gap)<0) set(gap,x0);
        }
    }
    assert(mpz_sgn(gap)>0);
    mpz_set_ui(x0,2);
    unsigned g0=1;
    while(mpz_cmp(x0,gap)<0){mul(x0,x0,x0);g0++;}
    printf("{\"outputs\":19,\"signed_vectors\":%llu,\"separation_bits\":%zu,"
           "\"first_large_gate\":%u,\"gate_floor\":%u,\"stage_floor\":%u}\n",
           (unsigned long long)M1*M2-1,mpz_sizeinbase(gap,2),g0,g0+18,(g0+20)/3);
    for(unsigned i=0;i<M1;i++) mpz_clear(u[i].v);
    for(unsigned i=0;i<M2;i++) mpz_clear(v[i].v);
    free(u);free(v);mpz_clears(gap,x0,NULL);
}
