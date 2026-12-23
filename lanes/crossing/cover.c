#define _GNU_SOURCE
#include "price.h"
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
/* h i j with ordered zero-based IDs. Admission is checked upstream. */
typedef struct {uint32_t h,i,j;} Row;
static int field(const char **s,const char *end,uint32_t *v){
 const char *p=*s;uint32_t x=0;
 if(p==end||*p<'0'||*p>'9')return 0;
 do{unsigned d=(unsigned)(*p++-'0');if(x>(UINT32_MAX-d)/10)return 0;x=10*x+d;}
 while(p<end&&*p>='0'&&*p<='9');
 *v=x;*s=p;return 1;
}
static int parse(const char *s,const char *z,uint32_t n,Row *r,size_t cap,size_t *count){
 size_t k=0;
 while(s<z){
  Row a;
  if(k>=cap||!field(&s,z,&a.h)||s==z||*s++!=' '||!field(&s,z,&a.i)||a.i>=n||
     s==z||*s++!=' '||!field(&s,z,&a.j)||a.j>=n||
     (s!=z&&*s++!='\n'))return 0;
  if(r)r[k]=a;
  k++;
 }
 *count=k;return 1;
}
static int ord(uint32_t a,uint32_t b){return (a>b)-(a<b);}
static int bypair(const void *x,const void *y){
 const Row *a=x,*b=y;
 if(a->i!=b->i)return ord(a->i,b->i);
 if(a->j!=b->j)return ord(a->j,b->j);
 return ord(a->h,b->h);
}
static int bycost(const void *x,const void *y){
 const Row *a=x,*b=y;return ord(a->h,b->h);
}
static size_t collapse(Row *r,size_t k){
 if(!k)return 0;
 qsort(r,k,sizeof(*r),bypair);
 size_t m=0;
 for(size_t i=0;i<k;i++)
  if(!m||r[i].i!=r[m-1].i||r[i].j!=r[m-1].j)r[m++]=r[i];
 qsort(r,m,sizeof(*r),bycost);
 return m;
}
#ifndef FUZZ
static uint32_t arg(const char *s){
 uint32_t x=0;const char *z=s+strlen(s);
 return field(&s,z,&x)&&s==z?x:0;
}
static void analyze(Prices p,Row *r,size_t m){
 wide best=0;uint32_t at=0;size_t win=0;
 puts("h,ordered_pairs,new_pairs,term_lo,term_hi,margin_lo,margin_hi");
 for(size_t i=0,j;i<m;i=j){
  j=i+1;while(j<m&&r[j].h==r[i].h)j++;
  I z=term(p,r[i].h,j);
  printf("%u,%zu,%zu,",r[i].h,j,j-i);bounds(z);putchar(',');bounds(margin(p,z));putchar('\n');
  if(z.l>best){best=z.l;at=r[i].h;win=j;}
 }
 fprintf(stderr,"best lower endpoint h=%u M=%zu (M=0 denotes baseline)\n",at,win);
}
int main(int argc,char **argv){
 if(argc!=4){fprintf(stderr,"usage: cover B N rows.txt\n");return 2;}
 uint32_t B=arg(argv[1]),n=arg(argv[2]);
 if(B<4||B>(1u<<30)||!n){fprintf(stderr,"invalid scale\n");return 2;}
 int fd=open(argv[3],O_RDONLY|O_NONBLOCK);struct stat s;
 if(fd<0||fstat(fd,&s)||!S_ISREG(s.st_mode)||s.st_size<0||s.st_size>268435456){
   fprintf(stderr,"need immutable regular file up to 256 MiB\n");return 2;
 }
 size_t len=(size_t)s.st_size,k=0;
 if(!len){close(fd);analyze(prices(B,n),NULL,0);return 0;}
 char *a=mmap(NULL,len,PROT_READ,MAP_PRIVATE,fd,0);close(fd);
 if(a==MAP_FAILED){perror("mmap");return 2;}
 if(!parse(a,a+len,n,NULL,16000000,&k)){fprintf(stderr,"bad row or over 16M rows\n");return 2;}
 Row *r=mmap(NULL,k*sizeof(*r),PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
 if(r==MAP_FAILED){perror("rows");return 2;}
 size_t k2=0;if(!parse(a,a+len,n,r,k,&k2)||k!=k2)return 2;
 munmap(a,len);analyze(prices(B,n),r,collapse(r,k));munmap(r,k*sizeof(*r));
 return ferror(stdout)||fflush(stdout)?1:0;
}
#endif
