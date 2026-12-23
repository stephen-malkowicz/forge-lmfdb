#ifndef LF_RANGE_H
#define LF_RANGE_H
#include "lf.h"

/* Direct count over a borrowed, immutable LF view. Same [lo,hi) as lf_count. */
int lf_range_has_avx512(void);
size_t lf_count_fast(const LF *v, double lo, double hi);

/* Owned snapshot of z1, excluding NaNs, preserving multiplicities. Initialize
   LFIndex index = {0}. Build once while LF is open, then the source may close.
   Share only for read-only queries. Close after all readers have finished.
   The owner must not be copied. Functions returning int use -1 and errno. */
typedef struct {
    const double *values;
    size_t n;
} LFIndex;
int lf_index_build(LFIndex *index, const LF *v);
size_t lf_index_count(const LFIndex *index, double lo, double hi);
int lf_index_close(LFIndex *index);
#endif
