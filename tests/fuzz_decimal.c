/* Exercise decimal strings, JSON numbers and Sage-style real objects at
   exponents -250..249. Increasing leading digits give a strict order. */
#include <stdint.h>
#include <stdio.h>
static uint64_t state=UINT64_C(0xa81844a160e87371);
static unsigned digit(void) {
    state^=state<<13;
    state^=state>>7;
    state^=state<<17;
    return (unsigned)(state%10);
}
int main(void) {
    fputs("{\"table\":\"lfunc_lfunctions\",\"data\":[",stdout);
    for (unsigned i=0;i<100;i++) {
        printf("%s{\"label\":\"1-control-%u\",\"degree\":1,\"conductor\":1,\"positive_zeros\":[",i?",":"",i);
        for (int k=0;k<1000;k++) {
            if (k) putchar(',');
            unsigned mode=digit()%3;
            if (mode==1) putchar('"');
            if (mode==2) fputs("{\"__RealLiteral__\":0,\"data\":\"",stdout);
            printf("%d.",1+4*(k%2));
            unsigned n=1+10*digit()+digit();
            for (unsigned j=0;j<n;j++) putchar('0'+(int)digit());
            printf("e%+d",k/2-250);
            if (mode==1) putchar('"');
            if (mode==2) fputs("\",\"prec\":80}",stdout);
        }
        fputs("]}",stdout);
    }
    puts("]}");
    return ferror(stdout);
}
