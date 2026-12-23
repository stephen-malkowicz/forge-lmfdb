/* Deterministic, offline validation of the fetch boundary. No network calls.
   Optional argument sets the number of seeded mutation rounds. */
#define main fetch_cli
#include "../src/fetch.c"
#undef main
#undef NDEBUG
#include <assert.h>

enum { CAP=8192 };
static const Filters filters={.label="1-5-5.2-r1-0-0",.degree=1,.conductor=5,
                              .primitive=1,.rational=0,.pages=100};
static uint64_t rng=UINT64_C(0x85a72ea143d35b29);
static size_t calls, accepted;
static uint64_t draw(void) {
    rng^=rng<<13;
    rng^=rng>>7;
    rng^=rng<<17;
    return rng;
}

static size_t page(char *buf, int start) {
    char query[URL_CAP],next[URL_CAP];
    url(query,&filters,start);
    url(next,&filters,start+1);
    int n=snprintf(buf,CAP,"{\"table\":\"lfunc_lfunctions\",\"start\":%d,\"offset\":%d,"
                   "\"query\":\"%s\",\"next\":\"%s\",\"data\":[{\"id\":9007199254740993,"
                   "\"label\":\"1-5-5.2-r1-0-0\",\"conductor\":5,\"degree\":1,"
                   "\"primitive\":true,\"rational\":false,\"positive_zeros\":["
                   "\"6.18357819545085391437751730970\"]}]}",
                   start,start+1,query+strlen(HOST),next+strlen(HOST));
    assert(n>0 && n<CAP);
    return (size_t)n;
}

/* Success may advance the cursor. A rejected page cannot advance it, even
   if its first rows would be valid. Verification cannot alter captured bytes. */
static int check(char *buf, size_t size, int start, int64_t before) {
    Body b={.buf=buf,.used=size};
    char copy[CAP];
    assert(size<=CAP);
    memcpy(copy,buf,size);
    int64_t cursor=before;
    int n=verify(&b,&filters,start,&cursor);
    assert(!memcmp(copy,buf,size));
    assert(n>=-1 && n<=100);
    if (n<=0) assert(cursor==before);
    else assert(cursor>before);
    calls++;
    accepted+=(size_t)(n>=0);
    return n;
}

static void replace_once(const char *base, const char *part, const char *replacement,
                         int should_pass) {
    char buf[CAP];
    const char *p=strstr(base,part);
    assert(p);
    int n=snprintf(buf,sizeof buf,"%.*s%s%s",(int)(p-base),base,replacement,p+strlen(part));
    assert(n>0 && n<CAP);
    assert(check(buf,(size_t)n,0,-1)==(should_pass?1:-1));
}

static void fixed(void) {
    char base[CAP];
    for (int start=0;start<=9900;start+=100) {
        size_t n=page(base,start);
        assert(check(base,n,start,INT64_C(9007199254740992))==1);
        assert(check(base,n,start,INT64_C(9007199254740993))==-1);
        assert(check(base,n,start+1,-1)==-1);
    }
    size_t n=page(base,0);
    assert(check(base,n,-1,-1)==-1);
    assert(check(base,n,INT_MAX,-1)==-1);
    for (size_t i=0;i<n;i++) assert(check(base,i,0,-1)==-1);
    /* Changing any literal path byte must invalidate either echo. */
    const char *key[]={"\"query\":\"","\"next\":\""};
    for (size_t j=0;j<2;j++) {
        char *p=strstr(base,key[j])+strlen(key[j]);
        while (*p!='"') {
            *p^=1;
            assert(check(base,n,0,-1)==-1);
            *p^=1;
            p++;
        }
    }
    const char *fields[]={"\"start\":0","\"offset\":1","\"id\":9007199254740993",
                          "\"degree\":1","\"conductor\":5","\"primitive\":true",
                          "\"rational\":false","\"label\":\"1-5-5.2-r1-0-0\"",
                          "\"table\":\"lfunc_lfunctions\""};
    const char *bad[]={"null","[]","{}","0.0","\"0\"","\"\\u0000\"","-1","1e999"};
    for (size_t i=0;i<sizeof fields/sizeof *fields;i++) {
        for (size_t j=0;j<sizeof bad/sizeof *bad;j++) {
            char field[128];
            snprintf(field,sizeof field,"%.*s%s",(int)strcspn(fields[i],":")+1,fields[i],bad[j]);
            replace_once(base,fields[i],field,0);
        }
    }
    replace_once(base,"9007199254740993","9223372036854775807",1);
    replace_once(base,"9007199254740993","9223372036854775808",0);
    replace_once(base,"9007199254740993","18446744073709551615999",0);
    replace_once(base,"6.183","\xff",0);
    replace_once(base,"\"data\":[{","\"data\":[null,{",0);
    char second[CAP],*p;
    strcpy(second,base);
    p=strstr(second,"\"offset\":1");
    assert(p); p[strlen("\"offset\":")]='2';
    p=strstr(second,"&_offset=1");
    assert(p); p[strlen("&_offset=")]='2';
    replace_once(second,"}]}","},null]}",0);

    Body b={.buf=base,.used=SIZE_MAX};
    int64_t last=-1;
    assert(verify(&b,&filters,0,&last)==-1);
    assert(receive(base,1,1,&b)==0);
    b.used=0;
    assert(receive(base,SIZE_MAX,2,&b)==0);
    b.used=PAGE_CAP;
    assert(receive(base,1,1,&b)==0);
    assert(verify(NULL,&filters,0,&last)==-1);
}

int main(int argc, char **argv) {
    int64_t rounds=argc==1?10000:argc==2?positive(argv[1]):0;
    if (!rounds || rounds>10000000) return 2;
    fixed();
    char src[CAP],mut[CAP];
    size_t n=page(src,100);
    for (int64_t r=0;r<rounds;r++) {
        memcpy(mut,src,n);
        size_t len=n;
        size_t changes=1+draw()%8;
        for (size_t i=0;i<changes && len;i++) {
            size_t at=draw()%len;
            switch (draw()%5) {
            case 0: mut[at]^=(char)(1u<<(draw()%8)); break;
            case 1: mut[at]=(char)draw(); break;
            case 2: memmove(mut+at,mut+at+1,len-at-1); len--; break;
            case 3: memmove(mut+at+1,mut+at,len-at); mut[at]=(char)draw(); len++; break;
            default: len=at; break;
            }
        }
        (void)check(mut,len,100,-1);
    }
    printf("lfetch offline fuzz: %zu checks, %zu accepted, %zu rejected, %" PRId64
           " seeded mutations\n",calls,accepted,calls-accepted,rounds);
    return 0;
}
