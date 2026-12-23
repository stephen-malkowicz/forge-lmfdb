#ifndef FORGE_WIDE_H
#define FORGE_WIDE_H
#include "../reuse/prefix.h"
/* Exact ordered-pair histogram for the prefix_counts column format.
   Same arguments and bounds. Above 64 bits and in reference mode the
   original prefix_counts handles the request. For the direct engine
   sort_ns measures top-level partition setup/scatter, group_ns the
   remaining counting and teardown. Scratch excludes stack frames. */
int wide_counts(const void *data,size_t bytes,unsigned bits,uint64_t *counts,
                int flags,PStats *stats);
/* Reuse anonymous scratch for batches. Initialize to {0}, never copy or
   share with concurrent users. Drop before ownership ends. */
typedef struct { void *base;size_t capacity; } WideScratch;
int wide_batch(const void *data,size_t bytes,unsigned bits,uint64_t *counts,
               int flags,PStats *stats,WideScratch *scratch);
int wide_drop(WideScratch *scratch);
#endif
