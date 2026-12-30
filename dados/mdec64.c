/* mdec64: abre as imagens comprimidas do PS1 (BS versoes 1, 2 e 3) no processador do N64, com os nomes da libpress. Escrito a partir da descricao publica do formato.
 * A imagem sai como o PS1 a poria na memoria (little-endian, tiras de 16 pontos de largura): vai direto para o LoadImage do modulo desenho. */
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include "libpress.h"
/* codigos: (corrida, valor) em grupos de mesmo comprimento; o que decide o grupo e quantos zeros vem antes */
static const uint8_t T8[8][2] = { { 13, 1 }, { 0, 6 }, { 12, 1 }, { 11, 1 }, { 3, 2 }, { 1, 3 }, { 0, 5 }, { 10, 1 } }, T10[8][2] = { { 16, 1 }, { 5, 2 }, { 0, 7 }, { 2, 3 }, { 1, 4 }, { 15, 1 }, { 14, 1 }, { 4, 2 } },
    T12[16][2] = { { 0, 11 }, { 8, 2 }, { 4, 3 }, { 0, 10 }, { 2, 4 }, { 7, 2 }, { 21, 1 }, { 20, 1 }, { 0, 9 }, { 19, 1 }, { 18, 1 }, { 1, 5 }, { 3, 3 }, { 0, 8 }, { 6, 2 }, { 17, 1 } },
    T13[16][2] = { { 10, 2 }, { 9, 2 }, { 5, 3 }, { 3, 4 }, { 2, 5 }, { 1, 7 }, { 1, 6 }, { 0, 15 }, { 0, 14 }, { 0, 13 }, { 0, 12 }, { 26, 1 }, { 25, 1 }, { 24, 1 }, { 23, 1 }, { 22, 1 } },
    T16[16][2] = { { 1, 18 }, { 1, 17 }, { 1, 16 }, { 1, 15 }, { 6, 3 }, { 16, 2 }, { 15, 2 }, { 14, 2 }, { 13, 2 }, { 12, 2 }, { 11, 2 }, { 31, 1 }, { 30, 1 }, { 29, 1 }, { 28, 1 }, { 27, 1 } };
