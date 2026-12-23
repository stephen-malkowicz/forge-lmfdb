/* Ordered bands of signed sums. For this fixture each band has spacing
   greater than twice the full mass below it. Interval membership then
   selects at most one candidate per band. */
typedef struct {SignedSum *v;unsigned n,k;mpz_t span,below,sep;} Band;
static Band band[3];
static unsigned lowbits[3],highbits[3];
static _Thread_local mpz_t chain[18],scratch0,sum_gap,lo,hi;
static _Thread_local uint64_t nodes0[18],compares[18],ticket;
static _Thread_local unsigned thread,total_threads,bits0[18];
static void init_bands(void){
    mpz_inits(scratch0,sum_gap,lo,hi,NULL);
    for(int j=0;j<3;j++){
        Band *b0=&band[j];b0->n=1;
        mpz_inits(b0->span,b0->below,b0->sep,NULL);
        if(j) set(b0->below,band[j-1].span);
        set(b0->span,b0->below);
        unsigned idx[19];
        for(int i=0;i<19;i++){
            size_t bits0=mpz_sizeinbase(expected[i],2);
            if((int)(bits0/1400)-1==j) {idx[b0->k++]=i;b0->n*=3;}
        }
        assert(b0->k<=11);
        b0->v=calloc(b0->n,sizeof(*b0->v));assert(b0->v);
        mpz_init(b0->v[0].v);unsigned m=1;
        for(unsigned i=0;i<b0->k;i++){
            mpz_srcptr val0=expected[idx[i]];
            mpz_abs(sum_gap,val0);add(b0->span,b0->span,sum_gap);
            for(unsigned q=0;q<m;q++){
                mpz_init(b0->v[q+m].v);mpz_init(b0->v[q+2*m].v);
                add(b0->v[q+m].v,b0->v[q].v,val0);
                sub(b0->v[q+2*m].v,b0->v[q].v,val0);
            }
            m*=3;
        }
        qsort(b0->v,m,sizeof(SignedSum),compare_sum);
        set(b0->sep,b0->span);
        for(unsigned i=1;i<m;i++){
            sub(sum_gap,b0->v[i].v,b0->v[i-1].v);
            if(mpz_cmp(sum_gap,b0->sep)<0) set(b0->sep,sum_gap);
        }
        add(sum_gap,b0->below,b0->below);assert(mpz_cmp(b0->sep,sum_gap)>0);
    }
    assert(band[0].k+band[1].k+band[2].k==19);
    for(unsigned j=0;j<3;j++){
        Band *b0=&band[j];sub(sum_gap,b0->v[b0->n/2+1].v,b0->below);
        lowbits[j]=mpz_sizeinbase(sum_gap,2);highbits[j]=mpz_sizeinbase(b0->span,2);
    }
    assert(lowbits[0]==1479 && lowbits[1]>1479 && lowbits[2]>1479);
    mpz_clears(scratch0,sum_gap,lo,hi,NULL);
}
/* Does the inclusive positive interval [a,b] contain a signed sum? */
static int overlaps(mpz_srcptr a0,mpz_srcptr b0,int j) {
    Band *b=&band[j];
    sub(lo,a0,b->below);add(hi,b0,b->below);
    unsigned left=0,right=b->n;
    while(left<right){
        unsigned mid=(left+right)/2;
        if(mpz_cmp(b->v[mid].v,lo)<0) left=mid+1;else right=mid;
    }
    if(left==b->n || mpz_cmp(b->v[left].v,hi)>0) return 0;
    if(!j || mpz_cmp(a0,b0)) return 1;
    sub(sum_gap,a0,b->v[left].v);
    return overlaps(sum_gap,sum_gap,j-1);
}
static void explore(unsigned k0,unsigned last){
    if(k0==8 && ticket++%total_threads!=thread) return;
    unsigned shift=last-k0;
    mpz_ptr z=chain[k0+1];
    unsigned threshold=(1478u>>shift)+1;
    nodes0[k0]++;
    for(unsigned i=k0;i;i--){
        if(2*bits0[i]<threshold) break;
        for(unsigned j=i;j;j--){
            if(bits0[i]+bits0[j]<threshold) break;
            for(unsigned op=(bits0[i]+1<threshold);op<=1;op++){
                /* x*1 never increases. x*2 was covered by x+x. */
                if(op && j<=2) continue;
                if(op) mul(z,chain[i],chain[j]);else add(z,chain[i],chain[j]);
                if(mpz_cmp(z,chain[k0])<=0) continue;
                unsigned bits=mpz_sizeinbase(z,2);
                if(bits<threshold) continue;
                bits0[k0+1]=bits;
                if(bits>=1479){
                    compares[k0]++;
                    unsigned b=bits>=lowbits[2]?2:bits>=lowbits[1]?1:0;
                    if(bits<=highbits[b]+1 || bits0[k0]+1>=bits) {
                        sub(scratch0,z,chain[k0]);
                        if(overlaps(scratch0,z,2)) for(unsigned t=0;t<=k0;t++){
                            sub(scratch0,z,chain[t]);assert(!overlaps(scratch0,scratch0,2));
                        }
                    }
                }
                if(k0<last) explore(k0+1,last);
            }
        }
    }
}
static void bands_run(unsigned n) {
    init_bands();
    assert(n>=12 && n<=16);
    uint64_t prefixes=0,large=0;
#ifdef _OPENMP
    int nt=omp_get_max_threads();if(nt>9) nt=9;
#pragma omp parallel num_threads(nt) reduction(+:prefixes,large)
#endif
    {
#ifdef _OPENMP
        thread=omp_get_thread_num();total_threads=omp_get_num_threads();
#else
        thread=0;total_threads=1;
#endif
        mpz_inits(scratch0,sum_gap,lo,hi,NULL);
        for(unsigned i=0;i<18;i++) mpz_init_set_ui(chain[i],i==1);
        bits0[1]=1;ticket=nodes0[n]=compares[n]=0;
        explore(1,n);
        prefixes+=nodes0[n];large+=compares[n];
        for(unsigned i=0;i<18;i++) mpz_clear(chain[i]);
        mpz_clears(scratch0,sum_gap,lo,hi,NULL);
    }
    for(unsigned j=0;j<3;j++){
        Band *b0=&band[j];
        for(unsigned i=0;i<b0->n;i++) mpz_clear(b0->v[i].v);
        free(b0->v);mpz_clears(b0->span,b0->below,b0->sep,NULL);
    }
    printf("{\"explored_depth\":%u,\"gate_floor\":%u,\"stage_floor\":%u,"
            "\"prefixes_last_level\":%"PRIu64",\"large_last_level\":%"PRIu64"}\n",
            n,n+19,(n+21)/3,prefixes,large);
}
