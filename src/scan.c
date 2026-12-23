#include "lf.h"

size_t lf_count(const LF *v, double lo, double hi) {
    const double *z=v->z1;
    size_t total=0;
    /* Both comparisons exclude NaN. */
#pragma omp simd reduction(+:total)
    for (size_t i=0;i<v->n;i++)
        total+=(size_t)((z[i]>=lo) & (z[i]<hi));
    return total;
}
