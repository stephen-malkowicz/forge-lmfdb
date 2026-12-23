#ifndef FORGE_PREFIX_H
#define FORGE_PREFIX_H
#include <stdint.h>
#include <stddef.h>
/* Column of zero-padded unsigned big-endian integers. One row per
   served label, at most 2^24 rows and 256 MiB. The caller authenticates the labels and their seeds.
   counts[0..bits] must be allocated and disjoint from the column.
   flags: 0 auto, 1 require sorted, 2 use comparison sort as control. */
typedef struct {
    uint64_t scan_ns,sort_ns,group_ns,scratch_bytes;
    uint32_t distinct;
    int sorted;
} PStats;
int prefix_counts(const void *data,size_t bytes,unsigned bits,uint64_t *counts,
                  int flags,PStats *stats);
#endif
