/* Instrumented reference path for immutable known-good benchmark rows. */
#define _GNU_SOURCE
#define main baseline_main
#include "cover.c"
#undef main
#include <sys/resource.h>
#include <time.h>
static uint64_t ns(void){
  struct timespec t;assert(!clock_gettime(CLOCK_MONOTONIC,&t));
  return t.tv_sec*UINT64_C(1000000000)+t.tv_nsec;
}
int main(int argc,char **argv){
  assert(argc==4);
  uint32_t B=arg(argv[1]),n=arg(argv[2]);size_t k=0,k2=0;
  assert(B>=4&&B<=1u<<30&&n);
  uint64_t t[8];t[0]=ns();
  int fd=open(argv[3],O_RDONLY|O_NONBLOCK);struct stat s;
  assert(fd>=0&&!fstat(fd,&s)&&S_ISREG(s.st_mode)&&s.st_size>0&&s.st_size<=268435456);
  size_t len=s.st_size;t[1]=ns();
  char *a=mmap(NULL,len,PROT_READ,MAP_PRIVATE,fd,0);close(fd);assert(a!=MAP_FAILED);t[2]=ns();
  assert(parse(a,a+len,n,NULL,16000000,&k));t[3]=ns();
  Row *r=mmap(NULL,k*sizeof(*r),PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
  assert(r!=MAP_FAILED&&parse(a,a+len,n,r,k,&k2)&&k==k2);munmap(a,len);t[4]=ns();
  qsort(r,k,sizeof(*r),bypair);size_t m=0;
  for(size_t i=0;i<k;i++)if(!m||r[i].i!=r[m-1].i||r[i].j!=r[m-1].j)r[m++]=r[i];
  t[5]=ns();qsort(r,m,sizeof(*r),bycost);t[6]=ns();
  analyze(prices(B,n),r,m);munmap(r,k*sizeof(*r));assert(!fflush(stdout));
  t[7]=ns();struct rusage ru;assert(!getrusage(RUSAGE_SELF,&ru));
  fprintf(stderr,"{\"backend\":\"original\",\"open_ns\":%" PRIu64 ",\"map_ns\":%" PRIu64 ",\"count_ns\":%" PRIu64 ",\"parse_reduce_ns\":%" PRIu64 ",\"compact_ns\":%" PRIu64 ",\"group_ns\":%" PRIu64 ",\"score_output_cleanup_ns\":%" PRIu64 ",\"elapsed_ns\":%" PRIu64 ",\"maxrss_kib\":%ld,\"user_us\":%lld,\"sys_us\":%lld,\"minor_faults\":%ld,\"major_faults\":%ld}\n",
    t[1]-t[0],t[2]-t[1],t[3]-t[2],t[4]-t[3],t[5]-t[4],t[6]-t[5],t[7]-t[6],t[7]-t[0],ru.ru_maxrss,
    1000000LL*ru.ru_utime.tv_sec+ru.ru_utime.tv_usec,1000000LL*ru.ru_stime.tv_sec+ru.ru_stime.tv_usec,ru.ru_minflt,ru.ru_majflt);
}
