#ifndef FORGE_OPTIMUM_BATCH_H
#define FORGE_OPTIMUM_BATCH_H
#include "gates.h"
/* One zero-initialized owner. No copies or concurrent access. The plan
   retains no pointers to its FGView input after fg_batch_prepare returns.
   A zero return means success. On failure return -1 and set errno. */
typedef struct {
    size_t gates, outputs, steps, slots, runs, digits, max_digits;
    size_t tape_bytes, workspace_bytes;
    size_t vector_blocks, scalar_moduli; /* Last successful execution. */
    void *_plan, *_scratch;
    size_t _mapbytes;
} FGBatch;
enum { FG_AUTO=0, FG_SCALAR=1 };
int fg_batch_prepare(FGBatch *b, FGView v);
/* Additionally fuse bounded private runs with arbitrary 32-bit constants. */
int fg_batch_prepare_mixed(FGBatch *b,FGView v);
/* Comparison mode keeps all reachable additions and multiplications.
   This isolates batching and slot reuse from literal-run compilation. */
int fg_batch_prepare_plain(FGBatch *b, FGView v);
/* moduli[0..k) must all be >=2, including duplicates or composites.
   out[j*k+i] receives pointer j at modulus i. out_count is uint32_t
   elements. Inputs, output and plan storage must all be disjoint. */
int fg_batch_run(FGBatch *b, const uint32_t *moduli, size_t k,
                 uint32_t *out, size_t out_count, int mode);
void fg_batch_drop(FGBatch *b);
int fg_batch_ifma(void);
#endif