static const uint8_t T7[8][2] = { { 2, 2 }, { 9, 1 }, { 0, 4 }, { 8, 1 }, { 7, 1 }, { 6, 1 }, { 1, 2 }, { 5, 1 } };       /* 0000 1xx tem 7 bits; 0001 xx tem 6 */
static const uint8_t ZZ[64] = { 0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28, 35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63 };
static const uint8_t QT[64] = { 2, 16, 19, 22, 26, 27, 29, 34, 16, 16, 22, 24, 27, 29, 34, 37, 19, 22, 26, 27, 29, 34, 34, 38, 22, 22, 26, 27, 29, 34, 37, 40, 22, 26, 27, 29, 32, 35, 40, 48, 26, 27, 29, 32, 35, 40, 48, 58, 26, 27, 29, 34, 38, 46, 56, 69, 27, 29, 35, 38, 46, 56, 69, 83 };
typedef struct { const uint8_t *p; uint32_t v; int n; uintptr_t inv; } Bits;                 /* os bits vem em palavras de 16, a de cima primeiro */
/* inv = 2: a lista esta na memoria de um jogo traduzido, com as meias palavras trocadas dentro de cada palavra; cada uma ja tem o valor certo */
#define MEIA(p, inv) ((inv) ? *(const uint16_t *)((uintptr_t)(p) ^ 2) : (uint32_t)((p)[0] | (p)[1] << 8))
#define DENTRO static inline __attribute__((always_inline))
DENTRO uint32_t olha(Bits *b) { if (b->n <= 16) { b->v |= MEIA(b->p, b->inv) << (16 - b->n); b->p += 2; b->n += 16; if (b->n <= 16) { b->v |= MEIA(b->p, b->inv) << (16 - b->n); b->p += 2; b->n += 16; } } return b->v; }
DENTRO void anda(Bits *b, int k) { b->v <<= k; b->n -= k; }
DENTRO uint32_t pega(Bits *b, int k) { uint32_t v = olha(b) >> (32 - k); anda(b, k); return v; }
static uint8_t s_z8[256]; static void monta_z8(void) { if (!s_z8[0]) for (int i = 0; i < 256; i++) { int z = 0; while (z < 8 && !(i >> (7 - z) & 1)) z++; s_z8[i] = z; } }
DENTRO int zeros(uint32_t v) { int z = s_z8[v >> 24]; return z < 8 ? z : 8 + s_z8[v >> 16 & 255]; }      /* 16 ja nao e codigo valido */
/* versao 3: diferenca para o bloco anterior da mesma cor. O comprimento dela vem antes, em codigo de tamanho variavel */
DENTRO int dc3(Bits *b, int cor, int *ant) {
    uint32_t v = olha(b); int um = 0, t, k; while (um < 8 && v >> (31 - um) & 1) um++;
    if (cor) { if (um < 2) t = um ? 2 : v >> 30 & 1, k = 2; else t = um + 1, k = um + 1; if (t > 8) return -1; }
    else if (um == 0) t = (v >> 30 & 1) + 1, k = 2;
    else if (um == 1) t = v >> 29 & 1 ? 3 : 0, k = 3;
    else { t = um + 2; k = um + 1; if (t > 8) return -1; }
    anda(b, k); if (t) { int d = pega(b, t); if (!(d >> (t - 1))) d -= (1 << t) - 1; *ant += d * 4; } return *ant & 0x3FF;
}
int DecDCTBufSize(const void *bs) { const uint8_t *b = bs; return b[0] | b[1] << 8; }
int DecDCTvlcSize(int n) { return 0; }
int DecDCTvlcSize2(int n) { return 0; }
void DecDCTvlcBuild(void *t) {}
/* BS -> lista de (corrida, valor) de 16 bits, com 0xFE00 no fim de cada bloco. 0 = certo, -1 = arquivo estragado */
DENTRO int vlc(const void *bs, void *buf, uintptr_t inv) {
    const uint8_t *h = bs; uint16_t *o = buf; monta_z8(); int pal = MEIA(h, inv), q = MEIA(h + 4, inv) & 63, ver = MEIA(h + 6, inv), ant[3] = { 0 }; Bits b = { h + 8, 0, 0, inv };
    #define SAI_(p) (*(uint16_t *)((uintptr_t)(p) ^ inv))
    if (MEIA(h + 2, inv) != 0x3800 || ver < 1 || ver > 3) { o[0] = o[1] = 0; return -1; }
    SAI_(o) = inv ? pal : 0x3800; SAI_(o + 1) = inv ? 0x3800 : pal;      /* o jogo le o cabecalho como uma palavra */ uint16_t *d = o + 2, *fim = d + pal * 2;
    for (int bl = 0; d < fim; bl = bl == 5 ? 0 : bl + 1) {
        int dc; if (ver < 3) { if (olha(&b) >> 22 == 0x1FF) break; dc = pega(&b, 10); } else { if (olha(&b) >> 22 == 0x3FF) break; dc = dc3(&b, bl < 2, &ant[bl < 2 ? bl : 2]); if (dc < 0) return -1; }
        { SAI_(d) = q << 10 | dc; d++; }
        for (;;) {
            if (d >= fim) return SAI_(fim - 1) == 0xFE00 ? 0 : -1;
            uint32_t v = olha(&b); int z = zeros(v), r, l, k;
            if (z == 0) { if (!(v >> 30 & 1)) { anda(&b, 2); { SAI_(d) = 0xFE00; d++; } break; } r = 0; l = 1; k = 2; }
            else if (z == 1) { if (v >> 29 & 1) r = l = 1, k = 3; else { k = 4; r = v >> 28 & 1 ? 2 : 0; l = r ? 1 : 2; } }
            else if (z == 2) { int x = v >> 27 & 3; if (x) k = 5, r = x == 1 ? 0 : x == 2 ? 4 : 3, l = x == 1 ? 3 : 1; else x = v >> 24 & 7, r = T8[x][0], l = T8[x][1], k = 8; }
            else if (z == 3) { int x = v >> 26 & 3; r = T7[4 + x][0]; l = T7[4 + x][1]; k = 6; }
            else if (z == 4) { int x = v >> 25 & 3; r = T7[x][0]; l = T7[x][1]; k = 7; }
            else if (z == 5) { anda(&b, 6); { SAI_(d) = pega(&b, 16); d++; } continue; }
            else if (z == 6) { int x = v >> 22 & 7; r = T10[x][0]; l = T10[x][1]; k = 10; }
            else if (z == 7) { int x = v >> 20 & 15; r = T12[x][0]; l = T12[x][1]; k = 12; }
            else if (z == 8) { int x = v >> 19 & 15; r = T13[x][0]; l = T13[x][1]; k = 13; }
            else if (z == 9) r = 0, l = 31 - (v >> 18 & 15), k = 14;
            else if (z == 10) { int x = v >> 17 & 15; if (x < 9) r = 0, l = 40 - x; else r = 1, l = 23 - x; k = 15; }
            else if (z == 11) { int x = v >> 16 & 15; r = T16[x][0]; l = T16[x][1]; k = 16; }
            else return -1;
            int s = v >> (31 - k) & 1; anda(&b, k + 1); { SAI_(d) = r << 10 | ((s ? -l : l) & 0x3FF); d++; }
        }
    }
    while (d < fim) { SAI_(d) = 0xFE00; d++; }
    return 0;
}
int DecDCTvlc(const void *bs, void *buf) { return vlc(bs, buf, 0); }
int mdec64_vlc_ps1(const void *bs, void *buf) { return vlc(bs, buf, 2); }      /* para a ponte: entrada e saida na memoria do jogo, na ordem dela, em multiplos de 4 */
int DecDCTvlc2(const void *bs, void *buf, void *t) { return DecDCTvlc(bs, buf); }

