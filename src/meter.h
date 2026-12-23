/* Regular builds compile timing sites away. LF_METER targets the serial CLI. */
#ifndef LF_METER_H
#define LF_METER_H
#ifdef LF_METER
#include <time.h>
#include <stdio.h>
#include <errno.h>
#include <inttypes.h>
#include <unistd.h>
#include <stdlib.h>
static uint64_t lf_clock(void) {
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC,&t)) abort();
    return (uint64_t)t.tv_sec*1000000000+t.tv_nsec;
}
typedef struct LFSlot {
    struct LFSlot *next;
    const char *phase;
    uint64_t start, end, total, n, bytes;
} LFSlot;
static LFSlot *lf_head, **lf_tail=&lf_head;
static void lf_record(LFSlot *p, uint64_t begin, uint64_t size) {
    int saved=errno;
    p->end=lf_clock();
    if (!p->n) {
        p->start=begin;
        *lf_tail=p;
        lf_tail=&p->next;
    }
    p->total+=p->end-begin;
    p->n++;
    p->bytes+=size;
    errno=saved;
}
static void __attribute__((destructor)) lf_flush_meters(void) {
    for (LFSlot *p=lf_head;p;p=p->next)
        fprintf(stderr,"{\"event\":\"phase\",\"pid\":%ld,\"phase\":\"%s\",\"calls\":%" PRIu64
                ",\"ns\":%" PRIu64 ",\"bytes\":%" PRIu64 ",\"first_ns\":%" PRIu64
                ",\"last_ns\":%" PRIu64 "}\n",(long)getpid(),p->phase,p->n,
                p->total,p->bytes,p->start,p->end);
}
#define LF_BEGIN() uint64_t lf_tick=lf_clock()
#define LF_MARK() do { lf_tick=lf_clock(); } while (0)
#define LF_END(name,size) do { static LFSlot slot={.phase=(name)}; \
    lf_record(&slot,lf_tick,(size)); } while (0)
#else
#define LF_BEGIN() ((void)0)
#define LF_MARK() ((void)0)
#define LF_END(name,size) ((void)0)
#endif
#endif
