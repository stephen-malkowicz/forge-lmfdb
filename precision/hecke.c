/* Exact trace control for the degree-two coefficient field at level 23.
   Build with cc -std=c17 -O3 -Wall -Wextra -Werror hecke.c -lm -o hecke
   Usage: ./hecke [traces basis] with immutable, whitespace-separated files.
   The only floating-point arithmetic is the descriptive entropy report.

   u^2 = 1-u.  Write a_n = x_n + u y_n.  T_n = Tr(a_n), B_n = Tr(u a_n).
   The trace matrix [[2,-1],[-1,3]] has determinant 5.  The input includes
   1,000 traces and just the first 99 pairs of basis coordinates. */
#define _GNU_SOURCE
#include <err.h>
#include <fcntl.h>
#include <inttypes.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

enum { LIMIT=1000, N=LIMIT/2, CERT=99, LEVEL=23, MAX_MOD=125,
       MAX_P=31, MAX_Q=LIMIT/3, MAX_EDGES=MAX_P*MAX_Q };
typedef int64_t Z;
static Z t[LIMIT+1], b[N+1], x[N+1], y[N+1];

/* Checks stay active under NDEBUG. Bound every parsed scalar by 999.
   The product of two divided defects then fits comfortably in int64_t. */
#define CHECK(cond) do { if (!(cond)) errx(1,"line %d: %s",__LINE__,#cond); } while (0)

static int space(unsigned char c) {
    return c==' ' || (c>='\t' && c<='\r');
}
static void load(const char *path, Z *out, size_t count) {
    struct stat st;
    int fd=open(path,O_RDONLY|O_NOFOLLOW|O_NONBLOCK|O_CLOEXEC);
    if(fd<0 || fstat(fd,&st)<0) err(2,"%s",path);
    if(!S_ISREG(st.st_mode) || st.st_size<=0 || st.st_size>65536)
        errx(2,"%s: expected a nonempty regular file of at most 65536 bytes",path);
    size_t n=(size_t)st.st_size;
    const unsigned char *a=mmap(NULL,n,PROT_READ,MAP_PRIVATE,fd,0);
    if(a==MAP_FAILED) err(2,"%s",path);
    if(close(fd)) err(2,"close");
    size_t i=0;
    for(size_t k=0;k<count;k++) {
        while(i<n && space(a[i])) i++;
        int neg=i<n && a[i]=='-';
        i+=(size_t)neg;
        if(i==n || a[i]<'0' || a[i]>'9') errx(2,"%s: invalid token %zu",path,k+1);
        int value=0;
        while(i<n && a[i]>='0' && a[i]<='9') {
            value=10*value+a[i++]-'0';
            if(value>999) errx(2,"%s: token %zu out of range",path,k+1);
        }
        if(i<n && !space(a[i])) errx(2,"%s: invalid byte at %zu",path,i);
        out[k]=neg?-value:value;
    }
    while(i<n && space(a[i])) i++;
    if(i!=n) errx(2,"%s: trailing data at %zu",path,i);
    if(munmap((void *)a,n)) err(2,"munmap");
}

static int prime(int n) {
    if(n<2) return 0;
    for(int j=2;j*j<=n;j++) if(n%j==0) return 0;
    return 1;
}
static int mod(Z z,int m) { return (int)((z%m+m)%m); }
static void recover(Z T,Z B,Z *X,Z *Y) {
    CHECK((3*T+B)%5==0 && (T+2*B)%5==0);
    *X=(3*T+B)/5;
    *Y=(T+2*B)/5;
}
static void decode(const Z *cert) {
    CHECK(t[1]==2 && t[2]==-1);
    for(int n=1;n<=N;n++) {
        b[n]=t[2*n]+(n%2==0 ? 2*t[n/2] : 0);
        recover(t[n],b[n],&x[n],&y[n]);
        CHECK(2*x[n]-y[n]==t[n] && 3*y[n]-x[n]==b[n]);
        if(n<=CERT) CHECK(x[n]==cert[2*n-2] && y[n]==cert[2*n-1]);
    }
}
static Z product_trace(int i,int j) {
    Z s=0;
    for(int d=1;d<=i;d++)
        if(i%d==0 && j%d==0 && d%LEVEL!=0) s+=d*t[i*j/(d*d)];
    return s;
}

