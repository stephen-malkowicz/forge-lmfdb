/* Bounded LMFDB snapshot client. One origin, no redirects or API-provided URLs. */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <curl/curl.h>
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <limits.h>
#include <openssl/sha.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <json-c/json.h>

#define HOST "https://www.lmfdb.org"
#define API "/api/lfunc_lfunctions/?_format=json&_fields=" \
    "label,Lhash,conductor,degree,primitive,rational,self_dual,motivic_weight," \
    "order_of_vanishing,root_number,accuracy,positive_zeros,z1,z2,z3,origin," \
    "dirichlet_coefficients,euler_factors,bad_primes,central_character," \
    "analytic_normalization&_sort=id"
enum { PAGE_CAP = 32 * 1024 * 1024, TOTAL_CAP = 256 * 1024 * 1024, URL_CAP = 2048 };
typedef struct {
    const char *label;
    int64_t conductor, degree;
    int primitive, rational, pages;
} Filters;
typedef struct { char *buf; size_t used; } Body;

static int usage(FILE *out) {
    fputs("Usage: lfetch OUTDIR [--label LABEL] [--conductor N] [--degree N]\n"
          "             [--primitive 0|1] [--rational 0|1] [--pages 1..100]\n"
          "Select at least one label, degree or conductor. Default budget is 1 page.\n"
          "OUTDIR must be a new directory in an existing parent.\n", out);
    return out == stdout ? 0 : 2;
}

static int64_t positive(const char *s) {
    if (!*s || strspn(s, "0123456789") != strlen(s)) return 0;
    errno = 0;
    intmax_t v = strtoimax(s, NULL, 10);
    return errno || v > INT64_MAX ? 0 : (int64_t)v;
}

static int parse(int argc, char **argv, Filters *f) {
    if (argc < 4 || argc % 2 || !argv[1][0] || argv[1][strlen(argv[1])-1]=='/') return 0;
    for (int i=2; i<argc; i+=2) {
        const char *k=argv[i], *v=argv[i+1];
        for (int j=2; j<i; j+=2) if (!strcmp(k,argv[j])) return 0;
        if (!strcmp(k,"--label")) {
            if (!*v || strlen(v)>512) return 0;
            if (strspn(v,"0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ._-")!=strlen(v)) return 0;
            f->label=v;
        } else if (!strcmp(k,"--conductor")) {
            if (!(f->conductor=positive(v))) return 0;
        } else if (!strcmp(k,"--degree")) {
            if (!(f->degree=positive(v))) return 0;
        } else if (!strcmp(k,"--primitive") || !strcmp(k,"--rational")) {
            if (strcmp(v,"0") && strcmp(v,"1")) return 0;
            if (!strcmp(k,"--primitive")) f->primitive=*v-'0';
            else f->rational=*v-'0';
        } else if (!strcmp(k,"--pages")) {
            int64_t p = positive(v);
            if (!p || p>100) return 0;
            f->pages=(int)p;
        } else return 0;
    }
    return f->label || f->degree || f->conductor;
}

/* Inputs are restricted to unreserved ASCII. The API echoes this path verbatim. */
static void url(char *dest, const Filters *f, int offset) {
    char degree[48]="", conductor[48]="";
    if (f->degree) snprintf(degree,sizeof degree,"&degree=i%" PRId64,f->degree);
    if (f->conductor) snprintf(conductor,sizeof conductor,"&conductor=i%" PRId64,f->conductor);
    snprintf(dest,URL_CAP,HOST API "%s%s%s%s%s%s&_offset=%d",
             f->label?"&label=s":"", f->label?f->label:"",degree,conductor,
             f->primitive<0?"":f->primitive?"&primitive=pyTrue":"&primitive=pyFalse",
             f->rational<0?"":f->rational?"&rational=pyTrue":"&rational=pyFalse", offset);
}

static size_t receive(char *ptr, size_t size, size_t nmemb, void *ctx) {
    Body *b=ctx;
    if (!b || !b->buf || !ptr || !size || b->used>PAGE_CAP ||
        nmemb>(PAGE_CAP-b->used)/size) return 0;
    size_t n=size*nmemb;
    memcpy(b->buf+b->used,ptr,n);
    b->used+=n;
    return n;
}

