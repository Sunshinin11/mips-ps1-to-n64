/* libc64: o que a libc do PS1 tinha de proprio: o sorteio dela (jogos dependem da sequencia) e os montes de memoria malloc2 e malloc3 numa area dada pelo jogo */
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "libc64.h"
static uint32_t s_r = 1; void ps1_srand(unsigned s) { s_r = s; } int ps1_rand(void) { s_r = s_r * 0x41C64E6D + 0x3039; return s_r >> 16 & 0x7FFF; }
typedef struct Bl { uint32_t tam, livre; struct Bl *prox; uint32_t nada; } Bl; static Bl *s_m[2];
static void abre(int k, void *p, long n) { uintptr_t a = ((uintptr_t)p + 7) & ~(uintptr_t)7; n -= a - (uintptr_t)p; s_m[k] = (Bl *)a; if (n < (long)sizeof(Bl) + 8) { s_m[k] = NULL; return; } *s_m[k] = (Bl){ (n & ~7) - sizeof(Bl), 1, NULL }; }
static void *pega(int k, size_t n) {
    n = (n + 7) & ~(size_t)7; if (!n) n = 8;
    for (Bl *b = s_m[k]; b; b = b->prox) if (b->livre && b->tam >= n) { if (b->tam >= n + sizeof(Bl) + 8) { Bl *q = (Bl *)((char *)(b + 1) + n); *q = (Bl){ b->tam - n - sizeof(Bl), 1, b->prox }; b->tam = n; b->prox = q; } b->livre = 0; return b + 1; }
    return NULL;
}
static void solta(int k, void *p) { if (!p) return; ((Bl *)p)[-1].livre = 1; for (Bl *b = s_m[k]; b; b = b->prox) while (b->livre && b->prox && b->prox->livre) b->tam += b->prox->tam + sizeof(Bl), b->prox = b->prox->prox; }
static void *muda(int k, void *p, size_t n) { if (!p) return pega(k, n); if (!n) { solta(k, p); return NULL; } size_t t = ((Bl *)p)[-1].tam; if (t >= n) return p; void *q = pega(k, n); if (q) { memcpy(q, p, t); solta(k, p); } return q; }
#define MONTE(N, k) void InitHeap##N(void *p, long n) { abre(k, p, n); } void *malloc##N(size_t n) { return pega(k, n); } void free##N(void *p) { solta(k, p); } void *realloc##N(void *p, size_t n) { return muda(k, p, n); } \
    void *calloc##N(size_t a, size_t b) { void *p = b && a > SIZE_MAX / b ? NULL : pega(k, a * b); if (p) memset(p, 0, a * b); return p; }
MONTE(2, 0) MONTE(3, 1)
int printf2(const char *f, ...) { va_list v; va_start(v, f); int n = vprintf(f, v); va_end(v); return n; }
long sprintf2(char *s, const char *f, ...) { va_list v; va_start(v, f); int n = vsprintf(s, f, v); va_end(v); return n; }
