#ifndef KIT_LIBC64
#define KIT_LIBC64
#include <stddef.h>
void ps1_srand(unsigned s); int ps1_rand(void);
void InitHeap2(void *p, long n), *malloc2(size_t n), free2(void *p), *realloc2(void *p, size_t n), *calloc2(size_t a, size_t b); void InitHeap3(void *p, long n), *malloc3(size_t n), free3(void *p), *realloc3(void *p, size_t n), *calloc3(size_t a, size_t b);
int printf2(const char *f, ...); long sprintf2(char *s, const char *f, ...);
#endif
