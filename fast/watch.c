/* Linux. Capture the direct command, never the argument list or environment.
   Host JSON goes to stdout. Per-command records use stderr. */
#define _GNU_SOURCE
#include <ctype.h>
#include <dirent.h>
#include <err.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/statfs.h>
#include <sys/syscall.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static long long tick(void) {
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC,&t)) err(1,"clock");
    return t.tv_sec*1000000000LL+t.tv_nsec;
}
static long long usec(struct timeval t) { return t.tv_sec*1000000LL+t.tv_usec; }
static long field(const char *path,const char *key) {
    FILE *f=fopen(path,"r");
    if (!f) return -1;
    char line[4096];
    long n=-1;
    while (fgets(line,sizeof line,f)) if (!strncmp(line,key,strlen(key))) {
        if (sscanf(line+strlen(key),"%ld",&n)!=1) n=-1;
        break;
    }
    fclose(f);
    return n;
}
static void info(const char *path,const char *key,char *s,size_t cap) {
    FILE *f=fopen(path,"r");
    *s=0;
    if (!f) return;
    char line[4096];
    while (fgets(line,sizeof line,f)) if (!strncmp(line,key,strlen(key))) {
        char *x=line+strlen(key);
        while (*x==' ' || *x=='\t' || *x==':') x++;
        for (size_t i=0;i+1<cap && x[i] && x[i]!='\n';i++) {
            unsigned char ch=(unsigned char)x[i];
            s[i]=isalnum(ch)||strchr(" ._-(),/",ch)?ch:'?';
            s[i+1]=0;
        }
        break;
    }
    fclose(f);
}
static void fs(const char *path,const char *label) {
    struct statfs s;
    printf(",\"%s\":",label);
    if (statfs(path,&s)) {printf("null");return;}
    printf("{\"type_hex\":\"%lx\",\"avail_bytes\":%llu,\"block\":%ld}",
           (unsigned long)s.f_type,(unsigned long long)s.f_bavail*s.f_bsize,s.f_bsize);
}
static unsigned long long limit(int kind) {
    struct rlimit lim;
    return getrlimit(kind,&lim)?0:(unsigned long long)lim.rlim_cur;
}
static int host(void) {
    DIR *dir=opendir("/proc");
    int tasks=0,procs=0,skipped=0;
    struct dirent *e;
    while (dir && (e=readdir(dir))) if (isdigit((unsigned char)e->d_name[0])) {
        char path[320];
        snprintf(path,sizeof path,"/proc/%s/status",e->d_name);
        long n=field(path,"Threads:");
        if (n>0) {procs++;tasks+=(int)n;} else skipped++;
    }
    if (dir) closedir(dir);
    cpu_set_t allowed;
    int n=sched_getaffinity(0,sizeof allowed,&allowed)?-1:CPU_COUNT(&allowed);
    char model[160],cpus[300],kernel[100],quota[80],mem[80];
    info("/proc/cpuinfo","model name",model,sizeof model);
    info("/proc/self/status","Cpus_allowed_list",cpus,sizeof cpus);
    info("/proc/sys/kernel/osrelease","",kernel,sizeof kernel);
    info("/sys/fs/cgroup/cpu.max","",quota,sizeof quota);
    info("/sys/fs/cgroup/memory.max","",mem,sizeof mem);
    printf("{\"event\":\"host\",\"unix_sec\":%lld,\"clock_ns\":%lld,\"kernel\":\"%s\","
           "\"model\":\"%s\",\"online\":%ld,\"allowed\":%d,\"cpus\":\"%s\","
           "\"cores_per_socket_reported\":%ld,\"siblings_reported\":%ld,"
           "\"processes\":%d,\"threads\":%d,\"skipped\":%d,"
           "\"cpu_max_root\":\"%s\",\"mem_max_root\":\"%s\","
           "\"page_bytes\":%ld,\"mem_kib\":%ld,\"available_kib\":%ld,\"swap_kib\":%ld,"
           "\"nproc_soft\":%llu,\"fd_soft\":%llu,\"lock_soft\":%llu,\"stack_soft\":%llu",
           (long long)time(NULL),tick(),kernel,model,sysconf(_SC_NPROCESSORS_ONLN),n,cpus,
           field("/proc/cpuinfo","cpu cores\t:"),field("/proc/cpuinfo","siblings\t:"),
           procs,tasks,skipped,quota,mem,sysconf(_SC_PAGESIZE),field("/proc/meminfo","MemTotal:"),
           field("/proc/meminfo","MemAvailable:"),field("/proc/meminfo","SwapTotal:"),
           limit(RLIMIT_NPROC),limit(RLIMIT_NOFILE),limit(RLIMIT_MEMLOCK),limit(RLIMIT_STACK));
#if defined(__x86_64__) && defined(__GNUC__)
    printf(",\"avx2\":%d,\"avx512f\":%d",!!__builtin_cpu_supports("avx2"),
           !!__builtin_cpu_supports("avx512f"));
#endif
    fs(".","cwd"); fs("/dev/shm","shm");
    puts("}");
    return ferror(stdout)!=0;
}
static int run(char **argv) {
    if (!*argv[0] || strlen(argv[0])>64 ||
        argv[0][strspn(argv[0],"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-+.")])
        errx(2,"expected a short, simple label");
    long long t=tick();
    pid_t pid=fork();
    if (pid<0) err(1,"fork");
    if (!pid) {
        execvp(argv[1],argv+1);
        _exit(errno==ENOENT?127:126);
    }
    char path[64];
    snprintf(path,sizeof path,"/proc/%ld/status",(long)pid);
    int fd=-1;
#ifdef SYS_pidfd_open
    fd=(int)syscall(SYS_pidfd_open,pid,0);
#endif
    long threads=-1,samples=0;
    if (fd>=0) {
        struct pollfd p={.fd=fd,.events=POLLIN};
        for (;;) {
            long v=field(path,"Threads:");
            if (v>threads) threads=v;
            samples++;
            int rc=poll(&p,1,5);
            if (rc>0 || (rc<0 && errno!=EINTR)) break;
        }
        close(fd);
    }
    int status;
    struct rusage r;
    while (wait4(pid,&status,0,&r)<0) if (errno!=EINTR) err(1,"wait4");
    long long end=tick();
    int sig=WIFSIGNALED(status)?WTERMSIG(status):0;
    int code=sig?128+sig:WEXITSTATUS(status);
    fprintf(stderr,"{\"event\":\"run\",\"label\":\"%s\",\"pid\":%ld,\"code\":%d,\"signal\":%d,"
            "\"start_ns\":%lld,\"wall_ns\":%lld,\"user_us\":%lld,\"sys_us\":%lld,"
            "\"rss_kib\":%ld,\"minor\":%ld,\"major\":%ld,\"block_in\":%ld,\"block_out\":%ld,"
            "\"voluntary\":%ld,\"involuntary\":%ld,\"thread_samples\":%ld,\"threads_seen\":%ld}\n",
            argv[0],(long)pid,code,sig,t,end-t,usec(r.ru_utime),usec(r.ru_stime),r.ru_maxrss,
            r.ru_minflt,r.ru_majflt,r.ru_inblock,r.ru_oublock,r.ru_nvcsw,r.ru_nivcsw,samples,threads);
    return code;
}
int main(int argc,char **argv) {
    if (argc==2 && !strcmp(argv[1],"host")) return host();
    if (argc>=4 && !strcmp(argv[1],"run")) return run(argv+2);
    errx(2,"usage: watch host | watch run LABEL PROGRAM [ARG ...]");
}
