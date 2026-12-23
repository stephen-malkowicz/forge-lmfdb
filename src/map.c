#define _GNU_SOURCE
#include "internal.h"
#include "meter.h"
#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <openssl/evp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

void lf_hex(char dst[65], const uint8_t hash[32]) {
    const char hex[]="0123456789abcdef";
    for (size_t i=0;i<32;i++) {
        dst[2*i]=hex[hash[i]>>4];
        dst[2*i+1]=hex[hash[i]&15];
    }
    dst[64]=0;
}

/* Build and open use this same order. A null view measures the allocation.
   Caps bound layout sums well below SIZE_MAX even on corrupt input. */
size_t lf_layout(LF *v, const Header *h, const uint8_t *data, size_t len) {
    if (memcmp(h->magic,LF_MAGIC,8) || h->reserved[0] || h->reserved[1] ||
        !h->rows || h->rows>1000000 || !h->pages || h->pages>10000 ||
        h->nz>LF_CAP/8 || h->nc>LF_CAP/8 || !h->chars || h->chars>LF_CAP) return 0;
    size_t n=h->rows, at=sizeof(*h);
#define FIELD(name,count) do { \
    at=(at+63)&~(size_t)63; \
    size_t end=at+(count)*sizeof(*v->name); \
    if (end>len) return 0; \
    if (v) v->name=(__typeof__(v->name))(data+at); \
    at=end; \
} while (0)
    FIELD(source,h->pages);
    FIELD(row,n);
    FIELD(degree,n);
    FIELD(weight,n);
    FIELD(order,n);
    FIELD(accuracy,n);
    FIELD(primitive,n);
    FIELD(rational,n);
    FIELD(self_dual,n);
    FIELD(z1,n);
    FIELD(zoff,n+1);
    FIELD(coff,n+1);
    FIELD(zeros,h->nz);
    FIELD(coeff,h->nc);
    FIELD(pool,h->chars);
#undef FIELD
    if (v) {
        v->base=data;
        v->bytes=len;
        v->n=n;
        v->pages=h->pages;
    }
    return at+32<=len ? at+32 : 0;
}

static int valid(const LF *v,const Header *h) {
    if (v->pool[0] || v->pool[h->chars-1] || v->zoff[0] || v->coff[0] ||
        v->zoff[v->n]!=h->nz || v->coff[v->n]!=h->nc) return 0;
    for (size_t i=0;i<v->n;i++) {
        const LFRow *r=v->row+i;
        if (r->page>=h->pages || r->row>=100 || !r->label || !r->conductor ||
            r->label>=h->chars || r->conductor>=h->chars || r->lhash>=h->chars ||
            r->origin>=h->chars || r->root>=h->chars || v->degree[i]<1 ||
            v->primitive[i]>2 || v->rational[i]>2 || v->self_dual[i]>2 ||
            v->zoff[i]>v->zoff[i+1] || v->zoff[i+1]>h->nz ||
            v->coff[i]>v->coff[i+1] || v->coff[i+1]>h->nc) return 0;
        if (v->zoff[i]==v->zoff[i+1]) {
            if (!isnan(v->z1[i])) return 0;
        } else if (v->zeros[v->zoff[i]]!=v->z1[i]) return 0;
        double last=0;
        for (size_t j=v->zoff[i];j<v->zoff[i+1];j++) {
            double x=v->zeros[j];
            if (!isfinite(x) || x<=0 || x<last) return 0;
            last=x;
        }
    }
    return 1;
}

/* Reuse the hashed prefix for both trailer verification and file identity. */
static int digest(const uint8_t *data,size_t len,uint8_t sum[32]) {
    EVP_MD_CTX *ctx=EVP_MD_CTX_new(), *prefix=EVP_MD_CTX_new();
    unsigned int n=0;
    int ok=ctx && prefix && EVP_DigestInit_ex(ctx,EVP_sha256(),NULL)==1 &&
        EVP_DigestUpdate(ctx,data,len-32)==1 && EVP_MD_CTX_copy_ex(prefix,ctx)==1 &&
        EVP_DigestFinal_ex(prefix,sum,&n)==1 && n==32 && !memcmp(sum,data+len-32,32) &&
        EVP_DigestUpdate(ctx,data+len-32,32)==1 && EVP_DigestFinal_ex(ctx,sum,&n)==1 && n==32;
    EVP_MD_CTX_free(prefix);
    EVP_MD_CTX_free(ctx);
    return ok;
}

