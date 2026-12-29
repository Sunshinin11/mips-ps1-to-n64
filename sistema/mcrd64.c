/* mcrd64: a libmcrd do PS1 por cima do Controller Pak. Cada pedido termina na hora; o resultado sai em MemCardSync e no aviso, como o jogo espera */
#include <libdragon.h>
#include <string.h>
#include "cartao64.h"
#include "libmcrd.h"
#define BLOCO 8192
static MemCB s_cb; static long s_cmd, s_res; static bool s_tem, s_novo[2] = { true, true };
static struct { char nome[24]; uint8_t *d; int porta, tam; bool usa, mudou; } A;
static int P(long c) { return c >> 4 & 1; }
static long erro(int r) { return r >= 0 ? McErrNone : r == CARTAO_SEM ? McErrCardNotExist : r == CARTAO_SEM_FORMATO ? McErrNotFormat : r == CARTAO_CHEIO ? McErrBlockFull : r == CARTAO_NAO_HA ? McErrFileNotExist : McErrCardInvalid; }
static long fim(long c, long r) { s_cmd = c; s_res = r; s_tem = true; if (s_cb) s_cb(c, r); return 1; }
void MemCardInit(long v) { s_tem = false; s_novo[0] = s_novo[1] = true; }
void MemCardEnd(void) { MemCardClose(); s_cb = NULL; }
void MemCardStart(void) {}
void MemCardStop(void) {}
MemCB MemCardCallback(MemCB f) { MemCB a = s_cb; s_cb = f; return a; }
/* -1 = nada pedido; 1 = acabou */
long MemCardSync(long m, long *c, long *r) { if (!s_tem) return -1; if (c) *c = s_cmd; if (r) *r = s_res; s_tem = false; return 1; }
/* o PS1 avisa "cartao novo" uma vez depois de cada troca; MemCardAccept confere o formato e aceita */
long MemCardExist(long c) { int p = P(c), r = cartao_estado(p); if (r == CARTAO_SEM) s_novo[p] = true; return fim(McFuncExist, r == CARTAO_SEM ? McErrCardNotExist : r == CARTAO_DEFEITO ? McErrCardInvalid : s_novo[p] ? McErrNewCard : McErrNone); }
long MemCardAccept(long c) { int p = P(c), r = cartao_estado(p); if (r != CARTAO_SEM) s_novo[p] = false; else s_novo[p] = true; return fim(McFuncAccept, erro(r)); }
static uint8_t *inteiro(int p, const char *n, int *t) { uint8_t *b = malloc(15 * BLOCO), *q; if (!b) { *t = CARTAO_DEFEITO; return NULL; } *t = cartao_le(p, n, b, 15 * BLOCO); if (*t < 0) { free(b); return NULL; } q = realloc(b, *t); return q ? q : b; }
static long parte(uint8_t *a, int t, void *d, long o, long n, bool grava) { if (o < 0 || n < 0 || o > t) return McErrFileNotExist; if (n > t - o) n = t - o; if (grava) memcpy(a + o, d, n); else memcpy(d, a + o, n); return McErrNone; }
long MemCardReadFile(long c, char *f, unsigned long *d, long o, long n) { int t; uint8_t *a = inteiro(P(c), f, &t); long r = a ? parte(a, t, d, o, n, false) : erro(t); free(a); return fim(McFuncReadFile, r); }
long MemCardWriteFile(long c, char *f, unsigned long *d, long o, long n) { int t; uint8_t *a = inteiro(P(c), f, &t); long r = a ? parte(a, t, d, o, n, true) : erro(t); if (a && !r) r = erro(cartao_grava(P(c), f, a, t)); free(a); return fim(McFuncWriteFile, r); }
long MemCardCreateFile(long c, char *f, long b) {
    CartaoSave l[32]; int n = cartao_lista(P(c), l, 32); if (n < 0) return erro(n);
    for (int i = 0; i < n; i++) if (!strncmp(l[i].nome, f, sizeof l[i].nome)) return McErrAlreadyExist;
    if (b < 1 || b > 15) return McErrBlockFull;
    uint8_t *z = calloc(b, BLOCO); if (!z) return McErrCardInvalid; int r = cartao_grava(P(c), f, z, b * BLOCO); free(z); return erro(r);
}
long MemCardDeleteFile(long c, char *f) { return erro(cartao_apaga(P(c), f)); }
long MemCardFormat(long c) { int r = cartao_formata(P(c)); if (r >= 0) s_novo[P(c)] = false; return erro(r); }
long MemCardUnformat(long c) { debugf("mcrd64: MemCardUnformat nao faz nada: o Controller Pak guarda saves de outros jogos\n"); return McErrNone; }
void MemCardClose(void) { if (!A.usa) return; if (A.mudou) { int r = cartao_grava(A.porta, A.nome, A.d, A.tam); if (r) debugf("mcrd64: a gravacao falhou (%d)\n", r); } free(A.d); A.usa = false; }
long MemCardOpen(long c, char *n, long m) { MemCardClose(); int t; uint8_t *a = inteiro(P(c), n, &t); if (!a) return erro(t); A.d = a; A.tam = t; A.porta = P(c); A.usa = true; A.mudou = false; snprintf(A.nome, sizeof A.nome, "%s", n); return McErrNone; }
long MemCardReadData(unsigned long *d, long o, long n) { if (!A.usa) return 0; return fim(McFuncReadData, parte(A.d, A.tam, d, o, n, false)); }
/* grava ja, como no PS1: quem desliga antes do MemCardClose nao perde o save */
long MemCardWriteData(unsigned long *d, long o, long n) { if (!A.usa) return 0; long r = parte(A.d, A.tam, d, o, n, true); if (!r) r = erro(cartao_grava(A.porta, A.nome, A.d, A.tam)); return fim(McFuncWriteData, r); }
static bool combina(const char *p, const char *s) { for (; *p; p++, s++) { if (*p == '*') return true; if (!*s || (*p != '?' && *p != *s)) return false; } return !*s; }
long MemCardGetDirentry(long c, char *nome, struct DIRENTRY *d, long *n, long o, long max) {
    CartaoSave l[32]; int q = cartao_lista(P(c), l, 32), k = 0; if (n) *n = 0; if (q < 0) return erro(q);
    for (int i = 0; i < q && k < max; i++) if (combina(nome, l[i].nome) && o-- <= 0) { memset(&d[k], 0, sizeof d[k]); memcpy(d[k].name, l[i].nome, 20); d[k].attr = 0x50; d[k++].size = l[i].bytes; }
    if (n) *n = k; return McErrNone;
}
