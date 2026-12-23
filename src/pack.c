#define _GNU_SOURCE
#include "internal.h"
#include "meter.h"
#include <json-c/json.h>
#include <err.h>
#include <errno.h>
#include <fcntl.h>
#include <float.h>
#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

typedef json_object J;
typedef struct {
    Header h;
    LF *out;
    const Header *cap;
    uint8_t (*hashes)[32];
    const char *name;
    unsigned page, index;
} Pass;

static J *get(J *obj,const char *key) {
    J *val=NULL;
    json_object_object_get_ex(obj,key,&val);
    return val;
}
static int type(J *v,enum json_type t) { return json_object_is_type(v,t); }
static const char *str(J *v) {
    if (!type(v,json_type_string)) return NULL;
    const char *s=json_object_get_string(v);
    return strlen(s)==(size_t)json_object_get_string_len(v)?s:NULL;
}
static void bad(const Pass *b,const char *why) __attribute__((noreturn));
static void bad(const Pass *b,const char *why) {
    errx(1,"%s, data[%u]: %s",b->name,b->index,why);
}

/* Never truncate an overflowing JSON integer. json-c can saturate at a type
   boundary, so neither signed endpoint is admitted to the exact column. */
static int64_t integral(J *item) {
    if (type(item,json_type_int)) {
        int64_t x=json_object_get_int64(item);
        return x==INT64_MAX ? INT64_MIN : x;
    }
    const char *s=str(item);
    if (!s) return INT64_MIN;
    const char *digits=s+(*s=='-');
    if (!*digits || digits[strspn(digits,"0123456789")]) return INT64_MIN;
    errno=0;
    intmax_t x=strtoimax(s,NULL,10);
    return errno || x>=INT64_MAX || x<=INT64_MIN ? INT64_MIN : (int64_t)x;
}
static int32_t number(Pass *b,J *obj,const char *key) {
    J *v=get(obj,key);
    if (!v) return INT32_MIN;
    int64_t i=integral(v);
    if (i<=INT32_MIN || i>INT32_MAX) bad(b,key);
    return (int32_t)i;
}
static uint8_t flag(Pass *b,J *obj,const char *key) {
    J *v=get(obj,key);
    if (!v) return 2;
    if (!type(v,json_type_boolean)) bad(b,key);
    return !!json_object_get_boolean(v);
}
static uint64_t put(Pass *b,const char *s) {
    if (!s || !*s) return 0;
    size_t n=strlen(s)+1, off=b->h.chars;
    if (n>65536 || off+n>LF_CAP) bad(b,"string limit");
    if (b->cap && off+n>b->cap->chars) bad(b,"invalid pool capacity");
    if (b->out) memcpy((char *)b->out->pool+off,s,n);
    b->h.chars+=n;
    return off;
}
static uint64_t field(Pass *b,J *obj,const char *key) {
    J *v=get(obj,key);
    if (!v) return 0;
    if (!str(v) && !(type(v,json_type_int) && integral(v)!=INT64_MIN)) bad(b,key);
    return put(b,json_object_get_string(v));
}

static double ordinate(Pass *b,J *v) {
    if (type(v,json_type_object)) v=get(v,"data");
    double x;
    if (type(v,json_type_int) && integral(v)<=0) bad(b,"unrepresentable integer zero");
    if (type(v,json_type_int) || type(v,json_type_double)) x=json_object_get_double(v);
    else {
        const char *s=str(v);
        if (!s || !*s || strlen(s)>4096 || s[strspn(s,"0123456789.-+Ee")]) bad(b,"invalid zero");
        char *end;
        errno=0;
        x=strtod(s,&end);
        if (errno || *end) bad(b,"invalid zero");
    }
    if (!(x>=DBL_MIN && x<DBL_MAX)) bad(b,"zero outside positive normal range");
    return x;
}

/* Sizing and filling use the same field logic. Pages in the cached prefix
   are cooked into provisional columns once, then copied after rechecking. */
