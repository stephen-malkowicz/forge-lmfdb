/* Optional cold-path audit. Compare each mapped ordinate against the exact
   rational decimal from its source, independently of strtod. */
#define _GNU_SOURCE
#include "internal.h"
#include <json-c/json.h>
#include <gmp.h>
#include <err.h>
#include <errno.h>
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

typedef json_object J;
static J *get(J *o,const char *key) {
    J *v=NULL;
    json_object_object_get_ex(o,key,&v);
    return v;
}

/* Decimal mantissa with optional exponent. No conversion through floating
   point, including for decimals stored in RealLiteral.data. */
static void decimal(mpq_t dst,const char *s) {
    if (!s || !*s || strlen(s)>4096) errx(1,"bad decimal or too many digits");
    char digits[4097];
    int n=0,frac=0,dot=0;
    if (*s=='+') s++;
    while (*s && *s!='E' && *s!='e') {
        if (*s=='.' && !dot) dot=1;
        else if (*s>='0' && *s<='9') {digits[n++]=*s; frac+=dot;}
        else errx(1,"invalid decimal");
        s++;
    }
    digits[n]=0;
    long exp=0;
    if (*s) {
        char *end;
        s++;
        errno=0;
        exp=strtol(s,&end,10);
        if (errno || end==s || *end || exp < -8192 || exp>8192) errx(1,"bad decimal exponent");
    }
    exp-=frac;
    if (!n || mpz_set_str(mpq_numref(dst),digits,10)) errx(1,"missing digits");
    mpz_ui_pow_ui(mpq_denref(dst),10,(unsigned long)labs(exp));
    if (exp>0) {
        mpz_mul(mpq_numref(dst),mpq_numref(dst),mpq_denref(dst));
        mpz_set_ui(mpq_denref(dst),1);
    }
    mpq_canonicalize(dst);
}

typedef struct {
    mpq_t value,last,rounded,neighbor,delta,step;
    size_t count,inexact,collapsed,equal,disorder,ties,wrong;
    double max_abs,max_step;
} Audit;

static void check(Audit *a,J *v,double x,double prev,int first) {
    if (json_object_is_type(v,json_type_object)) v=get(v,"data");
    if (!v || !(x>=DBL_MIN && x<DBL_MAX)) errx(1,"missing or unsupported ordinate");
    decimal(a->value,json_object_get_string(v));
    if (!first) {
        int cmp=mpq_cmp(a->value,a->last);
        a->disorder+=cmp<0;
        a->equal+=cmp==0;
        a->collapsed+=cmp>0 && prev==x;
    }
    mpq_set(a->last,a->value);
    a->count++;
    mpq_set_d(a->rounded,x);
    int sign=mpq_cmp(a->value,a->rounded);
    if (!sign) return;
    a->inexact++;
    mpq_set_d(a->neighbor,nextafter(x,sign>0?INFINITY:0));
    mpq_sub(a->step,a->neighbor,a->rounded);
    mpq_sub(a->delta,a->value,a->rounded);
    a->max_abs=fmax(a->max_abs,fabs(mpq_get_d(a->delta)));
    mpq_div(a->delta,a->delta,a->step);
    a->max_step=fmax(a->max_step,mpq_get_d(a->delta));
    int cmp=mpq_cmp_ui(a->delta,1,2);
    uint64_t repr;
    memcpy(&repr,&x,8);
    a->ties+=cmp==0;
    a->wrong+=cmp>0 || (cmp==0 && (repr&1));
}

static J *page(const LF *v,size_t i,const char *path) {
    int fd=open(path,O_RDONLY|O_CLOEXEC|O_NOFOLLOW);
    struct stat st;
    if (fd<0 || fstat(fd,&st) || !S_ISREG(st.st_mode) || st.st_size<=0 ||
        st.st_size>(off_t)LF_PAGE) errx(1,"missing or invalid page %s",path);
    size_t n=(size_t)st.st_size;
    char *s=mmap(NULL,n,PROT_READ,MAP_PRIVATE,fd,0);
    close(fd);
    if (s==MAP_FAILED) err(1,"page map");
    uint8_t hash[32];
    if (!SHA256((const unsigned char *)s,n,hash) || memcmp(hash,v->source[i],32))
        errx(1,"wrong page %s",path);
    struct json_tokener *t=json_tokener_new();
    if (!t) errx(1,"JSON allocation");
    json_tokener_set_flags(t,JSON_TOKENER_STRICT|JSON_TOKENER_VALIDATE_UTF8);
    J *root=json_tokener_parse_ex(t,s,(int)n);
    if (json_tokener_get_error(t)!=json_tokener_success ||
        json_tokener_get_parse_end(t)!=n || !json_object_is_type(root,json_type_object) ||
        !json_object_is_type(get(root,"data"),json_type_array)) errx(1,"invalid page");
    json_tokener_free(t);
    munmap(s,n);
    return root;
}

int main(int argc,char **argv) {
    if (argc<3) errx(2,"usage: lf-audit IMAGE PAGE.json [PAGE.json ...]");
    LF v;
    if (lf_open(&v,argv[1])) err(1,"image");
    if (v.pages!=(size_t)argc-2) errx(1,"supply all original pages in order");
    Audit a={0};
    mpq_inits(a.value,a.last,a.rounded,a.neighbor,a.delta,a.step,NULL);
    size_t i=0;
    for (size_t p=0;p<v.pages;p++) {
        J *root=page(&v,p,argv[2+p]), *rows=get(root,"data");
        for (size_t r=0;r<json_object_array_length(rows);r++,i++) {
            J *obj=json_object_array_get_idx(rows,r);
            if (i>=v.n || v.row[i].page!=p || v.row[i].row!=r ||
                !json_object_is_type(obj,json_type_object) ||
                !json_object_is_type(get(obj,"label"),json_type_string) ||
                strcmp(lf_label(&v,i),json_object_get_string(get(obj,"label"))))
                errx(1,"row mismatch");
            J *list=get(obj,"positive_zeros");
            if (list && !json_object_is_type(list,json_type_array)) errx(1,"bad array");
            J *fallback[3]={get(obj,"z1"),get(obj,"z2"),get(obj,"z3")};
            size_t n=list?json_object_array_length(list):0;
            int use_list=n!=0;
            if (!use_list) while (n<3 && fallback[n]) n++;
            if (n!=v.zoff[i+1]-v.zoff[i]) errx(1,"zero count mismatch");
            double prev=0;
            for (size_t j=0;j<n;j++) {
                double x=v.zeros[v.zoff[i]+j];
                check(&a,use_list?json_object_array_get_idx(list,j):fallback[j],x,prev,j==0);
                prev=x;
            }
        }
        json_object_put(root);
    }
    if (i!=v.n) errx(1,"row count mismatch");
    printf("{\"image_sha256\":\"%s\",\"ordinates\":%zu,\"inexact\":%zu,\"rounding_errors\":%zu,"
           "\"ties\":%zu,\"max_abs_error_approx\":%.17g,\"max_directional_ulp_approx\":%.17g,"
           "\"equal_decimals\":%zu,\"collapsed_gaps\":%zu,\"descending_decimals\":%zu}\n",
           v.image_sha256,a.count,a.inexact,a.wrong,a.ties,a.max_abs,a.max_step,
           a.equal,a.collapsed,a.disorder);
    mpq_clears(a.value,a.last,a.rounded,a.neighbor,a.delta,a.step,NULL);
    lf_close(&v);
    return a.wrong || a.collapsed || a.disorder || ferror(stdout) ? 1 : 0;
}
