/* Link-time fault injection for pack.c and map.c, tests only. */
#define _GNU_SOURCE
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

ssize_t __real_read(int,void *,size_t);
int __real_fsync(int);
static int mode(const char *s) {
    const char *t=getenv("LF_FAIL");
    return t && !strcmp(t,s);
}
ssize_t __wrap_read(int fd,void *buf,size_t n) {
    static int calls;
    ssize_t got=__real_read(fd,buf,n);
    if (got>0 && ++calls==2 && mode("change"))
        ((unsigned char *)buf)[0]^=1;
    return got;
}
int __wrap_fsync(int fd) {
    struct stat s;
    if (!fstat(fd,&s) && mode(S_ISDIR(s.st_mode)?"dir":"file")) {
        errno=EIO;
        return -1;
    }
    return __real_fsync(fd);
}
