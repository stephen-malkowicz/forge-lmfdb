/* Deterministic backward choice of up to three table factors. Compare
   integer powers. A step costs d multiplies and at most one addition. */
typedef struct {unsigned n,fac[3],addend,product;} Chunk;
static Chunk chunks[8192];
static unsigned adaptive;
static int better(unsigned y,unsigned price,Chunk b0) {
    unsigned cost=b0.n+(b0.addend!=0);
    if(y==b0.product) return price<cost;
    if(price==cost) return y>b0.product;
    /* 128^12 fits in 128 bits. */
    __uint128_t a1=1,a2=1;
    for(unsigned i=0;i<cost;i++) a1*=y;
    for(unsigned i=0;i<price;i++) a2*=b0.product;
    return a1>a2;
}
static Chunk choose_step(mpz_srcptr z) {
    unsigned list[129][6],cnt[129]={0};
    assert(base<=128 && mpz_cmp_ui(z,base)>0);
    unsigned rem=mpz_fdiv_ui(z,base);
    Chunk best={1,{base,0,0},rem,base};
    if(!rem) return best;
    unsigned long residues[129];
    for(unsigned i=0;i<nb;i++) residues[i]=mpz_fdiv_ui(z,bucket[i]);
    unsigned upper=base*base*base;
    if(mpz_cmp_ui(z,upper)<=0) upper=mpz_get_ui(z);
    /* Bucket by admissible additive correction, then try the six
       largest divisors over the range [ceil(base/4),base]. */
    for(unsigned f=base;f>=2;f--) {
        unsigned r=small_rem(residues[bucket_of[f]],f);
        if(!r && better(f,1,best)) best=(Chunk){1,{f,0,0},0,f};
        if(4*f>=base) for(unsigned d=r;d<=base;d+=f)
            if(cnt[d]<6) list[d][cnt[d]++]=f;
    }
    for(unsigned d=0;d<=base;d++) {
        unsigned m=cnt[d];unsigned *u=list[d];
        for(unsigned i=0;i<m;i++) for(unsigned j=i;j<m;j++) {
            unsigned f=u[i]*u[j];
            if(f+d>upper || (!coprime[u[i]][u[j]] && !mpz_congruent_ui_p(z,d,f))) continue;
            if(better(f,2+(d!=0),best)) best=(Chunk){2,{u[i],u[j],0},d,f};
            for(unsigned l=j;l<m;l++) {
                unsigned g0=f*u[l];
                if(g0+d<=upper && better(g0,3+(d!=0),best) &&
                   ((coprime[u[i]][u[l]] && coprime[u[j]][u[l]]) || mpz_congruent_ui_p(z,d,g0)))
                    best=(Chunk){3,{u[i],u[j],u[l]},d,g0};
            }
        }
    }
    return best;
}
static void variable_field(unsigned j) {
    unsigned m=0;
    while(mpz_cmp_ui(tmp,base)>0) {
        assert(m<8192);
        Chunk c=choose_step(tmp);chunks[m++]=c;
        mpz_sub_ui(tmp,tmp,c.addend);
        assert(mpz_divisible_ui_p(tmp,c.product));
        mpz_divexact_ui(tmp,tmp,c.product);
    }
    unsigned seed=mpz_get_ui(tmp); assert(seed && seed<=base);
    while(m) {
        Chunk c=chunks[--m];
        for(unsigned i=0;i<c.n;i++) {
            if(seed==1) seed=c.fac[i];
            else {push_token(j,seed,c.fac[i],TIMES);seed=0;}
        }
        if(c.addend) {push_token(j,seed,c.addend,PLUS);seed=0;}
    }
    assert(!seed);
}
