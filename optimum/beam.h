/* Optional nonuniform search. Smallest residuals at each cost win.
   Pruning to a fixed beam precludes a global minimality claim. */
enum { KEEP=12, LEVELS=1024 };
typedef struct {unsigned prev,price,f,d;} Move;
static Move parents[LEVELS][KEEP];
typedef struct {mpz_t values[KEEP]; unsigned n;} Fringe;
static Fringe fronts[3];
static void offer(Fringe *q0,Move *path,mpz_srcptr x,Move move) {
    unsigned at=q0->n;
    if(at==KEEP && mpz_cmp(x,q0->values[KEEP-1])>=0) return;
    while(at && mpz_cmp(x,q0->values[at-1])<0) at--;
    if(at && mpz_cmp(x,q0->values[at-1])==0) return;
    if(q0->n<KEEP) q0->n++;
    for(unsigned i=q0->n-1;i>at;i--) {
        mpz_swap(q0->values[i],q0->values[i-1]);path[i]=path[i-1];
    }
    mpz_set(q0->values[at],x);path[at]=move;
}
static void beam_field(unsigned field) {
    mpz_t div0;
    mpz_init(div0);
    for(int t=0;t<3;t++){
        fronts[t].n=0;
        for(int i=0;i<KEEP;i++) mpz_init(fronts[t].values[i]);
    }
    set(fronts[0].values[0],tmp);fronts[0].n=1;
    unsigned level;
    for(level=0;;level++) {
        assert(level+2<LEVELS);
        Fringe *cur=&fronts[level%3];
        if(cur->n && mpz_cmp_ui(cur->values[0],base)<=0) break;
        for(unsigned i=0;i<cur->n;i++) {
            mpz_srcptr x=cur->values[i];
            if(mpz_cmp_ui(x,2*base)<=0) {
                unsigned d=(unsigned)mpz_get_ui(x)-base;
                mpz_set_ui(div0,base);
                offer(&fronts[(level+1)%3],parents[level+1],div0,(Move){i,1,1,d});
            }
            for(unsigned f=base;f>=2;f--) {
                unsigned d=(unsigned)mpz_tdiv_q_ui(div0,x,f);
                if(!d) offer(&fronts[(level+1)%3],parents[level+1],div0,(Move){i,1,f,0});
                /* Keep two endpoints of the allowed correction interval. */
                if(d && mpz_cmp_ui(div0,1)>0)
                    offer(&fronts[(level+2)%3],parents[level+2],div0,(Move){i,2,f,d});
                if(d+f<=base) {
                    unsigned sub0=(base-d)/f;
                    if(mpz_cmp_ui(div0,sub0+1)>0) {
                        mpz_sub_ui(div0,div0,sub0);
                        offer(&fronts[(level+2)%3],parents[level+2],div0,
                              (Move){i,2,f,d+sub0*f});
                    }
                }
            }
        }
        cur->n=0;
    }
    unsigned seed0=mpz_get_ui(fronts[level%3].values[0]),id=0;
    assert(seed0>=2 && seed0<=base);
    while(level) {
        Move m=parents[level][id];
        if(m.f!=1) {push_token(field,seed0,m.f,TIMES);seed0=0;}
        if(m.d) {push_token(field,seed0,m.d,PLUS);seed0=0;}
        id=m.prev;level-=m.price;
    }
    for(int t=0;t<3;t++) for(int i=0;i<KEEP;i++) mpz_clear(fronts[t].values[i]);
    mpz_clear(div0);
}
