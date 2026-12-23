#define _POSIX_C_SOURCE 200809L
#include "internal.h"
#include "meter.h"
#include <json-c/json.h>
#include <errno.h>
#include <err.h>
#include <fcntl.h>
#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

static int usage(FILE *f) {
    fputs("forge-lf pack IMAGE PAGE.json [PAGE.json ...]\n"
          "forge-lf verify IMAGE [PAGE.json ...]\n"
          "forge-lf summary IMAGE\n"
          "forge-lf rows IMAGE\n"
          "forge-lf show IMAGE LABEL\n"
          "forge-lf count IMAGE LOWER UPPER [REPEATS]\n"
          "forge-lf probe IMAGE PRIME_P PRIME_Q [MODULUS]\n",f);
    return f==stdout?0:2;
}
static void string(const char *s) {
    if (!*s) { fputs("null",stdout); return; }
    json_object *j=json_object_new_string(s);
    if (!j) errx(1,"string allocation");
    fputs(json_object_to_json_string_ext(j,JSON_C_TO_STRING_PLAIN),stdout);
    json_object_put(j);
}
static void optional(int32_t x) {
    if (x==INT32_MIN) fputs("null",stdout);
    else printf("%" PRId32,x);
}
static void dbl(double x) {
    if (isfinite(x)) printf("%.17g",x);
    else fputs("null",stdout);
}
static void row(const LF *v,size_t i,int detail) {
    const LFRow *r=v->row+i;
    const char *flags[]={"false","true","null"};
    char sha[65];
    lf_hex(sha,v->source[r->page]);
    fputs("{\"label\":",stdout); string(lf_label(v,i));
    fputs(",\"Lhash\":",stdout); string(v->pool+r->lhash);
    fputs(",\"conductor\":",stdout); string(v->pool+r->conductor);
    fputs(",\"origin\":",stdout); string(v->pool+r->origin);
    fputs(",\"root_number\":",stdout); string(v->pool+r->root);
    printf(",\"degree\":%" PRId32 ",\"rational\":%s,\"primitive\":%s,\"self_dual\":%s",
           v->degree[i],flags[v->rational[i]],flags[v->primitive[i]],flags[v->self_dual[i]]);
    fputs(",\"motivic_weight\":",stdout); optional(v->weight[i]);
    fputs(",\"order_of_vanishing\":",stdout); optional(v->order[i]);
    fputs(",\"accuracy\":",stdout); optional(v->accuracy[i]);
    fputs(",\"z1\":",stdout); dbl(v->z1[i]);
    size_t zero=v->zoff[i], nz=v->zoff[i+1]-zero;
    size_t start=v->coff[i], nc=v->coff[i+1]-start;
    printf(",\"zero_count\":%zu,\"coeff_count\":%zu,\"page\":%u,\"page_row\":%u,"
           "\"page_sha256\":\"%s\",\"image_sha256\":\"%s\"",nz,nc,r->page,r->row,sha,v->image_sha256);
    if (detail) {
        fputs(",\"positive_zeros_binary64\":[",stdout);
        for (size_t j=0;j<nz;j++) { if (j) putchar(','); dbl(v->zeros[zero+j]); }
        fputs("],\"integer_coefficients\":[",stdout);
        for (size_t j=0;j<nc;j++) {
            int64_t x=v->coeff[start+j];
            if (j) putchar(',');
            if (x==INT64_MIN) fputs("null",stdout);
            else printf("\"%" PRId64 "\"",x);
        }
        putchar(']');
    }
    puts("}");
}

static void summary(const LF *v) {
    size_t seen=0,nr=0,ngap=0,ints=0;
    long double sum=0,gaps=0;
    double low=INFINITY,high=-INFINITY;
    for (size_t i=0;i<v->n;i++) {
        nr+=v->rational[i]==1;
        double z=v->z1[i];
        if (!isfinite(z)) continue;
        seen++;
        sum+=z;
        if (z<low) low=z;
        if (z>high) high=z;
        for (size_t j=v->zoff[i]+1;j<v->zoff[i+1];j++) {
            gaps+=v->zeros[j]-v->zeros[j-1];
            ngap++;
        }
    }
    for (size_t i=0;i<v->coff[v->n];i++) ints+=v->coeff[i]!=INT64_MIN;
    printf("{\"image_sha256\":\"%s\",\"bytes\":%zu,\"pages\":%zu,\"rows\":%zu,"
           "\"rational\":%zu,\"coefficient_slots\":%" PRIu64 ",\"integral_slots\":%zu,"
           "\"positive_zeros\":%" PRIu64 ",\"with_z1\":%zu,\"min_z1\":",
           v->image_sha256,v->bytes,v->pages,v->n,nr,v->coff[v->n],ints,v->zoff[v->n],seen);
    dbl(low); fputs(",\"max_z1\":",stdout); dbl(high);
    fputs(",\"mean_z1\":",stdout); dbl(seen?(double)(sum/seen):NAN);
    printf(",\"within_row_gaps\":%zu,\"mean_raw_gap\":",ngap);
    dbl(ngap?(double)(gaps/ngap):NAN);
    puts("}");
}

