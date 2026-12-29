/* gte64_ops: a matematica 3D do PS1 em contas do processador do N64. Cada operacao da o mesmo numero que o PS1, bit a bit.
 *
 * Nao ha chip imitado instrucao a instrucao: cada operacao e uma funcao C comum, montada so com as contas que ela usa. O que sobra do PS1 e a area de
 * trabalho (Gte64), porque o jogo guarda ali valores entre uma conta e outra. Codigo novo deve usar gte64_lote.h, que nao passa por ela.
 *
 * O codigo da operacao e constante (GTE64_FUNCAO), entao o compilador descarta tudo que nao serve. com_flag: calcula tambem o registrador de estouro;
 * custa mais e quase nenhum jogo le. */
#ifndef GTE64_OPS_H
#define GTE64_OPS_H
#include "gte64.h"
#define G64 static inline __attribute__((always_inline))
#define G64_D gte64.d
#define G64_C gte64.c
/* elementos das tres matrizes (0 rotacao, 1 luz, 2 cor): nove metades seguidas */
#define G64_M(m, i) ((i) & 1 ? G64_H(G64_C[(m) * 8 + ((i) >> 1)]) : G64_L(G64_C[(m) * 8 + ((i) >> 1)]))
#define G64_VX(n) G64_L(G64_D[(n) * 2])
#define G64_VY(n) G64_H(G64_D[(n) * 2])
#define G64_VZ(n) G64_L(G64_D[(n) * 2 + 1])
#define G64_IR(n) ((int16_t)G64_D[8 + (n)])
G64 int g64_lim(int v, int lo, int hi, uint32_t bit, uint32_t *f, int F) { if (__builtin_expect(v > hi, 0)) { if (F) *f |= bit; return hi; } if (__builtin_expect(v < lo, 0)) { if (F) *f |= bit; return lo; } return v; }
#define G64_B(v, n, lm) g64_lim(v, (lm) ? 0 : -32768, 32767, 1u << (25 - (n)), &f, F)       /* IR1..3 */
#define G64_COR(v, n) g64_lim(v, 0, 255, 1u << (22 - (n)), &f, F)
/* No PS1 a soma tem 44 bits: da a volta, e avisa. Isso so acontece quando a parcela de 32 bits passa de um quarto da faixa dela (G64_LONGE); ai a conta sai
 * por aqui, parcela por parcela. No resto dos casos a soma comum ja da o numero certo. */
#define G64_LONGE(base) __builtin_expect((int32_t)((uint32_t)(base) + 0x40000000u) < 0, 0)
static uint32_t g64_aviso;
static __attribute__((noinline, unused)) int64_t g64_soma44(int n, int base, int p1, int p2, int p3) {
    int64_t v = (int64_t)base * 4096; int p[3] = { p1, p2, p3 }; uint32_t f = 0;
    for (int i = 0; i < 3; i++) { v += p[i]; if (v > 0x7FFFFFFFFFFLL) f |= 1u << (31 - n); else if (v < -0x80000000000LL) f |= 1u << (28 - n); v = (int64_t)((uint64_t)v << 20) >> 20; }
    g64_aviso = f; return v;
}
/* produto de 32 por 17 bits em 64: dizer ao compilador que ja esta em 64 usa uma multiplicacao so, sem juntar as duas metades */
G64 int64_t g64_vezes(int a, int b) { int64_t x = a, y = b;
#if defined(N64)
    __asm__("" : "+r"(x), "+r"(y));
#endif
    return x * y; }
G64 int64_t g64_mac0(int64_t v, uint32_t *f, int F) { if (F && __builtin_expect(v != (int32_t)v, 0)) *f |= v < 0 ? 1u << 15 : 1u << 16; return v; }
G64 void g64_flag(uint32_t f, int F) { if (F) G64_C[31] = f | (f & 0x7F87E000 ? 1u << 31 : 0); }

