/* Linux monitor. Child streams are untouched. JSONL goes only to a new file.
 * Compile with cc -std=c17 -O3 -Wall -Wextra observe.c -o observe */
#define _GNU_SOURCE
#include <dirent.h>
#include <err.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <linux/perf_event.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

typedef long long I;
#define TASK_LIMIT 4096
static I ns(clockid_t id) {
    struct timespec t;
    if (clock_gettime(id,&t)) err(125,"clock_gettime");
    return t.tv_sec*1000000000LL+t.tv_nsec;
}
static I usec(struct timeval t) { return t.tv_sec*1000000LL+t.tv_usec; }

/* Only unsigned decimal fields which fit in signed 64 bits. */
static I number(const char *s,char end) {
    if (*s<'0' || *s>'9') return -1;
    I x=0;
    do {
        int d=*s++-'0';
        if (x>(LLONG_MAX-d)/10) return -1;
        x=10*x+d;
    } while (*s>='0' && *s<='9');
    return *s==end?x:-1;
}
static I field(const char *s,const char *key) {
    size_t n=strlen(key);
    while (*s) {
        if (!strncmp(s,key,n)) {
            s+=n;
            while (*s==' ' || *s=='\t') s++;
            return number(s,'\n');
        }
        s=strchr(s,'\n');
        if (!s) break;
        s++;
    }
    return -1;
}
typedef struct {
    I user,sys,threads,start,rss,cpu;
} Stat;
/* comm may contain spaces, newlines, parentheses and arbitrary bytes. */
static int parse_stat(const char *s,Stat *p) {
    const char *q=strrchr(s,')');
    if (!q || q[1]!=' ' || !q[2] || q[3]!=' ') return -1;
    q+=4;
    for (int i=4;i<=39;i++) {
        if (!*q || *q==' ') return -1;
        switch (i) {
        case 14: p->user=number(q,' ');break;
        case 15: p->sys=number(q,' ');break;
        case 20: p->threads=number(q,' ');break;
        case 22: p->start=number(q,' ');break;
        case 24: p->rss=number(q,' ');break;
        case 39: p->cpu=number(q,' ');break;
        }
        q=strchr(q,' ');
        if (!q) return -1;
        q++;
    }
    return p->user<0 || p->sys<0 || p->start<0 || p->threads<1 ? -1:0;
}
/* procfs fields are short, generated records. A missing or truncated read
   is explicitly unavailable. Keep only the chosen numbers. */
static int proc_read(int root,const char *path,char *buf,size_t cap) {
    *buf=0;
    if (root<0) return -1;
    int fd=openat(root,path,O_CLOEXEC|O_RDONLY);
    if (fd<0) return -1;
    ssize_t n;
    do {n=read(fd,buf,cap-1);} while (n<0 && errno==EINTR);
    close(fd);
    if (n<=0 || (size_t)n==cap-1) {*buf=0;return -1;}
    buf[n]=0;
    return 0;
}
static void emit_io(FILE *f,int iofd) {
    char b[1024];
    ssize_t n=-1;
    if (iofd>=0) do { n=pread(iofd,b,sizeof b-1,0); } while (n<0 && errno==EINTR);
    b[(n>0 && (size_t)n<sizeof b-1)?n:0]=0;
    fprintf(f,",\"rchar\":%lld,\"wchar\":%lld,\"syscr\":%lld,\"syscw\":%lld,"
              "\"read_bytes\":%lld,\"write_bytes\":%lld,\"cancelled_write_bytes\":%lld",
              field(b,"rchar:"),field(b,"wchar:"),field(b,"syscr:"),field(b,"syscw:"),
              field(b,"read_bytes:"),field(b,"write_bytes:"),field(b,"cancelled_write_bytes:"));
}
static void emit_tasks(FILE *f,int root) {
    int fd=openat(root,"task",O_RDONLY|O_DIRECTORY|O_CLOEXEC);
    DIR *d=fd<0?NULL:fdopendir(fd);
    if (!d) {
        if (fd>=0) close(fd);
        fputs(",\"tasks\":null",f);
        return;
    }
    int seen=0,skipped=0,truncated=0;
    struct dirent *e;
    fputs(",\"tasks\":[",f);
    while ((e=readdir(d))) {
        I tid=number(e->d_name,0);
        if (tid<=0) continue;
        if (seen+skipped==TASK_LIMIT) {truncated=1;break;}
        char name[64],buf[4096];
        Stat s;
        snprintf(name,sizeof name,"%lld/stat",tid);
        if (proc_read(fd,name,buf,sizeof buf) || parse_stat(buf,&s)) {skipped++;continue;}
        snprintf(name,sizeof name,"%lld/status",tid);
        proc_read(fd,name,buf,sizeof buf);
        fprintf(f,"%s{\"tid\":%lld,\"born_ticks\":%lld,\"cpu\":%lld,"
            "\"uticks\":%lld,\"sticks\":%lld,\"voluntary\":%lld,\"involuntary\":%lld}",
            seen++?",":"",tid,s.start,s.cpu,s.user,s.sys,
            field(buf,"voluntary_ctxt_switches:"),field(buf,"nonvoluntary_ctxt_switches:"));
    }
    closedir(d);
    fprintf(f,"],\"task_skips\":%d,\"task_cap_hit\":%d",skipped,truncated);
}
static I snapshot(FILE *f,int root,int iofd,int statfd,int tasks,I start,I page) {
    char buf[4096];
    Stat s;
    ssize_t n;
    if (statfd<0) return -1;
    do { n=pread(statfd,buf,sizeof buf-1,0); } while (n<0 && errno==EINTR);
    if (n<=0 || (size_t)n>=sizeof buf-1) return -1;
    buf[n]=0;
    if (parse_stat(buf,&s)) return -1;
    I rss=s.rss>=0 && page>0 && s.rss<=LLONG_MAX/page?s.rss*page:-1;
    fprintf(f,"{\"event\":\"sample\",\"elapsed_ns\":%lld,\"uticks\":%lld,\"sticks\":%lld,"
              "\"threads\":%lld,\"rss_bytes\":%lld",ns(CLOCK_MONOTONIC)-start,
              s.user,s.sys,s.threads,rss);
    emit_io(f,iofd);
    if (tasks) emit_tasks(f,root);
    fputs("}\n",f);
    return s.threads;
}

