#ifndef FORGE_GATES_H
#define FORGE_GATES_H
#include "stage.h"

/* Both arrays are borrowed for a call. A wire numbered i+2 names gate i.
   out holds left pointers followed by right pointers. Repeats are allowed.
   At least one list must be nonempty. */
typedef struct {
    const Gate *g;
    size_t n;
    const uint32_t *out;
    size_t left, right;
} FGView;

typedef struct {
    Width thirds;                 /* Same wire semantics as forge_width. */
    uint32_t left, right, shared; /* Each side includes shared ancestors. */
    uint32_t dead, plus, times;    /* Operation counts include dead gates. */
    uint32_t depth;                /* Max multiplication depth of any output. */
    uint32_t early_thirds[2];      /* Distinct already computed final wires. */
    uint32_t have_best;
    uint32_t cut[2], live[2], early[2]; /* Best under stage cap, ignores width limit. */
    uint64_t feasible;             /* Number of pairs meeting both limits. */
    uint32_t lo[2], hi[2];         /* Marginal extrema when feasible > 0. */
} FGProfile;

/* All cuts use counts of completed gates. Zero-length stages permitted.
   Optimize max(width1,width2), then sum, then lexicographic cuts.
   The marginal extrema need not combine into a feasible pair. */
int fg_profile(FGView v, uint32_t cap, uint32_t live_limit, FGProfile *r);

/* Initialize to {0}. Unique owner, never copy. The read-only view is valid
   until fg_drop. All input gates count in the following conservation law.
   v.n == identities + merged + pruned + view.n */
typedef struct {
    FGView view;
    uint32_t identities, merged, pruned;
    uint32_t cut[2];              /* Transported cuts for local mode only. */
    uint64_t probes;
    void *_map;
    size_t _bytes;
} FGPlan;
int fg_optimize(FGView v, FGPlan *p);
int fg_optimize_local(FGView v, uint32_t first, uint32_t second, FGPlan *p);
void fg_drop(FGPlan *p);
#endif
