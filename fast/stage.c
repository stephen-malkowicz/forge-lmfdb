#define _GNU_SOURCE
#include "stage.h"
#include <sys/mman.h>
#include <errno.h>

/* Each live wire contributes +1 from birth through the cut just before
   its last reader. Track last readers in reverse with one byte per wire.
   In reverse order a set insertion occurs at that last reader, and removal
   occurs at birth. Wires with no readers have no live cuts. */
int forge_width(const Gate *g,size_t n,const uint32_t *out,size_t len,Width *w) {
    if (!w || !out || !len || (!g && n) || n>UINT32_MAX-2 ||
        n>SIZE_MAX/sizeof(uint8_t)-2) {errno=EINVAL;return -1;}
    size_t bytes=(n+2)*sizeof(uint8_t);
    uint8_t *seen=mmap(NULL,bytes,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    if (seen==MAP_FAILED) return -1;
    Width x={.cut={(uint32_t)(n/3),(uint32_t)((uint64_t)n*2/3)}};
    uint32_t active=0;
    for (size_t j=0;j<len;j++) {
        uint32_t u=out[j];
        if (u>=n+2) goto bad;
        if (u>=2 && !seen[u]) {active++;seen[u]=1;}
    }
    for (size_t i=n;;i--) {
        if (active>x.peak) x.peak=active;
        for (int j=0;j<2;j++) if (i==x.cut[j]) x.live[j]=active;
        if (!i) break;
        Gate v=g[i-1];
        if (v.op>TIMES || v.a>i || v.b>i) goto bad;
        active-=seen[i+1];
        if (v.a>=2 && !seen[v.a]) {active++;seen[v.a]=1;}
        if (v.b>=2 && !seen[v.b]) {active++;seen[v.b]=1;}
    }
    if (munmap(seen,bytes)) return -1;
    *w=x;
    return 0;
bad:
    munmap(seen,bytes);
    errno=EINVAL;
    return -1;
}
