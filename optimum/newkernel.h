/* p0 = x+y. The cubic x^3+6x^2y+15xy^2+20y^3 equals
   p0^3+y*(3*(p0+y)^2+7*y^2). The cube is already built. */
static Pair factor3(Pair p0,Pair y) {
    Pair left=trimul(val0(3),square0(triadd(p0,y)));
    Pair right=trimul(val0(7),square0(y));
    return triadd(cube0(p0),trimul(y,triadd(left,right)));
}
/* True row powers and terminal quotients. No division, shifts, literal
   input gates or comparisons are introduced in the emitted graph. */
static unsigned opt_kernel(void) {
    endlen=len;used=0;memset(slots,0,sizeof slots);
    Pair z=pos(0),unity=pos(1),ww=nr==4?trimul(square0(val0(8)),val0(4)):val0(1u<<(nr*2));
    Pair rr[4],tt[4],hi[4],lo0[4],bb[4],ell[4],ei[4],qq[4][4];
    Pair pp=unity,aggregate=z;
    for(unsigned i=0;i<nr;i++) {
        unsigned r=(unsigned)mpz_get_ui(row[i]);
        assert((r-1)%130==0);
        Pair half=trimul(triadd(square0(val0(8)),unity),val0((r-1)/130));
        Pair r1=trimul(val0(2),half);
        Pair v=triadd(r1,unity);
        Pair p6=square0(cube0(v));
        rr[i]=square0(cube0(p6));pp=trimul(pp,rr[i]);
        Pair scaled=trimul(cube0(half),factor3(v,unity));
        /* 1+6m+15m^2 = (m+1)^2 + m*(14m+4).
           On the second four-row input, 14m+4=64W. */
        Pair yy=(14*(r-1)+4 == (64u<<(2*nr)))
               ?triadd(square0(v),trimul(r1,trimul(square0(val0(8)),ww)))
               :triadd(unity,trimul(r1,triadd(val0(6),trimul(r1,val0(15)))));
        Pair high=trimul(cube0(scaled),val0(1u<<(9-2*nr)));
        tt[i]=trimul(high,factor3(p6,yy));
        hi[i]=paidz(2*i);lo0[i]=paidz(2*i+1);
        aggregate=triadd(aggregate,hi[i]);
        bb[i]=triadd(trimul(trimul(hi[i],ww),rr[i]),lo0[i]);
    }
    Pair shift=smallz(carryK),lk=triadd(trimul(ww,aggregate),shift);
    Pair lc=triadd(aggregate,paidz(2*nr));
    Pair q=square0(pp),kk=minus(trimul(lk,pp)),cc=minus(trimul(lc,q));
    for(unsigned i=0;i<nr;i++) {
        ell[i]=unity;
        for(unsigned j=0;j<nr;j++) if(i!=j) ell[i]=trimul(ell[i],rr[j]);
        /* Reuse L_i b_i in both e_i and K. */
        Pair detail=trimul(ell[i],bb[i]);
        ei[i]=trimul(ell[i],detail);
        kk=triadd(kk,detail);
        cc=triadd(cc,trimul(ei[i],tt[i]));
    }
    Pair cj[4]={0},dip[4]={0};
    for(unsigned i=0;i<nr;i++) for(unsigned j=i+1;j<nr;j++) {
        Pair l=unity;
        for(unsigned k0=0;k0<nr;k0++) if(k0!=i && k0!=j) l=trimul(l,rr[k0]);
        Pair aa=trimul(l,bb[j]),ab=trimul(l,bb[i]);
        cj[i]=triadd(cj[i],aa);cj[j]=triadd(cj[j],ab);
        qq[i][j]=qq[j][i]=trimul(aa,ab);
        Pair delta0=trimul(diff(tt[i],tt[j]),qq[i][j]);
        if(i) dip[i]=triadd(dip[i],delta0);
        dip[j]=diff(dip[j],delta0);
    }
    Pair sel[3],prod[3],selz[3],selh[3],ids[3],gq[3];
    Pair crossq=z;
    for(unsigned m=0;m<3;m++) {
        Pair carry=smallz(carryW[m]);
        Pair delta=carry;
        if(m) {
            sub(tmp,carryW[m],carryW[m-1]);delta=smallz(tmp);
        }
        /* Equation (2) on the new block. delta is the change of
           normalization between the two canonical weighted columns. */
        Pair off=z,dir=z,wi=z,zi=z;
        sel[m]=m?sel[m-1]:z;ids[m]=z;
        if(m<2) gq[m]=z;
        unsigned excluded=0,omitted=0;
        for(unsigned j=0;j<nr;j++) if(!masks[m][j]) {excluded++;omitted=j;}
        if(excluded==1) sel[m]=diff(unity,ei[omitted]);
        for(unsigned i=0;i<nr;i++) if(masks[m][i]) {
            if(!m||!masks[m-1][i]) {
                if(m<2 && excluded!=1) sel[m]=triadd(sel[m],ei[i]);
                Pair weight=val0(1u<<i),act=trimul(weight,tt[i]);
                wi=triadd(wi,trimul(ei[i],weight));
                zi=triadd(zi,trimul(ell[i],act));
                off=triadd(off,trimul(cj[i],act));
            }
        }
        /* Each pair sends equal and opposite terms to its two rows.
           Since sum dip[i]=0, only differences from row zero are needed. */
        int origin=masks[m][0]&&(!m||!masks[m-1][0]);
        for(unsigned i=1;i<nr;i++){
            int coeff=(masks[m][i]&&(!m||!masks[m-1][i])?(1<<i):0)-origin;
            Pair term=trimul(val0((unsigned)abs(coeff)),dip[i]);
            dir=triadd(dir,coeff<0?minus(term):term);
        }
        for(unsigned j=0;j<nr;j++) if(!masks[m][j])
        for(unsigned i=0;i<nr;i++) if(masks[m][i]) {
            if(!m && !masks[1][j]) crossq=diff(crossq,qq[i][j]);
            ids[m]=diff(ids[m],qq[i][j]);
            int delta0=(1<<j)-(1<<i);
            Pair v=trimul(qq[i][j],val0((unsigned)abs(delta0)));
            gq[m]=triadd(gq[m],delta0>0?v:minus(v));
        }
        prod[m]=triadd(m?prod[m-1]:z,diff(wi,trimul(q,delta)));
        selz[m]=triadd(m?selz[m-1]:z,zi);
        Pair head=diff(off,trimul(lk,zi));
        Pair tail=triadd(triadd(trimul(lc,wi),dir),trimul(delta,cc));
        selh[m]=triadd(m?selh[m-1]:z,triadd(head,trimul(pp,tail)));
        if(m<2) gq[m]=diff(triadd(gq[m],carry),trimul(smallz(carryW[2]),sel[m]));
    }
    record(pp);record(kk);record(cc);record(selh[2]);record(prod[2]);record(selz[2]);
    for(int j=0;j<2;j++) {
        record(sel[j]);record(prod[j]);record(selz[j]);
        record(ids[j]);record(gq[j]);record(selh[j]);
    }
    record(crossq);assert(used==38);
    return len-endlen;
}