/* (base << 12 + a*x + b*y + c*z) >> s. Cada produto de 16 bits cabe em 32: a soma em registrador de 64 nao custa nada no VR4300 */
G64 int64_t g64_soma(int n, int base, int p1, int p2, int p3, int s, uint32_t *f, int F) {
    if (F && G64_LONGE(base)) { int64_t v = g64_soma44(n, base, p1, p2, p3); *f |= g64_aviso; return v >> s; }
    if (s) return (int64_t)base + (((int64_t)p1 + p2 + p3) >> 12);                          /* mesma conta, sem deslocar a base */
    return (int64_t)base * 4096 + p1 + p2 + p3;
}
/* H / Z pelo inverso aproximado do PS1 (tabela e um passo de refino), de 0 a 1FFFF */
extern const uint8_t gte64_inv[257];
G64 int g64_div(uint32_t h, uint32_t z, uint32_t *f, int F) {
    if (__builtin_expect(h >= z * 2, 0)) { if (F) *f |= 1u << 17; return 0x1FFFF; }
#if defined(N64)
    union { float f; uint32_t u; } e; e.f = (float)(int)z; int k = 142 - (int)(e.u >> 23);      /* o VR4300 nao tem instrucao de contar zeros; a conversao para float conta */
#else
    int k = __builtin_clz(z) - 16;
#endif
    uint32_t d = z << k, u = gte64_inv[(d - 0x7FC0) >> 7] + 0x101;
    d = (0x2000080 - d * u) >> 8; d = (0x80 + d * u) >> 8;
    uint32_t q = (uint32_t)((g64_vezes((int)(h << k), (int)d) + 0x8000) >> 16); return q > 0x1FFFF ? 0x1FFFF : (int)q;
}
/* a ultima divisao: ladrilhos, personagens e tudo que e plano tem muitos pontos seguidos na mesma profundidade */
#if defined(N64)
static uint32_t g64_hz, g64_q;                      /* H e Z juntos; 0 = nada guardado (Z 0 sempre estoura, e nao passa por aqui) */
G64 int g64_divide(uint32_t h, uint32_t z, uint32_t *f, int F) {
    uint32_t k = h << 16 | z; if (__builtin_expect(k == g64_hz && z, 1)) return (int)g64_q;
    uint32_t t = 0; int q = g64_div(h, z, &t, 1); if (F) *f |= t; if (!t) { g64_hz = k; g64_q = q; } return q;
}
#else
#define g64_divide g64_div
#endif
G64 void g64_ponto(int v, int k, int s, int lm, int fim, uint32_t *pf, int F) {
    uint32_t f = *pf; int x = G64_VX(v), y = G64_VY(v), z = G64_VZ(v);
    int64_t a, b, c;
#if defined(N64)
    if (!(G64_C[1] | G64_C[3] | G64_H(G64_C[0]) | G64_H(G64_C[2]))) {                       /* matriz sem rotacao: seis dos nove produtos sao zero */
        a = g64_soma(1, G64_C[5], G64_M(0, 0) * x, 0, 0, s, &f, F); b = g64_soma(2, G64_C[6], G64_M(0, 4) * y, 0, 0, s, &f, F); c = g64_soma(3, G64_C[7], G64_M(0, 8) * z, 0, 0, s, &f, F);
    } else
#endif
    { a = g64_soma(1, G64_C[5], G64_M(0, 0) * x, G64_M(0, 1) * y, G64_M(0, 2) * z, s, &f, F); b = g64_soma(2, G64_C[6], G64_M(0, 3) * x, G64_M(0, 4) * y, G64_M(0, 5) * z, s, &f, F);
        c = g64_soma(3, G64_C[7], G64_M(0, 6) * x, G64_M(0, 7) * y, G64_M(0, 8) * z, s, &f, F); }
    int i1 = G64_B((int)a, 1, lm), i2 = G64_B((int)b, 2, lm), w = (int)(s ? c : c >> 12);
    if (F && (w > 32767 || w < -32768)) f |= 1u << 22;                                      /* aqui o aviso de IR3 olha sempre o valor reduzido */
    w = g64_lim(w, 0, 65535, 1u << 18, &f, F); G64_D[17 + k] = w; int q = g64_divide((uint16_t)G64_C[26], w, &f, F);
    int sx = g64_lim((int)(g64_mac0((int64_t)(int)G64_C[24] + g64_vezes(i1, q), &f, F) >> 16), -1024, 1023, 1u << 14, &f, F);
    int sy = g64_lim((int)(g64_mac0((int64_t)(int)G64_C[25] + g64_vezes(i2, q), &f, F) >> 16), -1024, 1023, 1u << 13, &f, F);
    G64_D[12 + k] = G64_XY(sx, sy);
    if (fim) {
        G64_D[25] = (int)a; G64_D[26] = (int)b; G64_D[27] = (int)c; G64_D[9] = i1; G64_D[10] = i2; { uint32_t n = 0; G64_D[11] = g64_lim((int)c, lm ? 0 : -32768, 32767, 0, &n, 0); }
        int64_t m = g64_mac0((int64_t)(int)G64_C[28] + g64_vezes((int16_t)G64_C[27], q), &f, F); G64_D[24] = (int)m; G64_D[8] = g64_lim((int)(m >> 12), 0, 4096, 1u << 12, &f, F);
    }
    *pf = f;
}
G64 void g64_fila(void) { G64_D[20] = G64_D[21]; G64_D[21] = G64_D[22]; }
G64 void g64_fim(int a, int b, int c, int lm, int cor, int o, uint32_t f, int F) {
    G64_D[25] = a; G64_D[26] = b; G64_D[27] = c;
    G64_D[9] = G64_B(a, 1, lm); G64_D[10] = G64_B(b, 2, lm); G64_D[11] = G64_B(c, 3, lm);
    if (cor) G64_D[o] = G64_RGB(G64_COR(a >> 4, 1), G64_COR(b >> 4, 2), G64_COR(c >> 4, 3), G64_D[6]);
    g64_flag(f, F);
}
/* aproxima da cor distante: v + (longe - v) * IR0. v ja vem com 12 bits de fracao */
G64 int g64_longe(int n, int v, int s, uint32_t *pf, int F) {
    uint32_t f = *pf; int k = (int)G64_C[20 + n]; int64_t d = (int64_t)k * 4096 - v;
    if (F && G64_LONGE(k)) { d = g64_soma44(n, k, -(v >> 1), -(v - (v >> 1)), 0); f |= g64_aviso; }
    int i = G64_B((int)(d >> s), n, 0); *pf = f; return (int)(((int64_t)(G64_IR(0) * i) + v) >> s);
}
/* luz: normal pela matriz de luz, depois pela de cor com a cor de fundo; tipo 0 = NCS, 1 = NCC (vezes a cor), 2 = NCD (e a cor distante) */
G64 void g64_luz(int v, int o, int s, int lm, int tipo, int fim, uint32_t *pf, int F) {
    uint32_t f = *pf; int i1, i2, i3;
    if (v < 3) {
        int x = G64_VX(v), y = G64_VY(v), z = G64_VZ(v);
        i1 = (int)(((int64_t)(G64_M(1, 0) * x) + G64_M(1, 1) * y + G64_M(1, 2) * z) >> s); i2 = (int)(((int64_t)(G64_M(1, 3) * x) + G64_M(1, 4) * y + G64_M(1, 5) * z) >> s); i3 = (int)(((int64_t)(G64_M(1, 6) * x) + G64_M(1, 7) * y + G64_M(1, 8) * z) >> s);
        i1 = G64_B(i1, 1, lm); i2 = G64_B(i2, 2, lm); i3 = G64_B(i3, 3, lm);
    } else { i1 = G64_IR(1); i2 = G64_IR(2); i3 = G64_IR(3); }                              /* CC e CDP: a luz ja esta em IR */
    int a = (int)g64_soma(1, G64_C[13], G64_M(2, 0) * i1, G64_M(2, 1) * i2, G64_M(2, 2) * i3, s, &f, F), b = (int)g64_soma(2, G64_C[14], G64_M(2, 3) * i1, G64_M(2, 4) * i2, G64_M(2, 5) * i3, s, &f, F),
        c = (int)g64_soma(3, G64_C[15], G64_M(2, 6) * i1, G64_M(2, 7) * i2, G64_M(2, 8) * i3, s, &f, F);
    if (tipo) {
        uint32_t k = G64_D[6]; i1 = G64_B(a, 1, lm); i2 = G64_B(b, 2, lm); i3 = G64_B(c, 3, lm);
        a = (int)G64_R(k) * i1 * 16; b = (int)G64_G(k) * i2 * 16; c = (int)G64_BL(k) * i3 * 16;
        if (tipo == 2) { a = g64_longe(1, a, s, &f, F); b = g64_longe(2, b, s, &f, F); c = g64_longe(3, c, s, &f, F); } else { a >>= s; b >>= s; c >>= s; }
    }
    if (fim) { g64_fim(a, b, c, lm, 1, o, f, F); return; }
    if (F) { (void)G64_B(a, 1, lm); (void)G64_B(b, 2, lm); (void)G64_B(c, 3, lm); }
    G64_D[o] = G64_RGB(G64_COR(a >> 4, 1), G64_COR(b >> 4, 2), G64_COR(c >> 4, 3), G64_D[6]); *pf = f;
}
/* cor k aproximada da cor distante, para a fila de cores */
G64 void g64_dpc(uint32_t k, int s, int lm, uint32_t *pf, int F) {
    uint32_t f = *pf; int a = g64_longe(1, (int)(G64_R(k) << 16), s, &f, F), b = g64_longe(2, (int)(G64_G(k) << 16), s, &f, F), c = g64_longe(3, (int)(G64_BL(k) << 16), s, &f, F);
    g64_fila(); *pf = f; g64_fim(a, b, c, lm, 1, 22, f, F); if (F) { (void)G64_B(a, 1, lm); (void)G64_B(b, 2, lm); (void)G64_B(c, 3, lm); (void)G64_COR(a >> 4, 1); (void)G64_COR(b >> 4, 2); (void)G64_COR(c >> 4, 3); *pf = f; }
}
/* elemento da matriz pedida pela instrucao; a 3 nao existe, e o PS1 le estes campos no lugar */
G64 int g64_mat(int mx, int i) { return mx < 3 ? G64_M(mx, i) : i == 0 ? -(int)G64_R(G64_D[6]) * 16 : i == 1 ? (int)G64_R(G64_D[6]) * 16 : i == 2 ? G64_IR(0) : i < 6 ? G64_M(0, 2) : G64_M(0, 4); }
G64 void g64_mvmva(int mx, int v, int cv, int s, int lm, int F) {
    uint32_t f = 0; int x, y, z, a, b, c;
    if (v < 3) { x = G64_VX(v); y = G64_VY(v); z = G64_VZ(v); } else { x = G64_IR(1); y = G64_IR(2); z = G64_IR(3); }
    int t1 = cv < 3 ? (int)G64_C[cv * 8 + 5] : 0, t2 = cv < 3 ? (int)G64_C[cv * 8 + 6] : 0, t3 = cv < 3 ? (int)G64_C[cv * 8 + 7] : 0;
    if (cv == 2) {                                                                          /* com a cor distante o PS1 perde a primeira parcela, que so conta para os avisos */
        if (F) { (void)G64_B((int)g64_soma(1, t1, g64_mat(mx, 0) * x, 0, 0, s, &f, F), 1, 0); (void)G64_B((int)g64_soma(2, t2, g64_mat(mx, 3) * x, 0, 0, s, &f, F), 2, 0); (void)G64_B((int)g64_soma(3, t3, g64_mat(mx, 6) * x, 0, 0, s, &f, F), 3, 0); }
        a = (int)(((int64_t)(g64_mat(mx, 1) * y) + g64_mat(mx, 2) * z) >> s); b = (int)(((int64_t)(g64_mat(mx, 4) * y) + g64_mat(mx, 5) * z) >> s); c = (int)(((int64_t)(g64_mat(mx, 7) * y) + g64_mat(mx, 8) * z) >> s);
    } else { a = (int)g64_soma(1, t1, g64_mat(mx, 0) * x, g64_mat(mx, 1) * y, g64_mat(mx, 2) * z, s, &f, F); b = (int)g64_soma(2, t2, g64_mat(mx, 3) * x, g64_mat(mx, 4) * y, g64_mat(mx, 5) * z, s, &f, F); c = (int)g64_soma(3, t3, g64_mat(mx, 6) * x, g64_mat(mx, 7) * y, g64_mat(mx, 8) * z, s, &f, F); }
    g64_fim(a, b, c, lm, 0, 0, f, F);
}
G64 void g64_media(int64_t r, int F) { uint32_t f = 0; G64_D[24] = (int)g64_mac0(r, &f, F); int64_t o = r >> 12; G64_D[7] = o < 0 ? 0 : o > 65535 ? 65535 : (int)o; if (F && (o < 0 || o > 65535)) f |= 1u << 18; g64_flag(f, F); }

