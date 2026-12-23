#define _GNU_SOURCE
#include "lf_range.h"
#include <errno.h>
#include <float.h>
#include <math.h>
#include <stdlib.h>
#include <sys/mman.h>

#if defined(__FAST_MATH__) || (defined(__FINITE_MATH_ONLY__) && __FINITE_MATH_ONLY__)
#error "Range counts require IEEE NaN comparisons"
#endif
_Static_assert(sizeof(double)==8 && DBL_MANT_DIG==53 && DBL_MAX_EXP==1024,
               "binary64 required");

#if !defined(LF_NO_AVX512) && (defined(__x86_64__) || defined(__i386__)) && \
    (defined(__GNUC__) || defined(__clang__))
#include <immintrin.h>
#define LF_AVX512 1
int lf_range_has_avx512(void) {
    return __builtin_cpu_supports("avx512f") && __builtin_cpu_supports("popcnt");
}

/* Ordered comparisons reject NaN lanes. No read past the last whole vector. */
__attribute__((target("avx512f,popcnt")))
static inline unsigned hits(const double *at, __m512d lo, __m512d hi) {
    const __m512d z=_mm512_loadu_pd(at);
    __mmask8 ge=_mm512_cmp_pd_mask(z,lo,_CMP_GE_OQ);
    __mmask8 in=_mm512_mask_cmp_pd_mask(ge,z,hi,_CMP_LT_OQ);
    return (unsigned)__builtin_popcount((unsigned)in);
}
__attribute__((target("avx512f,popcnt")))
static size_t count512(const double *z, size_t n, double lo, double hi) {
    const __m512d low=_mm512_set1_pd(lo), high=_mm512_set1_pd(hi);
    size_t i=0, a=0, b=0, c=0, d=0;
#ifndef LF_ONE_VECTOR
    for (;n-i>=32;i+=32) {
        a+=hits(z+i,   low,high);
        b+=hits(z+i+8, low,high);
        c+=hits(z+i+16,low,high);
        d+=hits(z+i+24,low,high);
    }
#endif
    size_t total=(a+b)+(c+d);
    for (;n-i>=8;i+=8) total+=hits(z+i,low,high);
    for (;i<n;i++) total+=(z[i]>=lo) & (z[i]<hi);
    return total;
}
#else
int lf_range_has_avx512(void) { return 0; }
#endif

size_t lf_count_fast(const LF *v, double lo, double hi) {
    if (!(lo<hi)) return 0;
#ifdef LF_AVX512
    if (v->n>=8 && lf_range_has_avx512()) return count512(v->z1,v->n,lo,hi);
#endif
    return lf_count(v,lo,hi);
}

static int compare(const void *a, const void *b) {
    const double x=*(const double *)a, y=*(const double *)b;
    return (x>y)-(x<y);
}

/* Many images contain repeated ordinates. Partition into <, == and > once
   per pivot, then forget the equal run. Cap recursion on adversarial input. */
static void sort_values(double *a, size_t n, unsigned depth) {
    if (n<2) return;
    if (!depth) { qsort(a,n,sizeof(*a),compare); return; }
    if (n<=16) {
        for (size_t i=1;i<n;i++) {
            size_t j=i;
            double x=a[i];
            while (j && a[j-1]>x) { a[j]=a[j-1]; j--; }
            a[j]=x;
        }
        return;
    }
    double x=a[0],y=a[n/2],z=a[n-1];
    if (x>y) { double t=x;x=y;y=t; }
    if (y>z) y=z;
    if (y<x) y=x;
    size_t left=0,right=n,i=0;
    while (i<right) {
        double v=a[i];
        if (v<y) { a[i++]=a[left]; a[left++]=v; }
        else if (v>y) { a[i]=a[--right]; a[right]=v; }
        else i++;
    }
    sort_values(a,left,depth-1);
    sort_values(a+right,n-right,depth-1);
}

int lf_index_build(LFIndex *idx, const LF *v) {
    if (!idx || !v || (!v->z1 && v->n)) { errno=EINVAL; return -1; }
    if (idx->values || idx->n) { errno=EBUSY; return -1; }
    if (v->n>SIZE_MAX/sizeof(double)) { errno=EOVERFLOW; return -1; }
    size_t n=0;
    for (size_t i=0;i<v->n;i++) n+=!isnan(v->z1[i]);
    if (!n) return 0;
    const size_t bytes=n*sizeof(double);
    double *data=mmap(NULL,bytes,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    if (data==MAP_FAILED) return -1;
    size_t j=0;
    for (size_t i=0;i<v->n;i++) {
        double x=v->z1[i];
        if (!isnan(x)) data[j++]=x;
    }
    sort_values(data,n,40);
    if (mprotect(data,bytes,PROT_READ)) {
        int saved=errno;
        munmap(data,bytes);
        errno=saved;
        return -1;
    }
    *idx=(LFIndex){.values=data,.n=n};
    return 0;
}

/* Two lower bounds in parallel. Split off the lower half only if every
   element in it is below the bound. Round the residual length up either
   way. On an odd split the extra element retained on the low side cannot
   be below the bound, so it cannot change the answer. */
size_t lf_index_count(const LFIndex *idx, double lo, double hi) {
    if (!(lo<hi) || !idx->n) return 0;
    const double *z=idx->values;
    size_t a=0,b=0;
    for (size_t n=idx->n;n>1;n-=n/2) {
        size_t half=n/2;
        if (z[a+half-1]<lo) a+=half;
        if (z[b+half-1]<hi) b+=half;
    }
    return (b+(z[b]<hi))-(a+(z[a]<lo));
}
int lf_index_close(LFIndex *idx) {
    if (!idx) { errno=EINVAL; return -1; }
    if (idx->values && munmap((void *)idx->values,idx->n*sizeof(double))) return -1;
    *idx=(LFIndex){0};
    return 0;
}