/* ---------------------------------------------------------------- imagem */
static const uint16_t *s_p, *s_pf; static int s_modo, s_tn, s_tp; static uint8_t s_t[768] __attribute__((aligned(8))); static void (*s_ci)(void), (*s_co)(void); static int s_dentro, s_falta;
void DecDCTReset(int m) { s_p = s_pf = NULL; s_tn = s_tp = 0; if (!m) s_ci = s_co = NULL; }
/* transformada inversa em inteiros (Q12), linhas e depois colunas. cheio: ha algo alem do primeiro coeficiente */
static void idct1(const int32_t *i, int32_t *o, int pi, int po, int arr, int sh) {
    enum { C1 = 4017, C2 = 3784, C3 = 3406, C4 = 2896, C5 = 2276, C6 = 1567, C7 = 799 };
    int a = i[0], b = i[pi], c = i[2 * pi], d = i[3 * pi], e = i[4 * pi], f = i[5 * pi], g = i[6 * pi], h = i[7 * pi];
    if (!(b | c | d | e | f | g | h)) { int v = (a * C4 + arr) >> sh; for (int k = 0; k < 8; k++) o[k * po] = v; return; }
    int s = (a + e) * C4 + arr, t = (a - e) * C4 + arr, u = c * C2 + g * C6, w = c * C6 - g * C2, p0 = s + u, p3 = s - u, p1 = t + w, p2 = t - w;
    int q0 = b * C1 + d * C3 + f * C5 + h * C7, q1 = b * C3 - d * C7 - f * C1 - h * C5, q2 = b * C5 - d * C1 + f * C7 + h * C3, q3 = b * C7 - d * C5 + f * C3 - h * C1;
    o[0] = (p0 + q0) >> sh; o[7 * po] = (p0 - q0) >> sh; o[po] = (p1 + q1) >> sh; o[6 * po] = (p1 - q1) >> sh; o[2 * po] = (p2 + q2) >> sh; o[5 * po] = (p2 - q2) >> sh; o[3 * po] = (p3 + q3) >> sh; o[4 * po] = (p3 - q3) >> sh;
}
static uintptr_t s_inv;                  /* 2: a lista esta na memoria de um jogo traduzido, com as meias palavras trocadas dentro de cada palavra */
#define LE_(p) (*(const uint16_t *)((uintptr_t)(p) ^ s_inv))
static void bloco(int32_t *o) {
    int32_t c[64] = { 0 }, t[64]; while (s_p < s_pf && LE_(s_p) == 0xFE00) s_p++;
    if (s_p >= s_pf) { memset(o, 0, 256); return; }
    int w = LE_(s_p), q = w >> 10, k = (s_p++, 0), so = 1; c[0] = (((w & 0x3FF) ^ 0x200) - 0x200) * QT[0] * 4;       /* 2 bits de fracao */
    while (s_p < s_pf) { w = LE_(s_p); s_p++; if (w == 0xFE00) break; k += (w >> 10) + 1; if (k > 63) break; int z = ZZ[k], v = (((w & 0x3FF) ^ 0x200) - 0x200) * QT[z] * q; v >>= 1; c[z] = v > 8191 ? 8191 : v < -8192 ? -8192 : v; so = 0; }
    if (so) { int v = (c[0] + 16) >> 5; for (int i = 0; i < 64; i++) o[i] = v; return; }
    for (int i = 0; i < 8; i++) idct1(c + i * 8, t + i * 8, 1, 1, 1 << 11, 12);
    for (int i = 0; i < 8; i++) idct1(t + i, o + i, 8, 8, 1 << 15, 16);
}
static inline int c8(int v) { v += 128; return v < 0 ? 0 : v > 255 ? 255 : v; }
static void macro(void) {
    int32_t cr[64], cb[64], y[4][64]; bloco(cr); bloco(cb); for (int i = 0; i < 4; i++) bloco(y[i]);
    uint8_t *o = s_t; int bpp = s_modo & 1, stp = s_modo & 2 ? 0x80 : 0;
    for (int j = 0; j < 16; j++) for (int i = 0; i < 16; i++) {
        int k = (j >> 1) * 8 + (i >> 1), Y = y[(j >> 3) * 2 + (i >> 3)][(j & 7) * 8 + (i & 7)], R = cr[k], B = cb[k];
        int r = c8(Y + ((R * 5743 + 2048) >> 12)), g = c8(Y - ((B * 1408 + R * 2925 + 2048) >> 12)), b = c8(Y + ((B * 7258 + 2048) >> 12));
        if (bpp) *o++ = r, *o++ = g, *o++ = b; else { r = r > 251 ? 31 : (r + 4) >> 3; g = g > 251 ? 31 : (g + 4) >> 3; b = b > 251 ? 31 : (b + 4) >> 3; int c = r | g << 5 | b << 10; *o++ = c; *o++ = c >> 8 | stp; }
    }
    s_tn = bpp ? 768 : 512; s_tp = 0;
}
/* ------ a tira inteira no RSP (rsp_mdec64.S): 16 pontos de largura, 15 bits. O de 24 bits continua na CPU */
#ifdef N64
#include <libdragon.h>
#include <malloc.h>
DEFINE_RSP_UCODE(rsp_mdec64);
static uint32_t s_rid, s_onde[4] __attribute__((aligned(16))); static bool s_nova; bool mdec64_sem_rsp;
static bool tira_rsp(void *d, int n) {      /* a saida fica em bswap32 da ordem do PS1, que e a ordem do jogo na ponte */
    if (mdec64_sem_rsp || s_modo & 1 || n < 512 || n & 511 || (uintptr_t)d & 3 || s_tp != s_tn || !s_p) return false;
    static uint8_t *mesa; static int nmesa; void *fim = NULL;                       /* o RSP so grava em multiplos de 8: destino torto passa por uma mesa */
    if ((uintptr_t)d & 7) { if (nmesa < n) { free(mesa); mesa = memalign(16, n); nmesa = mesa ? n : 0; if (!mesa) return false; } fim = d; d = mesa; }
    if (!s_rid) { rspq_init(); s_rid = rspq_overlay_register(&rsp_mdec64); }
    if (s_nova) { s_nova = false; if (s_pf > s_p) data_cache_hit_writeback(s_p, (const uint8_t *)s_pf - (const uint8_t *)s_p + 2); }
    data_cache_hit_writeback_invalidate(d, n); data_cache_hit_writeback_invalidate(s_onde, 16);
    rspq_write(s_rid, 0, s_inv | (s_modo & 2 ? 0x8000 : 0), PhysicalAddr(s_p), PhysicalAddr(s_pf), PhysicalAddr(d), n / 512, PhysicalAddr(s_onde), 0);
    rspq_syncpoint_t t = rspq_syncpoint_new(); rspq_flush(); rspq_syncpoint_wait(t);
    s_p = (const uint16_t *)((uintptr_t)s_p + (*(volatile uint32_t *)UncachedAddr(s_onde) - PhysicalAddr(s_p)));
    if (fim) { const uint64_t *o = d; uint32_t *q = fim; for (int i = 0; i < n; i += 32, o += 4, q += 8) { uint64_t a = o[0], b = o[1], c = o[2], e = o[3]; q[0] = a >> 32; q[1] = a; q[2] = b >> 32; q[3] = b; q[4] = c >> 32; q[5] = c; q[6] = e >> 32; q[7] = e; } }
    return true;
}
#define NOVA() (s_nova = true)
#else
static int tira_rsp(void *d, int n) { return 0; }
#define NOVA() (void)0
#endif
static void pronto(void) {     /* o aviso de fim costuma pedir a tira seguinte: sai daqui em laco, sem empilhar uma chamada dentro da outra */
    s_falta++; if (s_dentro) return;
    s_dentro = 1; while (s_falta) { s_falta--; if (s_co) s_co(); } s_dentro = 0;
}
void DecDCTin(const void *buf, int modo) { const uint16_t *b = buf; s_p = b + 2; s_pf = s_p + b[1] * 2; s_modo = modo; s_inv = 0; s_tn = s_tp = 0; NOVA(); if (s_ci) s_ci(); }
void mdec64_lista_ps1(const void *buf, int modo) { const uint16_t *b = buf; s_inv = 2; s_p = b + 2; s_pf = s_p + LE_(b) * 2; s_modo = modo; s_tn = s_tp = 0; NOVA(); if (s_ci) s_ci(); }      /* DecDCTin para a ponte: le direto da memoria do jogo */
static void vira(uint32_t *p, int n) { for (; n > 0; n -= 4, p++) { uint32_t v = *p; v = (v & 0x00FF00FF) << 8 | (v >> 8 & 0x00FF00FF); *p = v << 16 | v >> 16; } }
static void tira(void *img, int n) { uint8_t *d = img; while (n > 0) { if (s_tp == s_tn) macro(); int k = s_tn - s_tp; if (k > n) k = n; memcpy(d, s_t + s_tp, k); d += k; n -= k; s_tp += k; } }
void DecDCTout(void *img, int pal) { if (tira_rsp(img, pal * 4)) vira(img, pal * 4); else tira(img, pal * 4); pronto(); }
/* para a ponte: d na memoria do jogo, na ordem dela (d em multiplo de 4) */
void mdec64_tira_ps1(void *d, int pal) { if (!tira_rsp(d, pal * 4)) { tira(d, pal * 4); vira(d, pal * 4); } pronto(); }
int DecDCTinSync(int m) { return 0; }
int DecDCToutSync(int m) { return 0; }
int DecDCTinCallback(void (*f)(void)) { s_ci = f; return 0; }
int DecDCToutCallback(void (*f)(void)) { s_co = f; return 0; }
DECDCTENV *DecDCTGetEnv(DECDCTENV *e) { memcpy(e->iq_y, QT, 64); memcpy(e->iq_c, QT, 64); memset(e->dct, 0, sizeof e->dct); return e; }
DECDCTENV *DecDCTPutEnv(DECDCTENV *e) { return e; }              /* a tabela de quantizacao e sempre a padrao */

/* o jogo vai escrever em [d, d+n): se ali ainda ha lista por ler (no PS1 o aparelho ja a tinha engolido), o resto dela vai para um canto seguro */
void mdec64_protege(const void *d, int n) {
    static uint16_t *g; const uint8_t *a = (const uint8_t *)((uintptr_t)s_p & ~(uintptr_t)3), *z = (const uint8_t *)s_pf, *o = d; if (!s_p || s_p >= s_pf || o >= z || o + n <= a) return;
    uint16_t *q = malloc(z - a + 4); if (!q) return; memcpy(q, a, (z - a + 3) & ~(size_t)3); s_p = q + (s_p - (const uint16_t *)a); s_pf = q + (z - a) / 2; free(g); g = q; NOVA();
}
