/* Stage-local menu optimization. One possible crossing field. For each
   suffix budget the longest prefix fitting the first stage determines
   whether a compatible suffix can fit the second. */
typedef struct {
    Dict d;
    unsigned len,late,code;
} RowSet;
typedef struct {RowSet *p;unsigned n,min;} Catalog;
typedef struct {unsigned reach;const RowSet *row;} Edge;
static uint64_t joins,partitions;
static unsigned groups;
static void catalogs(Catalog *v,unsigned cap) {
    static RowSet none={127,0,0,0};
    v[0]=(Catalog){&none,1,7};
    for(unsigned s=1;s<ALL;s++){
        unsigned j=__builtin_ctz(s),prev=s^(1u<<j);
        v[s]=(Catalog){NULL,0,MAX_STEPS};
        if(!v[prev].n) continue;
        v[s].p=malloc((size_t)v[prev].n*(horizon+1)*sizeof(RowSet));
        assert(v[s].p);
        for(unsigned t=0;t<=horizon;t++){
            const Option *o=&menu[j][t];
            if(!o->n) continue;
            Dict d=0;
            for(unsigned a0=0;a0<o->n;a0++) d|=inputs0(o->head[a0]);
            for(unsigned k0=0;k0<v[prev].n;k0++){
                RowSet x=v[prev].p[k0];
                x.len+=o->n;x.d|=d;x.late+=t;x.code|=t<<(3*j);
                unsigned cost=x.len+pop(x.d);
                if(cost>cap+15) continue;
                v[s].min=clip(v[s].min,cost);
                v[s].p[v[s].n++]=x;
            }
        }
    }
}
static void find_edges(Edge *e,const Catalog *c,const Dict *use,unsigned budget,
                       unsigned lim,unsigned extra,unsigned *count0) {
    for(unsigned k0=0;k0<c->n;k0++){
        const RowSet *row=&c->p[k0];
        unsigned t=row->late;
        if(t>extra) continue;
        unsigned a0=e[t].reach+1;
        if(a0>lim || row->len+a0+pop(row->d|use[a0])>budget) continue;
        (*count0)++;
        unsigned hi=lim;
        while(hi>a0){
            unsigned x=a0+(hi-a0+1)/2;
            if(row->len+x+pop(row->d|use[x])<=budget) a0=x;
            else hi=x-1;
        }
        e[t]=(Edge){a0,row};
    }
}
static void win(Winner *w,unsigned r,unsigned j,unsigned t,unsigned mask,
                unsigned at,const RowSet *x,const RowSet *y,unsigned k3,
                unsigned f,Dict first,Dict second) {
    unsigned code=x->code|y->code|(t<<(3*j)),off[FIELDS+1]={0};
    Token late[NUMC];unsigned n=0;
    amount=0;
    for(unsigned i=0;i<FIELDS;i++) {
        unsigned v=(code>>(3*i))&7;
        Option *o=&menu[i][v];
        memcpy(stream+amount,o->head,o->n*sizeof(Token));amount+=o->n;
        memcpy(late+n,o->tail,v*sizeof(Token));n+=v;
        off[i+1]=amount;
    }
    unsigned stop=x->len+at,one0=stop+pop(first),two0=amount-stop+pop(second)-f;
    unsigned h=max0(max0(one0,two0),k3+n);
    assert(h<w->h && f<=pop(first&second));
    propose(w,r,n,mask,j,at,stop,f,first,second,h,one0+two0+k3+n,late,off);
}
static void joint_place(Winner *w,unsigned r,unsigned k3) {
    Catalog cat[ALL];
    catalogs(cat,w->h-1);
    groups++;
    for(unsigned j=0;j<FIELDS;j++) for(unsigned t=0;t<=horizon;t++){
        Option *z=&menu[j][t];
        if(!z->n || k3+t>=w->h) continue;
        unsigned m=1u<<j,n=z->n;
        Dict pre[513],rev[513];pre[0]=rev[0]=0;
        for(unsigned i=1;i<=n;i++){
            pre[i]=pre[i-1]|inputs0(z->head[i-1]);
            rev[i]=rev[i-1]|inputs0(z->head[n-i]);
        }
        for(unsigned mask=ALL^m;;mask=(mask-1)&(ALL^m)) {
            Catalog *a0=&cat[mask],*b0=&cat[ALL^m^mask];
            unsigned f=15-__builtin_popcount(mask);
            partitions++;
            while(1){
                unsigned h=w->h-1;
                if(k3+t>h || a0->min>=h || b0->min>h+f ||
                   a0->min+b0->min+n>2*h+f) break;
                unsigned extra=clip(NUMC-1,h-k3-t);
                Edge a1[NUMC]={0},b1[NUMC]={0};
                unsigned count0=0;
                find_edges(a1,a0,pre,h,n,extra,&count0);
                if(!count0) break;
                /* A zero-length piece in stage two is also feasible. */
                find_edges(b1,b0,rev,h+f,n-1,extra,&count0);
                joins+=count0;
                for(unsigned i=0;i<b0->n;i++){
                    const RowSet *row=&b0->p[i];
                    unsigned b=row->late;
                    if(b<=extra && !b1[b].row && row->len+pop(row->d)<=h+f)
                        b1[b].row=row;
                }
                unsigned old=w->h;
                for(unsigned i=1;i<=extra;i++)
                    if(!b1[i].row || b1[i].reach<b1[i-1].reach) b1[i]=b1[i-1];
                for(unsigned i=0;i<=extra;i++){
                    Edge u=a1[i],v=b1[extra-i];
                    if(!u.row || !v.row || u.reach+v.reach<n) continue;
                    unsigned at=u.reach;
                    win(w,r,j,t,mask,at,u.row,v.row,k3,f,u.row->d|pre[at],v.row->d|rev[n-at]);
                    break;
                }
                if(w->h==old) break;
            }
            if(!mask) break;
        }
    }
    for(unsigned i=1;i<ALL;i++) free(cat[i].p);
}

