/* Exact evaluation of private linear chains of *small and +small.
   The trace is bounded even if it ends at a shared interior.
   A successful chain consumes k >=1 private gates plus one uint32 source.
   Its value needs at most k+1 32-bit limbs, hence <=4*k tape words. */
static unsigned mixed_literal(const Gate *g, const Wire *w, uint32_t id,uint16_t *d){
    enum { MAX_AFFINE=192 };
    uint32_t factor[MAX_AFFINE],limb[MAX_AFFINE+1];
    unsigned char op[MAX_AFFINE];
    unsigned k=0;
    while(!w[id].small){
        if(k==MAX_AFFINE || (k && w[id].many!=1)) return 0;
        Gate t=g[id-2];
        if(!w[t.b].small) {uint32_t m=t.a;t.a=t.b;t.b=m;}
        if(!w[t.b].small) return 0;
        factor[k]=w[t.b].value;op[k++]=(unsigned char)t.op;id=t.a;
    }
    if(k<3) return 0;
    unsigned m=1;
    limb[0]=w[id].value;
    while(k){
        k--;
        uint64_t c=op[k]==PLUS?factor[k]:0;
        uint32_t f=op[k]==PLUS?1:factor[k];
        for(unsigned j=0;j<m;j++){
            uint64_t y=(uint64_t)limb[j]*f+c;
            limb[j]=(uint32_t)y;c=y>>32;
        }
        if(c) limb[m++]=(uint32_t)c;
    }
    for(unsigned j=0;j<m;j++){
        d[2*j]=(uint16_t)limb[j];d[2*j+1]=(uint16_t)(limb[j]>>16);
    }
    unsigned count=2*m;
    while(count>1 && !d[count-1]) count--;
    return count;
}