static json_object *get(json_object *o, const char *key) {
    json_object *v=NULL;
    json_object_object_get_ex(o,key,&v);
    return v;
}
static int eq(json_object *v, const char *s) {
    return json_object_is_type(v,json_type_string) &&
        (size_t)json_object_get_string_len(v)==strlen(s) && !strcmp(json_object_get_string(v),s);
}
static int64_t integer(json_object *o, const char *k) {
    json_object *v=get(o,k);
    /* JSON-C saturates signed conversion for large unsigned integers. */
    if (!json_object_is_type(v,json_type_int) || json_object_get_uint64(v)>INT64_MAX) return -1;
    int64_t value=json_object_get_int64(v);
    return value>=0?value:-1;
}
static int boolean(json_object *o, const char *k, int expected) {
    json_object *v=get(o,k);
    return expected<0 || (json_object_is_type(v,json_type_boolean) &&
                          !!json_object_get_boolean(v)==expected);
}

/* Reject stale pages, changed filters and unexpected server pagination. */
static int verify(Body *b, const Filters *f, int start, int64_t *last_id) {
    if (!b || !b->buf || !b->used || b->used>PAGE_CAP || !f || !last_id ||
        start<0 || start>9900 || *last_id< -1 || memchr(b->buf,0,b->used)) return -1;
    int n=-1;
    int64_t cursor=*last_id;
    struct json_tokener *tok=json_tokener_new();
    if (!tok) return -1;
    json_tokener_set_flags(tok,JSON_TOKENER_STRICT|JSON_TOKENER_VALIDATE_UTF8);
    json_object *root=json_tokener_parse_ex(tok,b->buf,(int)b->used);
    if (json_tokener_get_error(tok)!=json_tokener_success ||
        json_tokener_get_parse_end(tok)!=b->used || !json_object_is_type(root,json_type_object)) goto out;
    json_object *rows=get(root,"data");
    if (!eq(get(root,"table"),"lfunc_lfunctions") || integer(root,"start")!=start ||
        !json_object_is_type(rows,json_type_array) || json_object_array_length(rows)>100) goto out;
    int count=(int)json_object_array_length(rows);
    char path[URL_CAP];
    url(path,f,start);
    if (!eq(get(root,"query"),path+strlen(HOST))) goto out;
    url(path,f,start+count);
    if (integer(root,"offset")!=start+count || !eq(get(root,"next"),path+strlen(HOST))) goto out;
    for (int i=0;i<count;i++) {
        json_object *row=json_object_array_get_idx(rows,(size_t)i);
        if (!json_object_is_type(row,json_type_object)) goto out;
        int64_t id=integer(row,"id");
        if (id<=cursor ||
            (f->label && !eq(get(row,"label"),f->label)) ||
            (f->degree && integer(row,"degree")!=f->degree) ||
            (f->conductor && integer(row,"conductor")!=f->conductor) ||
            !boolean(row,"primitive",f->primitive) || !boolean(row,"rational",f->rational)) goto out;
        cursor=id;
    }
    *last_id=cursor;
    n=count;
out:
    json_object_put(root);
    json_tokener_free(tok);
    return n;
}

static int store_page(int fd, const Body *b) {
    for (size_t pos=0;pos<b->used;) {
        ssize_t written=write(fd,b->buf+pos,b->used-pos);
        if (written<0 && errno==EINTR) continue;
        if (written<=0) return -1;
        pos+=(size_t)written;
    }
    return fsync(fd);
}

