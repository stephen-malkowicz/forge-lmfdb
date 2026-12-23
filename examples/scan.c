#include "lf.h"
#include <stdio.h>

int main(int argc, char **argv) {
    if (argc!=2) return 2;
    LF v;
    if (lf_open(&v,argv[1])) { perror("lf_open"); return 1; }
    printf("first positive zero below 10: %zu\n",lf_count(&v,0,10));
    for (size_t i=0;i<v.n;i++)
        printf("%s\t%.12g\n",lf_label(&v,i),v.z1[i]);
    lf_close(&v);
    return 0;
}