static void ingest(Pass *b,J *obj) {
    LF *v=b->out;
    size_t i=b->h.rows++;
    if (b->cap && i>=b->cap->rows) bad(b,"invalid row capacity");
    if (!type(obj,json_type_object)) bad(b,"object required");
    const char *label=str(get(obj,"label"));
    if (!label || !*label || strlen(label)>512 ||
        label[strspn(label,"0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ.-_")])
        bad(b,"invalid label");
    int32_t degree=number(b,obj,"degree");
    char prefix[32];
    snprintf(prefix,sizeof prefix,"%d-",degree);
    if (degree<=0 || strncmp(prefix,label,strlen(prefix))) bad(b,"degree/label mismatch");
    J *c=get(obj,"conductor");
    const char *cond=str(c);
    if (type(c,json_type_int) && integral(c)>0) cond=json_object_get_string(c);
    if (!cond || !*cond || cond[0]=='0' || cond[strspn(cond,"0123456789")])
        bad(b,"invalid conductor, supply large integers as decimal strings");
    LFRow row={0};
    row.page=b->page;
    row.row=b->index;
    row.label=put(b,label);
    row.conductor=put(b,cond);
    row.lhash=field(b,obj,"Lhash");
    row.origin=field(b,obj,"origin");
    row.root=field(b,obj,"root_number");
    int32_t order=number(b,obj,"order_of_vanishing");
    if (order!=INT32_MIN && order<0) bad(b,"negative order of vanishing");
    int32_t weight=number(b,obj,"motivic_weight"), acc=number(b,obj,"accuracy");
    uint8_t rat=flag(b,obj,"rational"), pri=flag(b,obj,"primitive"), sd=flag(b,obj,"self_dual");
    J *zeros=get(obj,"positive_zeros"), *cs=get(obj,"dirichlet_coefficients");
    if ((zeros && !type(zeros,json_type_array)) || (cs && !type(cs,json_type_array)))
        bad(b,"expected arrays or null");
    size_t nz=zeros?json_object_array_length(zeros):0;
    size_t nc=cs?json_object_array_length(cs):0;
    J *fallback[3]={get(obj,"z1"),get(obj,"z2"),get(obj,"z3")};
    int use_list=nz!=0;
    if (!use_list) {
        while (nz<3 && fallback[nz]) nz++;
        for (size_t k=nz;k<3;k++) if (fallback[k]) bad(b,"missing earlier zero");
    }
    if (b->h.nz+nz>LF_CAP/8 || b->h.nc+nc>LF_CAP/8) bad(b,"array limit");
    if (b->cap && (b->h.nz+nz>b->cap->nz || b->h.nc+nc>b->cap->nc))
        bad(b,"invalid column capacity");
    double prev=0, first=NAN;
    /* The sizing pass needs lengths only. Conversion happens once. */
    if (v) for (size_t j=0;j<nz;j++) {
        J *item=use_list?json_object_array_get_idx(zeros,j):fallback[j];
        double x=ordinate(b,item);
        if (x<prev) bad(b,"positive zeros out of order");
        if (!j) first=x;
        prev=x;
        ((double *)v->zeros)[b->h.nz+j]=x;
    }
    if (v) for (size_t j=0;j<nc;j++) {
        int64_t x=integral(json_object_array_get_idx(cs,j));
        if (!j && x!=1) bad(b,"coefficient list must start at a_1 = 1");
        ((int64_t *)v->coeff)[b->h.nc+j]=x;
    }
    b->h.nz+=nz;
    b->h.nc+=nc;
    if (!v) return;
    ((LFRow *)v->row)[i]=row;
    ((int32_t *)v->degree)[i]=degree;
    ((int32_t *)v->weight)[i]=weight;
    ((int32_t *)v->order)[i]=order;
    ((int32_t *)v->accuracy)[i]=acc;
    ((uint8_t *)v->rational)[i]=rat;
    ((uint8_t *)v->primitive)[i]=pri;
    ((uint8_t *)v->self_dual)[i]=sd;
    ((double *)v->z1)[i]=first;
    ((uint64_t *)v->zoff)[i+1]=b->h.nz;
    ((uint64_t *)v->coff)[i+1]=b->h.nc;
}

/* Cache only a contiguous prefix of cooked columns. With LF_PREFIX=0
   the ordinary two-parse stream uses just the reusable input buffer.
   The default reserves <12 MiB virtually and faults columns on demand. */