int lf_open(LF *v, const char *path) {
    LF_BEGIN();
    *v=(LF){0};
    int fd=open(path,O_RDONLY|O_CLOEXEC|O_NOFOLLOW);
    if (fd<0) return -1;
    struct stat st;
    if (fstat(fd,&st) || !S_ISREG(st.st_mode) ||
        st.st_size<96 || st.st_size>(off_t)LF_CAP) {
        close(fd); errno=EINVAL; return -1;
    }
    size_t size=(size_t)st.st_size;
    LF_END("open.stat",0);
    LF_MARK();
    void *p=mmap(NULL,size,PROT_READ,MAP_PRIVATE,fd,0);
    int saved=errno;
    LF_END("open.mmap",size);
    close(fd);
    if (p==MAP_FAILED) {errno=saved; return -1;}
    const uint8_t *data=p;
    uint8_t sum[32];
    LF_MARK();
    int ok=lf_layout(v,p,data,size)==size;
    LF_END("open.layout",0);
    LF_MARK();
    if (ok) ok=digest(data,size,sum);
    LF_END("open.digest",size);
    LF_MARK();
    if (ok) ok=valid(v,p);
    LF_END("open.structure",size);
    if (!ok) {
        munmap(p,size);
        *v=(LF){0}; errno=EINVAL; return -1;
    }
    lf_hex(v->image_sha256,sum);
    return 0;
}

void lf_close(LF *v) {
    LF_BEGIN();
    if (v->base) munmap((void *)v->base,v->bytes);
    LF_END("close.munmap",v->bytes);
    *v=(LF){0};
}

/* Same-directory publication with no overwrite, including readers' images. */
int lf_publish(const char *path, const void *map, size_t bytes) {
    char *tmp;
    if (asprintf(&tmp,"%s.tmp.XXXXXX",path)<0) return -1;
    /* Use a trusted, stable destination directory. A directory sync failure
       after link leaves a verified file visible with uncertain durability. */
    LF_BEGIN();
    char *slash=strrchr(tmp,'/');
    if (slash) *slash=0;
    int dir=open(slash?(*tmp?tmp:"/"):".",O_RDONLY|O_DIRECTORY|O_CLOEXEC);
    if (slash) *slash='/';
    if (dir<0) {free(tmp);return -1;}
    int fd=mkstemp(tmp);
    if (fd<0) {int e=errno; close(dir);free(tmp);errno=e;return -1;}
    LF_END("publish.create",0);
    LF_MARK();
    int rc=-1;
    size_t pos=0;
    while (pos<bytes) {
        ssize_t wrote=write(fd,(const uint8_t *)map+pos,bytes-pos);
        if (wrote<0 && errno==EINTR) continue;
        if (wrote<=0) goto out;
        pos+=(size_t)wrote;
    }
    LF_END("publish.write",bytes);
    LF_MARK();
    if (fchmod(fd,0400) || fsync(fd)) goto out;
    LF_END("publish.sync_file",bytes);
    if (close(fd)) {fd=-1;goto out;}
    fd=-1;
    LF check;
    if (lf_open(&check,tmp)) goto out;
    lf_close(&check);
    LF_MARK();
    rc=link(tmp,path);
out:
    {
        int saved=errno;
        if (fd>=0) close(fd);
        if (unlink(tmp) && rc==0) {rc=-1; saved=errno;}
        if (rc==0) {
            LF_END("publish.link_unlink",0);
            LF_MARK();
            if (fsync(dir)) {rc=-1; saved=errno;}
            LF_END("publish.sync_dir",0);
        }
        close(dir);
        free(tmp);
        errno=saved;
    }
    return rc;
}