static const char *events[]={"cycles","instructions","cache_refs","cache_misses"};
enum {EVENTS=sizeof events/sizeof *events};
typedef struct {int fd,reason;} Counter;
static void open_counters(Counter *p,pid_t pid,int filtered) {
    static const unsigned kind[]={PERF_COUNT_HW_CPU_CYCLES,PERF_COUNT_HW_INSTRUCTIONS,
        PERF_COUNT_HW_CACHE_REFERENCES,PERF_COUNT_HW_CACHE_MISSES};
    for (unsigned i=0;i<EVENTS;i++) {
        p[i]=(Counter){.fd=-1,.reason=filtered?EPERM:ENOSYS};
#ifdef SYS_perf_event_open
        if (filtered) continue;
        struct perf_event_attr a={.type=PERF_TYPE_HARDWARE,.size=sizeof a,.config=kind[i],
            .disabled=1,.enable_on_exec=1,.inherit=1,.exclude_kernel=1,.exclude_hv=1,
            .read_format=PERF_FORMAT_TOTAL_TIME_ENABLED|PERF_FORMAT_TOTAL_TIME_RUNNING};
        p[i].fd=(int)syscall(SYS_perf_event_open,&a,pid,-1,-1,PERF_FLAG_FD_CLOEXEC);
        p[i].reason=p[i].fd<0?errno:0;
#else
        (void)kind;(void)pid;
#endif
    }
}
static void emit_counters(FILE *f,Counter *p,int filtered) {
    fprintf(f,",\"pmu\":{\"skipped_seccomp\":%d",filtered);
    for (unsigned i=0;i<EVENTS;i++) {
        unsigned long long a[3]={0};
        if (p[i].fd>=0) {
            ssize_t n=read(p[i].fd,a,sizeof a);
            if (n!=(ssize_t)sizeof a || !a[2]) p[i].reason=n<0?errno:ENODATA;
            close(p[i].fd);
        }
        fprintf(f,",\"%s\":",events[i]);
        if (p[i].reason) fprintf(f,"{\"errno\":%d}",p[i].reason);
        else fprintf(f,"{\"raw\":%llu,\"enabled_ns\":%llu,\"running_ns\":%llu}",a[0],a[1],a[2]);
    }
    fputc('}',f);
}

