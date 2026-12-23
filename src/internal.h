#pragma once
#include "lf.h"
#include <openssl/sha.h>
#define LF_MAGIC "FLFMAP01"
#define LF_CAP ((size_t)1<<30)
#define LF_PAGE ((size_t)32<<20)
typedef struct {
    char magic[8];
    uint64_t rows, pages, nz, nc, chars, reserved[2];
} Header;
_Static_assert(sizeof(Header)==64 && sizeof(LFRow)==48 && sizeof(size_t)==8 &&
               sizeof(double)==8, "requires a 64-bit host with binary64 doubles");
#if __BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__
#error "forge-lmfdb format 1 requires little endian"
#endif
size_t lf_layout(LF *v, const Header *h, const uint8_t *data, size_t len);
void lf_hex(char dst[65], const uint8_t hash[32]);
int lf_publish(const char *path, const void *map, size_t bytes);
int pack(const char *path, int count, char **files);
int probe(const LF *, int argc, char **argv);