static void verify(const LF *v,size_t n,char **paths) {
    if (n && n!=v->pages) errx(1,"expected %zu original pages, in order",v->pages);
    for (size_t i=0;i<n;i++) {
        int fd=open(paths[i],O_RDONLY|O_NOFOLLOW);
        if (fd<0) err(1,"%s",paths[i]);
        struct stat s;
        if (fstat(fd,&s) || !S_ISREG(s.st_mode) || s.st_size<1 || s.st_size>(off_t)LF_PAGE)
            errx(1,"bad source file %s",paths[i]);
        size_t bytes=(size_t)s.st_size;
        void *p=mmap(NULL,bytes,PROT_READ,MAP_PRIVATE,fd,0);
        if (p==MAP_FAILED) err(1,"page mmap");
        close(fd);
        uint8_t hash[32];
        if (!SHA256(p,bytes,hash) || memcmp(hash,v->source[i],32))
            errx(1,"wrong source digest at page %zu",i);
        munmap(p,bytes);
    }
    printf("{\"verified_image\":\"%s\",\"verified_pages\":%zu}\n",v->image_sha256,n);
}

static double bound(const char *s) {
    char *end;
    errno=0;
    double x=strtod(s,&end);
    if (errno || end==s || *end || !isfinite(x)) errx(2,"invalid bound");
    return x;
}
static uint64_t ns(void) {
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC,&t)) err(1,"clock");
    return (uint64_t)t.tv_sec*1000000000u+(uint64_t)t.tv_nsec;
}
static void count(const LF *v,char **args,int repeat) {
    double lo=bound(args[0]),hi=bound(args[1]);
    if (hi<=lo) errx(2,"require LOWER < UPPER");
    unsigned long times=1;
    if (repeat) {
        char *end;
        times=strtoul(args[2],&end,10);
        if (*end || !times || times>1000000) errx(2,"repeats must be 1..1000000");
    }
    LF_BEGIN();
    size_t ref=0;
    for (size_t i=0;i<v->n;i++)
        if (isfinite(v->z1[i]) && lo<=v->z1[i] && v->z1[i]<hi) ref++;
    LF_END("count.reference",v->n*sizeof(double));
    LF_MARK();
    uint64_t before=ns();
    for (unsigned long i=0;i<times;i++)
        if (lf_count(v,lo,hi)!=ref) errx(1,"range count mismatch");
    uint64_t elapsed=ns()-before;
    LF_END("count.queries",times*v->n*sizeof(double));
    printf("{\"image_sha256\":\"%s\",\"rows\":%zu,\"lower\":%.17g,\"upper_exclusive\":%.17g,"
           "\"count\":%zu,\"repeats\":%lu,\"scan_ns\":%" PRIu64 "}\n",
           v->image_sha256,v->n,lo,hi,ref,times,elapsed);
}

int main(int argc,char **argv) {
    if (argc==2 && !strcmp(argv[1],"--help")) return usage(stdout);
    if (argc<3) return usage(stderr);
    const char *cmd=argv[1];
    if (!strcmp(cmd,"pack")) {
        if (argc<4) return usage(stderr);
        return pack(argv[2],argc-3,argv+3);
    }
    LF v;
    if (lf_open(&v,argv[2])) err(1,"open/verify %s",argv[2]);
    int rc=0;
    LF_BEGIN();
    if (!strcmp(cmd,"verify")) verify(&v,(size_t)argc-3,argv+3);
    else if (!strcmp(cmd,"summary") && argc==3) summary(&v);
    else if (!strcmp(cmd,"rows") && argc==3) {
        for (size_t i=0;i<v.n;i++) row(&v,i,0);
    } else if (!strcmp(cmd,"show") && argc==4) {
        size_t i=0;
        while (i<v.n && strcmp(lf_label(&v,i),argv[3])) i++;
        if (i==v.n) { warnx("unknown label"); rc=1; }
        else row(&v,i,1);
    } else if (!strcmp(cmd,"count") && (argc==5 || argc==6)) count(&v,argv+3,argc==6);
    else if (!strcmp(cmd,"probe")) rc=probe(&v,argc-3,argv+3);
    else rc=usage(stderr);
    if (!strcmp(cmd,"verify")) LF_END("verify.sources",0);
    if (!strcmp(cmd,"probe")) LF_END("probe.compute_output",0);
    if (!strcmp(cmd,"rows")) LF_END("rows.output",0);
    lf_close(&v);
    return fflush(stdout) || ferror(stdout) ? 1 : rc;
}
