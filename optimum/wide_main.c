/* Use the original mmap reader, exact Q44 comparisons and CSV schema.
   The 'prefix' event keeps its keys. See Wide.md for phase attribution. */
#define _GNU_SOURCE
#include "wide.h"
#define prefix_counts wide_counts
#include "../reuse/prefix_main.c"
