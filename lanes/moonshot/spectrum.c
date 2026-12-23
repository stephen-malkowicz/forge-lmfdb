/* Guinand-Weil replay, pinned to the three archived LMFDB rows. */
#define _GNU_SOURCE
#include <complex.h>
#include <fcntl.h>
#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

typedef long double R;
typedef long double complex Z;
#define REQUIRE(test) do { if (!(test)) { fprintf(stderr,"failed at line %d: %s\n",__LINE__,#test);exit(1); } } while(0)
enum { N=100, P=35, M=130, REPS=256 };
static const char *labels[]={"1-1-1.1-r0-0-0","1-5-5.2-r1-0-0","1-5-5.3-r1-0-0"};
static const int counts[]={30,130,129};
static const R pi=3.141592653589793238462643383279502884L;
static const Z chars[]={1,-1,I,-I,0};
typedef struct {R z[3][M]; Z a[3][N+1];} Sample;

static uint64_t seed=38127;
static uint32_t random32(void){
    seed^=seed<<13;seed^=seed>>7;seed^=seed<<17;
    return seed>>32;
}
static uint32_t uniform(uint32_t n){
    uint32_t r;do{r=random32();}while(r<(0u-n)%n);return r%n;
}
static int parse(const char *p,size_t n,Sample *s){
    const char *end=p+n;
    for(int j=0;j<3;j++){
        for(int i=0;i<=counts[j]+N;i++){
            const char *e=memchr(p,'\n',(size_t)(end-p));
            if(!e||e-p>=64||e==p||memchr(p,0,(size_t)(e-p)))return 0;
            char b[64];memcpy(b,p,(size_t)(e-p));b[e-p]=0;
            if(!i){if(strcmp(b,labels[j]))return 0;}
            else if(i<=counts[j]){
                if(strspn(b,"0123456789.")!=strlen(b))return 0;
                char *tail;R v=strtold(b,&tail);
                if(*tail||!(v>0&&v<205)||(i>1&&v<=s->z[j][i-2]))return 0;
                s->z[j][i-1]=v;
            }else{
                static const char *atoms[]={"1","-1","I","-I","0"};
                int k=0;while(k<5&&strcmp(b,atoms[k]))k++;
                if(k==5)return 0;
                s->a[j][i-counts[j]]=chars[k];
            }
            p=e+1;
        }
    }
    return p==end;
}
static void read_sample(const char *path,Sample *s){
    int fd=open(path,O_RDONLY);
    struct stat st;
    REQUIRE(fd>=0&&!fstat(fd,&st)&&S_ISREG(st.st_mode)&&st.st_size>0&&st.st_size<32768);
    size_t n=st.st_size;
    const char *p=mmap(NULL,n,PROT_READ,MAP_PRIVATE,fd,0);
    REQUIRE(p!=MAP_FAILED&&!close(fd)&&parse(p,n,s));
    char buf[32768];Sample tmp;
    for(int i=0;i<1024;i++){
        memcpy(buf,p,n);buf[uniform(n)]=0;
        REQUIRE(!parse(buf,n,&tmp)&&!parse(p,uniform(n),&tmp));
        memcpy(buf,p,n);buf[uniform(n)]^=1u<<uniform(8);
        (void)parse(buf,n,&tmp);
    }
    REQUIRE(!munmap((void *)p,n));
}
static int pp[P],base[P];
static R center[P],amp[P];
static void init(void){
    int k=0;
    for(int n=2;n<=N;n++){
        int p=2,u=n;while(n%p)p++;
        while(u%p==0)u/=p;
        if(u>1)continue;
        REQUIRE(k<P);pp[k]=n;base[k]=p;
        center[k]=logl(n);amp[k]=logl(p)/sqrtl(n);k++;
    }
    REQUIRE(k==P);
}
static R gauss(R t,R w){return expl(-t*t/(2*w*w));}
/* psi(z) by recurrence to Re(z)>=24 and the Bernoulli expansion. */
static R psi_re(Z z){
    R sum=0;
    for(int j=0;j<24;j++)sum-=creall(1/(z+j));
    z+=24;
    Z u=1/(z*z);
    return sum+creall(clogl(z)-0.5L/z-u*(1.L/12+u*(-1.L/120+u*(1.L/252+
               u*(-1.L/240+u*(1.L/132-u*691.L/32760))))));
}
/* Scale the spectral identity by w sqrt(2 pi) so K_ii is near one. */
static void background(int q,R w,int steps,R *out){
    R scale=w*sqrtl(2*pi),a=q==1?.25L:.75L;
    R sum[P]={0};
    for(int j=0;j*w<12*steps;j++){
        R t=(R)j/steps;
        R v=gauss(t*w,1)*(logl(q/pi)+psi_re(a+I*(t/2)));
        for(int i=0;i<P;i++)sum[i]+=(j?1:.5L)*v*cosl(t*center[i]);
    }
    for(int i=0;i<P;i++){
        R pole=(q==1)?2*expl(w*w/8)*coshl(center[i]/2):0;
        out[i]=scale*(pole+sum[i]/(pi*steps));
    }
}
/* Real and imaginary mirror kernels. Inverse used for noise propagation. */
typedef struct{R dir[P][P],inv[P][P],norm;} Matrix;
static void build(Matrix *m,R w,int sign){
    *m=(Matrix){0};
    R b[P][P];
    for(int i=0;i<P;i++){
        m->inv[i][i]=1;
        for(int j=0;j<P;j++)
            b[i][j]=m->dir[i][j]=gauss(center[i]-center[j],w)+sign*gauss(center[i]+center[j],w);
    }
    for(int i=0;i<P;i++){
        R d=b[i][i]; REQUIRE(d>1e-10L);
        for(int j=0;j<P;j++){b[i][j]/=d;m->inv[i][j]/=d;}
        for(int k=0;k<P;k++)if(k!=i){
            R t=b[k][i];for(int j=0;j<P;j++){b[k][j]-=t*b[i][j];m->inv[k][j]-=t*m->inv[i][j];}
        }
    }
    for(int i=0;i<P;i++){
        R norm=0;
        for(int j=0;j<P;j++){
            R v=0;for(int k=0;k<P;k++)v+=m->inv[i][k]*m->dir[k][j];
            REQUIRE(fabsl(v-(i==j))<1e-10L);
            norm+=fabsl(m->inv[i][j]);
        }
        if(norm>m->norm)m->norm=norm;
    }
}
static Z action(Matrix *a,Matrix *b,int i,Z *v,int inverse){
    R x=0,y=0;
    for(int j=0;j<P;j++){
        x+=(inverse?a->inv[i][j]:a->dir[i][j])*creall(v[j]);
        y+=(inverse?b->inv[i][j]:b->dir[i][j])*cimagl(v[j]);
    }
    return x+I*y;
}
static Z nearest(Z z){ /* zero indicates a tie */
    R x=creall(z),y=cimagl(z);
    if(fabsl(x)==fabsl(y))return 0;
    if(fabsl(x)>fabsl(y))return x>0?1:-1;
    return y>0?I:-I;
}
static int roots(int p,int d){
    int n=0;for(int t=0;t<p;t++)n+=((t*t+d)%p)==0;
    return n;
}
/* Absolute majorant for both Fourier tails beyond N. */
static R tail(int i,R w){
    R total=0;
    for(int s=-1;s<=1;s+=2){
        R mu=s*center[i]+w*w/2,z=(logl(N)-mu)/w;
        total+=expl(s*center[i]/2+w*w/8)*w*(mu*sqrtl(pi/2)*erfcl(z/sqrtl(2))+w*gauss(z,1));
    }
    return total;
}
static int target(int i){return pp[i]==base[i]&&pp[i]<=61&&pp[i]!=5;}
static int even_square(Z v){return fabsl(creall(v))>.5L?1:-1;}
static void controls(const Sample *s,R w,R *fine,Matrix *a,Matrix *b){
    for(int k=0;k<=6;k++){
        int cap=k>=5?200:(10<<k);
        R offset=(k==6);
        Z y[P];
        for(int i=0;i<P;i++){
            y[i]=fine[i];
            for(int j=1;j<=2;j++)for(int m=0;m<counts[j];m++){
                if(s->z[j][m]>cap)continue;
                R t=s->z[j][m]+offset;
                y[i]-=w*sqrtl(2*pi)*gauss(t*w,1)*cexpl((j==1?I:-I)*t*center[i]);
            }
        }
        int phase=0,square=0,split=0;
        for(int i=0;i<P;i++)if(target(i)){
            Z v=action(a,b,i,y,1)/amp[i],actual=s->a[1][pp[i]];
            phase+=nearest(v)==actual;
            square+=even_square(v)==actual*actual;
            if(pp[i]>2&&roots(pp[i],1))split+=((even_square(v)==1)==(roots(pp[i],5)>0));
        }
        printf("height=%d offset=%.0Lf phase=%d/17 even_square=%d/17 chart=%d/7\n",cap,offset,phase,square,split);
    }
}
static void run(const Sample *s,int q,R w){
    const int lo=q==1?0:1,hi=q==1?0:2,n=counts[lo]+counts[hi];
    R coarse[P],fine[P],err=0,demote=0;
    background(q,w,16,coarse);background(q,w,32,fine);
    Z y[P],coef[P],idx[2*M][P];
    for(int i=0;i<P;i++){
        err=fmaxl(err,fabsl(fine[i]-coarse[i]));
        coef[i]=amp[i]*s->a[lo][pp[i]];
        y[i]=fine[i]; Z low=y[i];
        for(int j=0;j<n;j++){
            int plus=j<counts[lo];
            R t=plus?s->z[lo][j]:s->z[hi][j-counts[lo]];
            R t0=(double)t;
            Z v=idx[j][i]=w*sqrtl(2*pi)*gauss(t*w,1)*cexpl(I*t*center[i]);
            y[i]-=plus?v:conjl(v);
            Z v0=w*sqrtl(2*pi)*gauss(t0*w,1)*cexpl(I*t0*center[i]);
            low-=plus?v0:conjl(v0);
        }
        demote=fmaxl(demote,cabsl(y[i]-low));
    }
    R resid=0,bound=0;
    for(int i=0;i<P;i++){
        Z v=0;
        for(int k=0;k<P;k++)v+=coef[k]*gauss(center[i]-center[k],w)+
                                     conjl(coef[k])*gauss(center[i]+center[k],w);
        R e=cabsl(v-y[i]);
        if(pp[i]<=(q==1?31:61)){resid=fmaxl(resid,e);bound=fmaxl(bound,tail(i,w));}
        REQUIRE(e<=tail(i,w)+1e-11L);
    }
    printf("q=%d w=%.3Lf nodes=%d residual=%.4Le omitted_majorant=%.4Le grid_delta=%.4Le binary64_delta=%.4Le\n",q,w,n,resid,bound,err,demote);
    REQUIRE(err<1e-11L&&demote<1e-11L&&resid<1e-10L);
    if(q==1)return;
    Matrix a,b;build(&a,w,1);build(&b,w,-1);
    Z test[P],prod[P];
    for(int k=0;k<1024;k++){
        for(int i=0;i<P;i++)test[i]=chars[uniform(5)]*amp[i];
        for(int i=0;i<P;i++)prod[i]=action(&a,&b,i,test,0);
        for(int i=0;i<P;i++)REQUIRE(cabsl(test[i]-action(&a,&b,i,prod,1))<1e-10L);
    }
    int num=0,raw=0,full=0,split=0,chart=0,good=0;
    int bit[P]={0};
    R worst=0,leak=0,amplify=0;
    for(int i=0;i<P;i++)if(target(i)){
        int p=pp[i];
        Z v=action(&a,&b,i,y,1)/amp[i],estimate=nearest(v),actual=s->a[lo][p];
        R delta=cabsl(v-actual),upper=0,l1=0;
        for(int j=0;j<P;j++){
            R d=fmaxl(fabsl(a.inv[i][j]),fabsl(b.inv[i][j]))/amp[i];
            upper+=d*tail(j,w);l1+=d;
        }
        worst=fmaxl(worst,delta);leak=fmaxl(leak,upper);amplify=fmaxl(amplify,l1);
        REQUIRE(delta<=upper+l1*1e-11L);
        num++;raw+=nearest(y[i])==actual;full+=estimate==actual;
        REQUIRE(even_square(v)==actual*actual);
        if(p>2&&roots(p,1)){
            split++;
            chart+=(estimate!=0&&((estimate*estimate==1)==(roots(p,5)>0)));
            bit[i]=even_square(v)==1;good+=bit[i];
        }
        printf("p=%2d raw=%+.4Lf%+.4Lfi deconvolved=%+.6Lf%+.6Lfi error=%.3Le\n",p,
            creall(y[i])/amp[i],cimagl(y[i])/amp[i],creall(v),cimagl(v),delta);
    }
    printf("raw=%d/%d deconvolved=%d/%d joint_root_calls=%d/%d max_error=%.4Le tail_effect_bound=%.4Le l_inf_amplifier=%.4Le\n",
        raw,num,full,num,chart,split,worst,leak,amplify);
    REQUIRE(full==num&&num==17&&chart==split&&split==7&&good==3);
    int pairs=0;
    for(int i=0;i<P;i++)if(target(i)&&pp[i]>2&&roots(pp[i],1)){
        for(int j=0;j<P;j++)if(target(j)&&pp[j]>2&&roots(pp[j],1)){
            int m=pp[i]*pp[j];
            int pass=roots(m,1)&&roots(m,5);
            REQUIRE(pass==bit[i]*bit[j]);pairs+=pass;
        }
    }
    REQUIRE(pairs==9);
    printf("ordered_pairs_including_square_moduli=%d/49\n",pairs);
    controls(s,w,fine,&a,&b);
    /* Permute signs while preserving every magnitude and branch size. */
    int sum=0,signs=0,ties=0,best=0;
    for(int r=0;r<REPS;r++){
        int perm[2*M];for(int j=0;j<n;j++)perm[j]=j;
        for(int j=n-1;j>0;j--){int k=uniform(j+1),v=perm[k];perm[k]=perm[j];perm[j]=v;}
        Z fake[P];int hits=0;
        for(int i=0;i<P;i++){
            R t=0;
            for(int j=0;j<n;j++)t+=(j<counts[lo]?1:-1)*cimagl(idx[perm[j]][i]);
            fake[i]=creall(y[i])-I*t;
        }
        for(int i=0;i<P;i++)if(target(i)){
            Z z=action(&a,&b,i,fake,1)/amp[i];
            Z v=nearest(z),actual=s->a[lo][pp[i]];
            REQUIRE(even_square(z)==actual*actual);
            hits+=v==actual;
            signs+=v*v==actual*actual;
        }
        sum+=hits; ties+=hits>=full;
        if(hits>best)best=hits;
    }
    printf("sign_shuffles=%d mean_phase=%.3f/%d mean_rounded_square=%.3f/%d best_phase=%d ties=%d even_square=17/17\n",
        REPS,(double)sum/REPS,num,(double)signs/REPS,num,best,ties);
}
/* No gap across zero or across two different characters. */
static void gap_ratios(const Sample *s){
    for(int j=0;j<3;j++){
        R sum=0,odd=0,even=0;
        for(int i=2;i<counts[j];i++){
            const R *z=s->z[j];
            R a=z[i]-z[i-1],b=z[i-1]-z[i-2];
            R ratio=fminl(a,b)/fmaxl(a,b);
            REQUIRE(ratio>0 && ratio<=1);
            sum+=ratio;
            if(i%2)odd+=ratio;else even+=ratio;
            R x=(z[i]+1)-(z[i-1]+1),y=(z[i-1]+1)-(z[i-2]+1);
            REQUIRE(fabsl(ratio-fminl(x,y)/fmaxl(x,y))<1e-14L);
        }
        int k=counts[j]-2;
        printf("label=%s ratios=%d mean=%.6Lf alternating=%.6Lf,%.6Lf\n",
               labels[j],k,sum/k,even/((k+1)/2),odd/(k/2));
    }
}
int main(int argc,char **argv){
    REQUIRE(argc==2&&LDBL_MANT_DIG>=64);
    Sample s;read_sample(argv[1],&s);init();gap_ratios(&s);
    for(int i=1;i<=N;i++)REQUIRE(s.a[0][i]==1&&s.a[2][i]==conjl(s.a[1][i]));
    run(&s,1,.09L);run(&s,5,.04L);return 0;
}
