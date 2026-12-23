#ifndef FORGE_LF_H
#define FORGE_LF_H
#include <stddef.h>
#include <stdint.h>

/* A view borrows one immutable, verified mapping. All indices are zero-based.
   Keep the mapping alive for the duration of every worker reading any column. */
typedef struct {
    uint64_t label, lhash, conductor, origin, root;
    uint32_t page, row;
} LFRow;
typedef struct {
    const void *base;
    size_t bytes, n, pages;
    char image_sha256[65];
    const LFRow *row;
    const char *pool;
    const uint8_t (*source)[32];
    const int32_t *degree, *weight, *order, *accuracy;
    const uint8_t *rational, *primitive, *self_dual;
    const double *z1, *zeros;
    const uint64_t *zoff, *coff;
    const int64_t *coeff;
} LF;

int lf_open(LF *v, const char *path);
void lf_close(LF *v);
size_t lf_count(const LF *v, double lo, double hi);
static inline const char *lf_label(const LF *v, size_t i) {
    return v->pool + v->row[i].label;
}
#endif