/* op: a palavra da instrucao (so os 25 bits de baixo contam) */
G64 void g64_exec(uint32_t op, int F) {
    int s = op >> 19 & 1 ? 12 : 0, lm = op >> 10 & 1; uint32_t f = 0;
    switch (op & 63) {
    case 0x01: G64_D[16] = G64_D[17]; G64_D[17] = G64_D[18]; G64_D[18] = G64_D[19]; G64_D[12] = G64_D[13]; G64_D[13] = G64_D[14]; g64_ponto(0, 2, s, lm, 1, &f, F); g64_flag(f, F); break;
    case 0x30: G64_D[16] = G64_D[19]; g64_ponto(0, 0, s, lm, 0, &f, F); g64_ponto(1, 1, s, lm, 0, &f, F); g64_ponto(2, 2, s, lm, 1, &f, F); g64_flag(f, F); break;
    case 0x06: { int x0 = G64_L(G64_D[12]), y0 = G64_H(G64_D[12]), x1 = G64_L(G64_D[13]), y1 = G64_H(G64_D[13]), x2 = G64_L(G64_D[14]), y2 = G64_H(G64_D[14]); int64_t r = (int64_t)(x0 * (y1 - y2)) + x1 * (y2 - y0) + x2 * (y0 - y1); G64_D[24] = (int)g64_mac0(r, &f, F); g64_flag(f, F); break; }
    case 0x0C: { int d1 = G64_M(0, 0), d2 = G64_M(0, 4), d3 = G64_M(0, 8), i1 = G64_IR(1), i2 = G64_IR(2), i3 = G64_IR(3); g64_fim((int)(((int64_t)(d2 * i3) - d3 * i2) >> s), (int)(((int64_t)(d3 * i1) - d1 * i3) >> s), (int)(((int64_t)(d1 * i2) - d2 * i1) >> s), lm, 0, 0, f, F); break; }
    case 0x10: g64_dpc(G64_D[6], s, lm, &f, F); break;
    case 0x2A: g64_dpc(G64_D[20], s, lm, &f, F); g64_dpc(G64_D[20], s, lm, &f, F); g64_dpc(G64_D[20], s, lm, &f, F); break;
    case 0x11: { int a = g64_longe(1, G64_IR(1) * 4096, s, &f, F), b = g64_longe(2, G64_IR(2) * 4096, s, &f, F), c = g64_longe(3, G64_IR(3) * 4096, s, &f, F); g64_fila(); g64_fim(a, b, c, lm, 1, 22, f, F); break; }
    case 0x29: { uint32_t k = G64_D[6]; int a = g64_longe(1, (int)G64_R(k) * G64_IR(1) * 16, s, &f, F), b = g64_longe(2, (int)G64_G(k) * G64_IR(2) * 16, s, &f, F), c = g64_longe(3, (int)G64_BL(k) * G64_IR(3) * 16, s, &f, F); g64_fila(); g64_fim(a, b, c, lm, 1, 22, f, F); break; }
    case 0x12: g64_mvmva(op >> 17 & 3, op >> 15 & 3, op >> 13 & 3, s, lm, F); break;
    case 0x1E: g64_fila(); g64_luz(0, 22, s, lm, 0, 1, &f, F); break;
    case 0x1B: g64_fila(); g64_luz(0, 22, s, lm, 1, 1, &f, F); break;
    case 0x13: g64_fila(); g64_luz(0, 22, s, lm, 2, 1, &f, F); break;
    case 0x1C: g64_fila(); g64_luz(3, 22, s, lm, 1, 1, &f, F); break;
    case 0x14: g64_fila(); g64_luz(3, 22, s, lm, 2, 1, &f, F); break;
    case 0x20: g64_luz(0, 20, s, lm, 0, 0, &f, F); g64_luz(1, 21, s, lm, 0, 0, &f, F); g64_luz(2, 22, s, lm, 0, 1, &f, F); break;
    case 0x3F: g64_luz(0, 20, s, lm, 1, 0, &f, F); g64_luz(1, 21, s, lm, 1, 0, &f, F); g64_luz(2, 22, s, lm, 1, 1, &f, F); break;
    case 0x16: g64_luz(0, 20, s, lm, 2, 0, &f, F); g64_luz(1, 21, s, lm, 2, 0, &f, F); g64_luz(2, 22, s, lm, 2, 1, &f, F); break;
    case 0x28: { int a = G64_IR(1), b = G64_IR(2), c = G64_IR(3); g64_fim((a * a) >> s, (b * b) >> s, (c * c) >> s, lm, 0, 0, f, F); break; }
    case 0x2D: g64_media((int64_t)(int16_t)G64_C[29] * (int)(G64_D[17] + G64_D[18] + G64_D[19]), F); break;
    case 0x2E: g64_media((int64_t)(int16_t)G64_C[30] * (int)(G64_D[16] + G64_D[17] + G64_D[18] + G64_D[19]), F); break;
    case 0x3D: { int k = G64_IR(0); int a = (k * G64_IR(1)) >> s, b = (k * G64_IR(2)) >> s, c = (k * G64_IR(3)) >> s; g64_fila(); g64_fim(a, b, c, lm, 1, 22, f, F); break; }
    case 0x3E: { int k = G64_IR(0), m[3]; for (int i = 0; i < 3; i++) m[i] = s ? (int)g64_soma(i + 1, (int)G64_D[25 + i], k * G64_IR(i + 1), 0, 0, 12, &f, F) : (int)(G64_D[25 + i] + (uint32_t)(k * G64_IR(i + 1))); g64_fila(); g64_fim(m[0], m[1], m[2], lm, 1, 22, f, F); break; }
    }
}
#define GTE64_FUNCAO(nome, op, com_flag) void __attribute__((section(".text.gte64." #nome))) nome(void) { g64_exec(op, com_flag); }
#endif
