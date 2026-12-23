/* A handful of GMP remainders supplies all small divisors. Each bucket
   is an exact common multiple and fits unsigned long. */
static unsigned long bucket[129];
static unsigned bucket_of[129],nb;
static uint64_t reciprocal[129];
static unsigned char coprime[129][129];
static unsigned gcd0(unsigned x,unsigned y) {
    while(y){unsigned a0=x%y;x=y;y=a0;}
    return x;
}
static void init_residues(void) {
    for(unsigned f=128;f>=2;f--){
        unsigned j=0;
        for(;j<nb;j++){
            unsigned q=f/gcd0(bucket[j]%f,f);
            if(bucket[j]<=ULONG_MAX/q){bucket[j]*=q;break;}
        }
        if(j==nb) bucket[nb++]=f;
        bucket_of[f]=j;
        reciprocal[f]=UINT64_MAX/f;
        for(unsigned k0=2;k0<=128;k0++) coprime[f][k0]=gcd0(f,k0)==1;
    }
}
static unsigned small_rem(uint64_t value,unsigned f) {
    /* The reciprocal is low by at most 2^-64, even for a power of two. */
    uint64_t q=((__uint128_t)value*reciprocal[f])>>64;
    unsigned d=(unsigned)(value-q*f);
    return d>=f?d-f:d;
}
static void residue_check(void) {
    for(unsigned f=2;f<=128;f++) {
        assert(!(bucket[bucket_of[f]]%f));
        for(unsigned i=0;i<256;i++){
            uint64_t v[]={i,UINT64_MAX-i,UINT64_C(11400714819323198485)*i};
            for(unsigned j=0;j<3;j++) assert(small_rem(v[j],f)==v[j]%f);
        }
    }
}