#ifndef LF_PREFIX
#define LF_PREFIX 32768
#endif
typedef struct {
    uint8_t *src;
    Pass prefix;
    LF cache;
    Header cap;
} Scratch;
static void init_prefix(Scratch *s,unsigned pages) {
    if (!LF_PREFIX) return;
    s->cap=(Header){.magic=LF_MAGIC,.pages=pages,.rows=LF_PREFIX,
                    .chars=128ULL*LF_PREFIX,.nz=8ULL*LF_PREFIX,.nc=8ULL*LF_PREFIX};
    size_t n=lf_layout(NULL,&s->cap,NULL,LF_CAP);
    if (!n) return;
    void *p=mmap(NULL,n,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    if (p==MAP_FAILED) return;
    if (lf_layout(&s->cache,&s->cap,p,n)!=n) errx(1,"cache layout");
    s->prefix=(Pass){.h={.magic=LF_MAGIC,.pages=pages,.chars=1},.out=&s->cache,.cap=&s->cap};
}
static void copy_prefix(Pass *to,const Scratch *s) {
    const Pass *p=&s->prefix;
    if (!p->page) return;
    size_t n=p->h.rows;
#define COPY(field,count) memcpy((void *)to->out->field,p->out->field,(count)*sizeof(*p->out->field))
    COPY(row,n); COPY(weight,n); COPY(accuracy,n); COPY(primitive,n);
    COPY(rational,n); COPY(self_dual,n); COPY(order,n); COPY(degree,n);
    COPY(z1,n); COPY(zoff,n+1); COPY(coff,n+1);
    COPY(pool,p->h.chars); COPY(zeros,p->h.nz); COPY(coeff,p->h.nc);
#undef COPY
    to->h=p->h;
}
static void page(Pass *b,const char *name,Scratch *scratch) {
    LF_BEGIN();
    b->name=name;
    b->index=0;
    int fd=open(name,O_RDONLY|O_NOFOLLOW|O_CLOEXEC);
    if (fd<0) err(1,"%s",name);
    struct stat st;
    if (fstat(fd,&st) || !S_ISREG(st.st_mode) || st.st_size<=0 || st.st_size>(off_t)LF_PAGE)
        errx(1,"%s: expected nonempty regular file up to 32 MiB",name);
    size_t bytes=(size_t)st.st_size;
    uint8_t *src=scratch->src;
    LF_END("page.open_stat",0);
    LF_MARK();
    /* Parse a stable copy so an edit cannot race the digest. */
    size_t pos=0;
    while (pos<bytes) {
        ssize_t r=read(fd,src+pos,bytes-pos);
        if (r<0 && errno==EINTR) continue;
        if (r<=0) errx(1,"%s: short read",name);
        pos+=(size_t)r;
    }
    close(fd);
    LF_END("page.read_close",bytes);
    LF_MARK();
    uint8_t hash[32];
    if (!SHA256(src,bytes,hash)) errx(1,"SHA-256 failed");
    if (!b->out) memcpy(b->hashes[b->page],hash,32);
    else if (memcmp(b->hashes[b->page],hash,32)) errx(1,"%s: changed between passes",name);
    LF_END("page.sha_check",bytes);
    if (b->out && b->page<scratch->prefix.page) {
        if (b->page+1==scratch->prefix.page) {
            LF_MARK();
            copy_prefix(b,scratch);
            LF_END("page.copy_prefix",0);
        }
        return;
    }
    LF_MARK();
    struct json_tokener *t=json_tokener_new();
    if (!t) errx(1,"JSON allocation");
    json_tokener_set_flags(t,JSON_TOKENER_STRICT|JSON_TOKENER_VALIDATE_UTF8);
    J *root=json_tokener_parse_ex(t,(const char *)src,(int)bytes);
    if (json_tokener_get_error(t)!=json_tokener_success || json_tokener_get_parse_end(t)!=bytes ||
        !type(root,json_type_object)) errx(1,"%s: invalid JSON page",name);
    json_tokener_free(t);
    LF_END("page.parse",bytes);
    LF_MARK();
    J *a=get(root,"data");
    const char *table=str(get(root,"table"));
    if (!table || strcmp(table,"lfunc_lfunctions") || !type(a,json_type_array) ||
        !json_object_array_length(a) || json_object_array_length(a)>100)
        errx(1,"%s: expected 1..100 rows from lfunc_lfunctions",name);
    Pass *p=&scratch->prefix;
    const Header *cap=&scratch->cap;
    size_t rows=json_object_array_length(a);
    /* Full source bytes bound each vector in elements. Decoded strings
       use no more bytes than their JSON tokens including quotes. Allow
       five converted integers per row too. Guard every write separately. */
    if (!b->out && p->out && p->page==b->page && b->h.rows+rows<=cap->rows &&
        b->h.chars+bytes+120*rows<=cap->chars && b->h.nz+bytes<=cap->nz &&
        b->h.nc+bytes<=cap->nc) {
        p->name=name;
        for (p->index=0;p->index<json_object_array_length(a);p->index++)
            ingest(p,json_object_array_get_idx(a,p->index));
        p->page++;
        b->h=p->h;
        LF_END("page.cook_prefix",bytes);
    } else {
        for (;b->index<rows;b->index++)
            ingest(b,json_object_array_get_idx(a,b->index));
        if (b->out) LF_END("page.fill",bytes);
        else LF_END("page.size",bytes);
    }
    LF_MARK();
    json_object_put(root);
    LF_END("page.release",bytes);
}

static int compare(const void *a,const void *b) {
    return strcmp(*(const char *const *)a,*(const char *const *)b);
}
int pack(const char *path,int count,char **files) {
    if (count<1 || count>10000) errx(1,"expected 1..10000 pages");
    Header h={.magic=LF_MAGIC,.pages=(unsigned)count,.chars=1};
    Pass a={.h=h,.hashes=calloc((size_t)count,32)};
    if (!a.hashes) err(1,"page digests");
    LF_BEGIN();
    Scratch scratch={.src=mmap(NULL,LF_PAGE,PROT_READ|PROT_WRITE,
                         MAP_PRIVATE|MAP_ANONYMOUS,-1,0)};
    if (scratch.src==MAP_FAILED) err(1,"page scratch");
    init_prefix(&scratch,(unsigned)count);
    LF_END("pack.scratch",LF_PAGE+scratch.cache.bytes);
    for (;a.page<(unsigned)count;a.page++) page(&a,files[a.page],&scratch);
    LF_MARK();
    size_t bytes=lf_layout(NULL,&a.h,NULL,LF_CAP);
    if (!bytes) errx(1,"image exceeds format limits, split the snapshot");
    uint8_t *data=mmap(NULL,bytes,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    if (data==MAP_FAILED) err(1,"image mmap");
    memcpy(data,&a.h,sizeof a.h);
    LF v;
    if (lf_layout(&v,&a.h,data,bytes)!=bytes) errx(1,"layout error");
    memcpy((void *)v.source,a.hashes,(size_t)count*32);
    Pass b={.h=h,.out=&v,.hashes=a.hashes,.cap=&a.h};
    LF_END("pack.layout_map",bytes);
    for (;b.page<(unsigned)count;b.page++) page(&b,files[b.page],&scratch);
    munmap(scratch.src,LF_PAGE);
    lf_close(&scratch.cache);
    LF_MARK();
    free(a.hashes);
    if (memcmp(&a.h,&b.h,sizeof h)) errx(1,"counts changed between passes");
    const char **sorted=calloc(v.n,sizeof *sorted);
    if (!sorted) err(1,"label check");
    for (size_t i=0;i<v.n;i++) sorted[i]=lf_label(&v,i);
    qsort(sorted,v.n,sizeof *sorted,compare);
    for (size_t i=1;i<v.n;i++)
        if (!strcmp(sorted[i-1],sorted[i])) errx(1,"duplicate label %s",sorted[i]);
    free(sorted);
    LF_END("pack.labels",0);
    LF_MARK();
    if (!SHA256(data,bytes-32,data+bytes-32)) errx(1,"SHA-256 failed");
    LF_END("pack.digest",bytes-32);
    if (lf_publish(path,data,bytes)) err(1,"%s",path);
    munmap(data,bytes);
    return 0;
}
