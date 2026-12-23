/* Standalone full periodic-ring verifier for the Forge 2560 response grid.
   gcc -O3 -march=native -std=gnu11 -fopenmp ring_fast.c -o ring_fast
   Requires x86-64 AVX-512 F/BW/VBMI. No dependence on cellular.c or old.case. */
#define _GNU_SOURCE
#include <fcntl.h>
#include <immintrin.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

enum { H=65536, RULES=16, ROW=64+H/8, WIDTH=8*H, STRIDE=WIDTH/64 };
typedef unsigned char B;

static inline B encode(int j,unsigned state){return (B)(state<<(2*(j%3)));}

/* Each vector uses one of three disjoint two-bit fields. A single OR
   of three neighboring vectors forms a six-bit lookup index. */
static inline __m512i step(__m512i left,__m512i center,__m512i right,__m512i table){
    __m512i index=_mm512_ternarylogic_epi32(left,center,right,0xfe);
    return _mm512_permutexvar_epi8(index,table);
}

typedef struct { __m512i l,c; } Window;
typedef struct { __m512i a,b,c; } Triple;
static inline Triple advance(Window *w,Triple r,__m512i a,__m512i b,__m512i c){
    Triple out={step(w->l,w->c,r.a,a),step(w->c,r.a,r.b,b),step(r.a,r.b,r.c,c)};
    w->l=r.b;w->c=r.c;
    return out;
}
/* Site j + STRIDE*k is byte k of vector j. At each end of a lane
   the neighbor is in lane k-1 or k+1 modulo 64. */
static void evolve(__m512i *v,const B *rule,int rounds){
    B lut[3][64],minus[64],plus[64];
    for(int k=0;k<64;k++){
        for(int j=0;j<3;j++){
            int index=encode(j+2,k>>4)|encode(j,(k>>2)&3)|encode(j+1,k&3);
            lut[j][index]=encode(j,rule[k]);
        }
        minus[k]=(k+63)&63;plus[k]=(k+1)&63;
    }
    __m512i t0=_mm512_loadu_si512(lut[0]),t1=_mm512_loadu_si512(lut[1]),t2=_mm512_loadu_si512(lut[2]);
    __m512i prev=_mm512_loadu_si512(minus),next=_mm512_loadu_si512(plus);
    _Static_assert(STRIDE%3==2 && H%4==0,"three columns and four time steps");
    /* Caller provides a whole number of four-step blocks. */
    for(int t=0;t<rounds;t+=4){
        /* Recode the four-vector halos into the fields that would
           have been used on an infinite strip. */
        __m512i x[8],y[6],z[4];
        for(int j=0;j<4;j++){
            __m512i left=_mm512_permutexvar_epi8(prev,v[STRIDE-4+j]);
            x[j]=j==1?_mm512_srli_epi16(left,4):_mm512_slli_epi16(left,2);
            __m512i right=_mm512_permutexvar_epi8(next,v[j]);
            v[STRIDE+j]=j%3?_mm512_srli_epi16(right,2):_mm512_slli_epi16(right,4);
            x[j+4]=v[j];
        }
        v[STRIDE+4]=_mm512_setzero_si512();
        y[0]=step(x[0],x[1],x[2],t0);
        y[1]=step(x[1],x[2],x[3],t1);
        y[2]=step(x[2],x[3],x[4],t2);
        y[3]=step(x[3],x[4],x[5],t0);
        y[4]=step(x[4],x[5],x[6],t1);
        y[5]=step(x[5],x[6],x[7],t2);
        z[0]=step(y[0],y[1],y[2],t1);
        z[1]=step(y[1],y[2],y[3],t2);
        z[2]=step(y[2],y[3],y[4],t0);
        z[3]=step(y[3],y[4],y[5],t1);
        /* x,y,z start at columns -4,-3,-2 respectively. Each Window
           retains the last two columns of one time level. */
        Window a={x[6],x[7]},b={y[4],y[5]},c={z[2],z[3]},
               d={step(z[0],z[1],z[2],t2),step(z[1],z[2],z[3],t0)};
        /* Read through j+6, then emit j..j+2 after four steps. The
           final extra column goes to the disposable right halo. */
        for(int j=0;j<STRIDE;j+=3){
            Triple r={v[j+4],v[j+5],v[j+6]};
            r=advance(&a,r,t0,t1,t2);
            r=advance(&b,r,t2,t0,t1);
            r=advance(&c,r,t1,t2,t0);
            r=advance(&d,r,t0,t1,t2);
            v[j]=r.a;v[j+1]=r.b;v[j+2]=r.c;
        }
    }
}
static int verify(const B *row,int id){
    const size_t len=WIDTH+5*64;
    __m512i *v=mmap(NULL,len,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    if(v==MAP_FAILED){perror("ring scratch");return 2;}
    B *states=(B *)v;
    states[0]=encode(0,2);
    for(int i=1;i<=16;i++)states[i*64]=encode(i,1);
    evolve(v,row,H);
    int first=-1;
    for(int i=0;i<H;i++){
        int flag=(row[64+i/8]>>(i%8))&1;
        if((states[64*(i%STRIDE)+i/STRIDE]==encode(i%STRIDE,3))!=flag && first<0)first=i;
    }
    if(munmap(v,len)){perror("munmap");return 2;}
    if(first>=0){fprintf(stderr,"mismatch rule=%d site=%d\n",id,first);return 1;}
    return 0;
}
int main(int argc,char **argv){
    if(argc>2){fprintf(stderr,"usage: ring_fast [grid.bin]\n");return 2;}
    int fd=open(argc==2?argv[1]:"grid.bin",O_RDONLY|O_NONBLOCK);
    struct stat st;
    if(fd<0 || fstat(fd,&st) || !S_ISREG(st.st_mode) || st.st_size!=RULES*ROW){
        fprintf(stderr,"expected immutable %d-byte grid\n",RULES*ROW);return 2;
    }
    const B *grid=mmap(NULL,RULES*ROW,PROT_READ,MAP_PRIVATE,fd,0);close(fd);
    if(grid==MAP_FAILED){perror("grid mmap");return 2;}
    for(int r=0;r<RULES;r++)for(int i=0;i<64;i++)if(grid[ROW*r+i]>3){
        fprintf(stderr,"invalid transition rule=%d index=%d\n",r,i);return 2;
    }
    int rc=0;
    #pragma omp parallel for schedule(dynamic,1) reduction(max:rc)
    for(int r=0;r<RULES;r++){
        int result=verify(grid+ROW*r,r);
        if(result>rc)rc=result;
    }
    if(munmap((void *)grid,RULES*ROW)){perror("grid munmap");return 2;}
    if(rc)return rc;
    puts("All 16 full rings checked on the complete 16 x 65536 response grid.");
    return ferror(stdout)||fflush(stdout)?2:0;
}