static int collect(CURL *c, const Filters *f, int dir, FILE *manifest, Body *b) {
    size_t bytes=0;
    int rows=0, count=0;
    int64_t last_id=-1;
    char link[URL_CAP];
#define SET(opt,arg) if (curl_easy_setopt(c,CURLOPT_##opt,arg)!=CURLE_OK) return 1
    const char *ca=getenv("CURL_CA_BUNDLE");
    if (!ca || !*ca) ca=getenv("SSL_CERT_FILE");
    if (ca && *ca) { SET(CAINFO,ca); }
    SET(USERAGENT,"Forge-LMFDB/1.0");
    SET(FOLLOWLOCATION,0L);
    SET(CONNECTTIMEOUT,15L);
    SET(TIMEOUT,90L);
    SET(ACCEPT_ENCODING,"");
    SET(WRITEFUNCTION,receive);
    SET(WRITEDATA,b);
    fprintf(manifest,"{\n  \"schema\":\"forge.lmfdb.fetch/v1\",\"page_budget\":%d,\"pages\":[\n",f->pages);
    for (int page=0;page<f->pages;page++) {
        if (page) sleep(2);
        b->used=0;
        url(link,f,rows);
        SET(URL,link);
        CURLcode rc=curl_easy_perform(c);
        long status=0;
        curl_easy_getinfo(c,CURLINFO_RESPONSE_CODE,&status);
        if (rc!=CURLE_OK || status!=200) {
            fprintf(stderr,"lfetch: page %d HTTP %ld, %s. No retries.\n",page,status,
                    rc==CURLE_OK?"unexpected response":curl_easy_strerror(rc));
            return 1;
        }
        if ((bytes+=b->used)>TOTAL_CAP) {
            fputs("lfetch: response budget exceeded. Narrow your filters.\n",stderr);
            return 1;
        }
        size_t first=0;
        while (first<b->used && strchr(" \t\r\n",b->buf[first])) first++;
        if (first==b->used || b->buf[first]!='{') {
            fputs("lfetch: expected a JSON object, got an empty or non-JSON response. "
                  "Possible access challenge. Stopping.\n",stderr);
            return 1;
        }
        count=verify(b,f,rows,&last_id);
        if (count<0 || (!count && !rows)) {
            fprintf(stderr,"lfetch: page %d: %s\n",page,count<0?
                    "malformed JSON, mismatched filters, order or pagination":"no matches");
            return 1;
        }
        if (!count) break;
        unsigned char digest[SHA256_DIGEST_LENGTH];
        if (!SHA256((unsigned char *)b->buf,b->used,digest)) return 1;
        char name[32];
        snprintf(name,sizeof name,"page-%04d.json",page);
        int fd=openat(dir,name,O_WRONLY|O_CREAT|O_EXCL,0600);
        if (fd<0) { perror("lfetch: page open"); return 1; }
        int fail=store_page(fd,b);
        if (close(fd) || fail) { perror("lfetch: page write"); return 1; }
        fprintf(manifest,"%s    {\"file\":\"%s\",\"url\":\"%s\",\"received_unix\":%jd,"
                "\"start\":%d,\"rows\":%d,\"bytes\":%zu,\"sha256\":\"",page?",\n":"",
                name,link,(intmax_t)time(NULL),rows,count,b->used);
        for (size_t i=0;i<sizeof digest;i++) fprintf(manifest,"%02x",digest[i]);
        fputs("\"}",manifest);
        rows+=count;
        if (count<100) break;
    }
#undef SET
    fprintf(manifest,"\n  ],\"rows\":%d,\"stop\":\"%s\"\n}\n",rows,
            count==100?"page_budget":count?"short_page":"empty_page");
    if (ferror(manifest) || fflush(manifest) || fsync(fileno(manifest)) || fsync(dir)) {
        perror("lfetch: manifest write");
        return 1;
    }
    return 0;
}

int main(int argc, char **argv) {
    Filters f={.primitive=-1,.rational=-1,.pages=1};
    if (argc==2 && !strcmp(argv[1],"--help")) return usage(stdout);
    if (!parse(argc,argv,&f)) return usage(stderr);
    struct stat st;
    if (!lstat(argv[1],&st) || errno!=ENOENT) {
        fputs("lfetch: output exists or is inaccessible\n",stderr);
        return 1;
    }
    char temp[PATH_MAX];
    if (snprintf(temp,sizeof temp,"%s.partial.XXXXXX",argv[1])>=(int)sizeof temp ||
        !mkdtemp(temp)) { fputs("lfetch: cannot create staging directory\n",stderr); return 1; }
    int rc=1, dir=open(temp,O_RDONLY|O_DIRECTORY);
    if (dir<0) { perror("lfetch: staging"); rmdir(temp); return 1; }
    int fd=openat(dir,"manifest.json",O_CREAT|O_WRONLY|O_EXCL,0600);
    FILE *out=fd<0?NULL:fdopen(fd,"w");
    if (!out) { perror("lfetch: manifest"); if (fd>=0) close(fd); }
    else {
        if (curl_global_init(CURL_GLOBAL_DEFAULT)==CURLE_OK) {
            CURL *c=curl_easy_init();
            Body b={.buf=mmap(NULL,PAGE_CAP,PROT_READ|PROT_WRITE,
                              MAP_PRIVATE|MAP_ANONYMOUS,-1,0)};
            if (b.buf==MAP_FAILED) perror("lfetch: page mmap");
            else if (c) rc=collect(c,&f,dir,out,&b);
            if (c) curl_easy_cleanup(c);
            if (b.buf!=MAP_FAILED) munmap(b.buf,PAGE_CAP);
            curl_global_cleanup();
        }
        if (fclose(out)) rc=1;
    }
    if (!rc && renameat2(AT_FDCWD,temp,AT_FDCWD,argv[1],RENAME_NOREPLACE)) {
        perror("lfetch: publish"); rc=1;
    }
    if (rc) {
        unlinkat(dir,"manifest.json",0);
        for (int i=0;i<f.pages;i++) {
            char name[32];
            snprintf(name,sizeof name,"page-%04d.json",i);
            unlinkat(dir,name,0);
        }
        rmdir(temp);
    } else printf("%s/manifest.json\n",argv[1]);
    close(dir);
    return rc;
}
