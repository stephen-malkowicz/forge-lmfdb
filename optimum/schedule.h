/* Exact cap for three complete digit dictionaries and a fixed final kernel.
   life[t] = number of mandatory body labels after t body operations.
   Starts at zero and increments by zero or one. */
#ifndef FORGE_SCHEDULE_H
#define FORGE_SCHEDULE_H
#include <stdint.h>
typedef struct { uint32_t a,b,h,total,carry[2]; } Schedule;
int schedule3(uint32_t body,const uint32_t *life,uint32_t entries,
              uint32_t kernel,uint32_t width, Schedule *out);
#endif
