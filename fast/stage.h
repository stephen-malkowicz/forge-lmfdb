#ifndef FORGE_STAGE_H
#define FORGE_STAGE_H
#include <stddef.h>
#include <stdint.h>
/* Wire 0 is zero and wire 1 is one. Gate i creates i+2. The output list
   concatenates both endpoints. A cut is the number of executed gates.
   Distinct wires are counted even if their integer values coincide. */
typedef struct {uint32_t a,b,op;} Gate;
enum {PLUS=0,TIMES=1};
typedef struct {
    uint32_t cut[2], live[2], peak;
} Width;
/* Syntax and width only. Return 0 or -1 with errno. Arrays are borrowed. */
int forge_width(const Gate *,size_t,const uint32_t *,size_t,Width *);
#endif
