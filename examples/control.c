/* Offline calibration only. No remote labels or zero ordinates are asserted.
   For each odd prime r up to 541, mark the nonzero squares in Z/r.
   This gives the first 100 coefficients of the quadratic character mod r. */
#include <stdio.h>

int main(void) {
    int n=0;
    fputs("{\"table\":\"lfunc_lfunctions\",\"source\":\"local quadratic character control\",\"data\":[\n",stdout);
    for (int r=3;r<=541;r+=2) {
        int composite=0;
        for (int k=3;k*k<=r;k+=2) if (r%k==0) { composite=1; break; }
        if (composite) continue;
        unsigned char square[542]={0};
        for (int k=1;k<r;k++) square[(k*k)%r]=1;
        printf("%s{\"label\":\"1-control-%d\",\"degree\":1,\"conductor\":%d,"
               "\"rational\":true,\"motivic_weight\":0,\"dirichlet_coefficients\":[",
               n++?",\n":"",r,r);
        for (int k=1;k<=100;k++)
            printf("%s%d",k>1?",":"",k%r==0 ? 0 : square[k%r]?1:-1);
        fputs("]}",stdout);
    }
    puts("\n]}");
    return n!=99 || ferror(stdout);
}