static int run(FILE *out,const char *label,char **argv,I ms,int tasks,int pmu) {
    sigset_t mask,old;
    struct sigaction saved,def={.sa_handler=SIG_DFL};
    sigemptyset(&mask);sigaddset(&mask,SIGCHLD);
    sigemptyset(&def.sa_mask);
    if (sigprocmask(SIG_BLOCK,&mask,&old) || sigaction(SIGCHLD,&def,&saved))
        err(125,"SIGCHLD setup");
    Counter counters[EVENTS];
    int filtered=pmu && prctl(PR_GET_SECCOMP,0,0,0,0)!=0;
    int gate[2]={-1,-1};
    if (pipe2(gate,O_CLOEXEC)) err(125,"counter sync");
    I page=sysconf(_SC_PAGESIZE),hz=sysconf(_SC_CLK_TCK);
    I start=ns(CLOCK_MONOTONIC);
    pid_t child=fork();
    if (child<0) err(125,"fork");
    if (!child) {
        if (sigaction(SIGCHLD,&saved,NULL) || sigprocmask(SIG_SETMASK,&old,NULL)) _exit(125);
        if (gate[0]>=0) {
            close(gate[1]);
            char c;
            while (read(gate[0],&c,1)<0) if (errno!=EINTR) _exit(125);
            close(gate[0]);
        }
        execvp(argv[0],argv);
        _exit(errno==ENOENT?127:126);
    }
    if (pmu) open_counters(counters,child,filtered);
    char path[64];
    snprintf(path,sizeof path,"/proc/%ld",(long)child);
    int root=open(path,O_DIRECTORY|O_RDONLY|O_CLOEXEC);
    /* Some kernels deny a fresh /proc/PID/io open after exit. Hold it
       from before exec through WNOWAIT, including for very short runs. */
    int iofd=root<0?-1:openat(root,"io",O_RDONLY|O_CLOEXEC);
    int statfd=root<0 || !ms?-1:openat(root,"stat",O_RDONLY|O_CLOEXEC);
    close(gate[0]);close(gate[1]);
    fprintf(out,"{\"event\":\"begin\",\"label\":\"%s\",\"pid\":%ld,\"start_ns\":%lld,"
                "\"tick_hz\":%lld,\"page_bytes\":%lld,\"period_ms\":%lld,\"tasks\":%d}\n",
                label,(long)child,start,hz,page,ms,tasks);
    I period=1000000*ms,deadline=start+period,peak=-1,samples=0,errors=0,dropped=0;
    for (;;) {
        siginfo_t info={0};
        int rc=waitid(P_PID,(id_t)child,&info,WEXITED|WNOWAIT|(ms?WNOHANG:0));
        if (rc<0 && errno==EINTR) continue;
        if (rc<0) err(125,"waitid");
        if (info.si_pid) break;
        I now=ns(CLOCK_MONOTONIC);
        if (now>=deadline) {
            I t=snapshot(out,root,iofd,statfd,tasks,start,page);
            if (t<0) errors++;
            else {samples++;if (t>peak) peak=t;}
            deadline+=period;
            I lag=ns(CLOCK_MONOTONIC)-deadline;
            if (lag>=0) {I skip=1+lag/period;dropped+=skip;deadline+=skip*period;}
            continue;
        }
        I left=deadline-now;
        struct timespec timeout={.tv_sec=left/1000000000,.tv_nsec=left%1000000000};
        if (sigtimedwait(&mask,NULL,&timeout)<0 && errno!=EAGAIN && errno!=EINTR)
            err(125,"sigtimedwait");
    }
    I end=ns(CLOCK_MONOTONIC);
    /* The zombie still owns /proc/PID/io until wait4 reaps it. */
    fputs("{\"event\":\"run\"",out);
    emit_io(out,iofd);
    if (iofd>=0) close(iofd);
    if (statfd>=0) close(statfd);
    if (pmu) emit_counters(out,counters,filtered);
    if (root>=0) close(root);
    int status;
    struct rusage r;
    while (wait4(child,&status,0,&r)<0) if (errno!=EINTR) err(125,"wait4");
    int sig=WIFSIGNALED(status)?WTERMSIG(status):0;
    int code=sig?128+sig:WEXITSTATUS(status);
    fprintf(out,",\"label\":\"%s\",\"pid\":%ld,\"code\":%d,\"signal\":%d,"
            "\"start_ns\":%lld,\"wall_ns\":%lld,\"user_us\":%lld,\"sys_us\":%lld,"
            "\"rss_kib\":%ld,\"minor\":%ld,\"major\":%ld,\"block_in\":%ld,\"block_out\":%ld,"
            "\"voluntary\":%ld,\"involuntary\":%ld,\"thread_samples\":%lld,\"threads_seen\":%lld,"
            "\"skipped\":%lld,\"proc_errors\":%lld,\"monitor_cpu_ns\":%lld}\n",
            label,(long)child,code,sig,start,end-start,usec(r.ru_utime),usec(r.ru_stime),
            r.ru_maxrss,r.ru_minflt,r.ru_majflt,r.ru_inblock,r.ru_oublock,
            r.ru_nvcsw,r.ru_nivcsw,samples,peak,dropped,errors,ns(CLOCK_PROCESS_CPUTIME_ID));
    int failed=ferror(out);
    if (fclose(out) || failed) {
        warnx("incomplete telemetry");
        if (!code) return 125;
    }
    return code;
}
static void usage(void) {
    errx(2,"usage: observe [--ms 0..60000] [--tasks] [--pmu] NEWFILE LABEL COMMAND [ARG ...]");
}
int main(int argc,char **argv) {
    I ms=0;
    int tasks=0,pmu=0,i=1;
    for (;i<argc && !strncmp(argv[i],"--",2);i++) {
        if (!strcmp(argv[i],"--ms") && i+1<argc) {
            ms=number(argv[++i],0);
            if (ms<0 || ms>60000) usage();
        } else if (!strcmp(argv[i],"--tasks")) tasks=1;
        else if (!strcmp(argv[i],"--pmu")) pmu=1;
        else usage();
    }
    if (argc-i<3 || (tasks && !ms)) usage();
    const char *label=argv[i+1];
    if (!*label || strlen(label)>64 ||
        label[strspn(label,"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-+.")])
        usage();
    int fd=open(argv[i],O_EXCL|O_CREAT|O_WRONLY|O_CLOEXEC,0600);
    if (fd<0) err(125,"create telemetry");
    FILE *out=fdopen(fd,"w");
    if (!out) err(125,"fdopen");
    static char buffer[32768];
    setvbuf(out,buffer,_IOFBF,sizeof buffer);
    return run(out,label,argv+i+2,ms,tasks,pmu);
}