/* Test the integral identities by multiplying in Z[u]/(u^2+u-1).
   The anchor inverse uses one more factor of 5 in the input precision. */
static uint32_t rnd(void) {
    static uint32_t s=0x23f0ca11u;
    s^=s<<13; s^=s>>17; s^=s<<5;
    return s;
}
static void ring_checks(void) {
    for(int j=0;j<20000;j++) {
        Z a=(int)(rnd()%2001)-1000, c=(int)(rnd()%2001)-1000;
        Z r=(int)(rnd()%2001)-1000, s=(int)(rnd()%2001)-1000;
        Z T=2*a-c,B=3*c-a,U=2*r-s,V=3*s-r;
        Z trace=2*(a*r+c*s)-(a*s+c*r-c*s);
        CHECK(2*trace-T*U==5*c*s);
        int m=1+(int)(rnd()%MAX_MOD);
        Z A,C,R,S;
        recover(mod(T,5*m),mod(B,5*m),&A,&C);
        recover(mod(U,5*m),mod(V,5*m),&R,&S);
        CHECK(mod(A-a,m)==0 && mod(C-c,m)==0 && mod(R-r,m)==0 && mod(S-s,m)==0);
        CHECK(mod(2*trace-T*U-5*C*S,5*m)==0);
    }
}

struct edge { int p,q; Z value; };
static int eligible(int n) {return n>=3 && prime(n) && n!=LEVEL;}
static Z defect(int p,int q) { return 2*t[p*q]-t[p]*t[q]; }
static int anchor(int p) {
    /* For odd primes only. T_(2p) is disjoint from every odd pair target. */
    CHECK(eligible(p) && 2*p<=LIMIT);
    Z num=mod(t[p],25)+2*mod(t[2*p],25);
    CHECK(num%5==0);
    return mod(num/5,5);
}
static void rectangles(void) {
    static struct edge edges[MAX_EDGES];
    static Z val[MAX_P+1][MAX_Q+1];
    static unsigned char seen[MAX_P+1][MAX_Q+1];
    int count[5][5]={0},train=0,covered=0,nz=0,checks=0,obs=0,pred=0;
    Z checksum=0;
    /* A strict upper-triangular table. No transpose completions are used. */
    for(int p=3;p*p<=N;p++) if(eligible(p))
        for(int q=p+1;q*p<=N;q++) if(eligible(q)) {
            Z d=defect(p,q);
            CHECK(d%5==0 && train<MAX_EDGES);
            seen[p][q]=1;
            val[p][q]=d/5;
            edges[train++]=(struct edge){p,q,d/5};
        }
    for(int p=3;p*p<=LIMIT;p++) if(eligible(p))
        for(int q=p+1;q*p<=LIMIT;q++) if(eligible(q) && p*q>N) {
            int guess=mod(13*(t[p]*t[q]+5*anchor(p)*anchor(q)),25);
            CHECK(guess==mod(t[p*q],25));
            pred++;
            count[mod(t[p],5)][mod(t[q],5)]++;
            obs++;
            int ok=0;
            for(int i=0;i<train;i++) {
                struct edge c=edges[i];
                if(c.p==p || c.q==q || c.value%5==0 || !seen[c.p][q] || !seen[p][c.q])
                    continue;
                Z cross=val[p][c.q]*val[c.p][q];
                CHECK(cross%c.value==0);
                CHECK(2*t[p*q]==5*(cross/c.value)+t[p]*t[q]);
                checks++;
                ok=1;
            }
            if(ok) {
                covered++;
                checksum+=t[p*q];
                nz+=defect(p,q)%25!=0;
            }
        }
    int cells=0;
    for(int i=0;i<5;i++) for(int j=0;j<5;j++) cells+=count[i][j]!=0;
    printf("train %d covered %d/%d, nonzero %d, rectangles %d, checksum %"PRId64
           ", anchor %d heldout cells %d\n",train,covered,obs,nz,checks,checksum,pred,cells);
}
static void verify_pairs(void) {
    int pairs=0,hold=0,nonzero=0,hit=0,zeros=0;
    for(int i=1;i<=N;i++) for(int j=i;j<=N && i*j<=LIMIT;j++) {
        Z s=product_trace(i,j);
        Z d=2*s-t[i]*t[j];
        CHECK(d==5*y[i]*y[j]);
        pairs++;
        if(i!=j && i*j>N && eligible(i) && eligible(j)) {
            CHECK(s==t[i*j] && mod(s,5)==mod(3*t[i]*t[j],5));
            hold++;
            nonzero+=d%25!=0;
            zeros+=d==0;
            if(y[i]%5 && y[j]%5) hit++;
        }
    }
    CHECK(hit==nonzero);
    printf("all %d hold %d nonzero mod25 %d exactzero %d check %d\n",
           pairs,hold,nonzero,zeros,hit);
}

