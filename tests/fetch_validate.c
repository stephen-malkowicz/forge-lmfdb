/* Exercise the exact server response checks without connecting to LMFDB. */
#define main fetch_cli
#include "../src/fetch.c"
#undef main
#undef NDEBUG
#include <assert.h>

static int fake_page(int start, int count, int first_id, int64_t *last_id,
                     int degree, int bad_offset, int bad_next, const char *suffix) {
    Filters f={.degree=1,.primitive=1,.rational=0,.pages=2};
    char query[URL_CAP], next[URL_CAP], buf[32768];
    url(query,&f,start);
    url(next,&f,start+count+bad_next);
    FILE *out=fmemopen(buf,sizeof buf,"w");
    assert(out);
    fprintf(out,"{\"table\":\"lfunc_lfunctions\",\"start\":%d,\"offset\":%d,"
            "\"query\":\"%s\",\"next\":\"%s\",\"data\":[",start,start+count+bad_offset,
            query+strlen(HOST),next+strlen(HOST));
    for (int i=0;i<count;i++)
        fprintf(out,"%s{\"id\":%d,\"degree\":%d,\"primitive\":true,\"rational\":false}",
                i?",":"",first_id+i,degree);
    fprintf(out,"]}%s",suffix);
    assert(!fclose(out));
    Body b={.buf=buf,.used=strlen(buf)};
    return verify(&b,&f,start,last_id);
}

int main(void) {
    int64_t id=-1;
    assert(fake_page(0,100,5,&id,1,0,0,"\n")==100 && id==104);
    assert(fake_page(100,1,104,&id,1,0,0,"")==-1);    /* repeated ID */
    assert(fake_page(100,2,105,&id,1,1,0,"")==-1);    /* bad offset */
    assert(fake_page(100,2,105,&id,1,0,1,"")==-1);    /* bad next */
    assert(fake_page(100,2,105,&id,2,0,0,"")==-1);    /* wrong filter */
    assert(fake_page(100,2,105,&id,1,0,0,"{}")==-1);  /* trailing data */
    assert(fake_page(100,101,105,&id,1,0,0,"")==-1);  /* overfull */
    assert(fake_page(100,2,105,&id,1,0,0,"")==2 && id==106);
    assert(fake_page(102,0,107,&id,1,0,0,"")==0 && id==106);
    puts("lfetch pagination and filter tests passed");
    return 0;
}