/* Test the catalog join against all row pairs and all prefix cuts.
   Includes empty second pieces, equal-cost ties and infeasible suffixes. */
static uint32_t joint_random(void) {
    static uint32_t s=0x51aa90f3u;
    s^=s<<13;s^=s>>17;s^=s<<5;return s;
}
static void check_edges(void) {
    for(unsigned z=0;z<16000;z++) {
        unsigned n=1+joint_random()%24;
        unsigned h=joint_random()%64,extra=joint_random()%20,f=joint_random()%16;
        RowSet x[9],y[9];
        Catalog ca={x,1+joint_random()%9,0},cb={y,1+joint_random()%9,0};
        for(unsigned i=0;i<18;i++){
            RowSet *v=i<9?&x[i]:&y[i-9];
            v->late=joint_random()%20;v->len=joint_random()%40;
            v->d=127;
            for(unsigned j=0;j<8;j++) v->d|=member(1+joint_random()%128);
        }
        Dict pre[25]={0},rev[25]={0},op[24];
        for(unsigned i=0;i<n;i++) op[i]=member(1+joint_random()%128);
        for(unsigned i=1;i<=n;i++){
            pre[i]=pre[i-1]|op[i-1];
            rev[i]=rev[i-1]|op[n-i];
        }
        int slow=0;
        for(unsigned i=0;i<ca.n;i++) for(unsigned j=0;j<cb.n;j++){
            if(x[i].late+y[j].late>extra) continue;
            for(unsigned at=1;at<=n;at++)
                if(x[i].len+at+pop(x[i].d|pre[at])<=h &&
                   y[j].len+n-at+pop(y[j].d|rev[n-at])<=h+f) slow=1;
        }
        Edge a1[NUMC]={0},b1[NUMC]={0};unsigned count0=0;
        find_edges(a1,&ca,pre,h,n,extra,&count0);
        find_edges(b1,&cb,rev,h+f,n-1,extra,&count0);
        for(unsigned j=0;j<cb.n;j++){
            unsigned t=y[j].late;
            if(t<=extra && !b1[t].row && y[j].len+pop(y[j].d)<=h+f) b1[t].row=&y[j];
        }
        for(unsigned i=1;i<=extra;i++)
            if(!b1[i].row || b1[i].reach<b1[i-1].reach) b1[i]=b1[i-1];
        int fast=0;
        for(unsigned i=0;i<=extra;i++)
            if(a1[i].row && b1[extra-i].row && a1[i].reach+b1[extra-i].reach>=n) fast=1;
        assert(fast==slow);
    }
    puts("16000 catalog joins agreed with exhaustive prefix and row-pair enumeration");
}