static double entropy(const int *q,int n,int r,int *occupied) {
    double h=0;
    *occupied=0;
    for(int i=0;i<n;i++) if(q[i]) {
        double p=(double)q[i]/r;
        h-=p*log2(p);
        (*occupied)++;
    }
    return h;
}
static void census(int m,int primes) {
    int v[MAX_MOD*MAX_MOD]={0},w[MAX_MOD*MAX_MOD]={0},tot=0;
    CHECK(m>=2 && m<=MAX_MOD);
    for(int n=1;n<=N;n++) if(!primes || (prime(n) && n!=LEVEL)) {
        int i=mod(x[n],m),j=mod(y[n],m),s=mod(t[n],m),u=mod(b[n],m);
        v[i*m+j]++;
        w[s*m+u]++;
        tot++;
        Z a,c;
        recover(mod(t[n],5*m),mod(b[n],5*m),&a,&c);
        CHECK(mod(a,m)==i && mod(c,m)==j);
    }
    int o,q;
    double h=entropy(v,m*m,tot,&o),g=entropy(w,m*m,tot,&q);
    CHECK(h+1e-12>=g);
    if(m%5!=0) CHECK(q==o && fabs(h-g)<1e-12);
    printf("sample %s n=%d m=%d occupied %d to %d H=%.12g to %.12g lost %.12g\n",
           primes?"primes":"all",tot,m,o,q,h,g,h-g);
}
int main(int argc,char **argv) {
    if(argc!=1 && argc!=3) errx(2,"usage: %s [traces basis]",argv[0]);
    Z cert[2*CERT];
    load(argc==3?argv[1]:"traces",t+1,LIMIT);
    load(argc==3?argv[2]:"basis",cert,2*CERT);
    ring_checks();
    decode(cert);
    rectangles();
    verify_pairs();
    const int mods[]={2,3,5,7,11,25,125};
    for(int po=0;po<=1;po++) for(size_t i=0;i<sizeof mods/sizeof *mods;i++) census(mods[i],po);
    for(int n=1;n<=8;n++)
        printf("n%d = %"PRId64" + %"PRId64" u,T=%"PRId64" B=%"PRId64"\n",n,x[n],y[n],t[n],b[n]);
    for(int p=3;p*p<=LIMIT;p++) if(eligible(p))
        for(int q=p+1;q*p<=LIMIT;q++) if(eligible(q) && p*q>N && y[p]*y[q]%5) {
            printf("p=%d q=%d t=%"PRId64",%"PRId64" tpq=%"PRId64" D=%"PRId64
                   " y_p=%"PRId64" y_q=%"PRId64"\n",p,q,t[p],t[q],t[p*q],defect(p,q),y[p],y[q]);
            return fflush(stdout)==0?0:1;
        }
    errx(1,"no nonzero held-out example");
}
