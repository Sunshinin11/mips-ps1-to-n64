#include "gte64_lote.h"
#include "gte64_ops.h"
void gte64_lote(G64Ponto *o, const void *v, int n, int passo) {
    const int m0 = G64_M(0, 0), m1 = G64_M(0, 1), m2 = G64_M(0, 2), m3 = G64_M(0, 3), m4 = G64_M(0, 4), m5 = G64_M(0, 5), m6 = G64_M(0, 6), m7 = G64_M(0, 7), m8 = G64_M(0, 8);
    const int tx = G64_C[5], ty = G64_C[6], tz = G64_C[7], ox = G64_C[24], oy = G64_C[25]; const uint32_t h = (uint16_t)G64_C[26];
    if (G64_LONGE(tx) || G64_LONGE(ty) || G64_LONGE(tz)) {                         /* camera a mais de 2^30: conta do PS1 da a volta; um por um */
        for (; n > 0; n--, o++, v = (const char *)v + passo) { const G64Meia *p = v; G64_L(G64_D[0]) = p[0]; G64_H(G64_D[0]) = p[1]; G64_L(G64_D[1]) = p[2]; g64_exec(0x180001, 1); o->x = G64_L(G64_D[14]); o->y = G64_H(G64_D[14]); o->z = G64_D[19]; o->estouro = G64_C[31] >> 31; }
        return;
    }
    for (; n > 0; n--, o++, v = (const char *)v + passo) {
        const G64Meia *p = v; const int x = p[0], y = p[1], z = p[2]; uint32_t f = 0;
        int a = (int)(((int64_t)(m0 * x) + m1 * y + m2 * z) >> 12) + tx, b = (int)(((int64_t)(m3 * x) + m4 * y + m5 * z) >> 12) + ty, c = (int)(((int64_t)(m6 * x) + m7 * y + m8 * z) >> 12) + tz;
        a = g64_lim(a, -32768, 32767, 1, &f, 1); b = g64_lim(b, -32768, 32767, 1, &f, 1); c = g64_lim(c, 0, 65535, 1, &f, 1);
        const int q = g64_div(h, c, &f, 1);
        o->x = g64_lim((int)((ox + g64_vezes(a, q)) >> 16), -1024, 1023, 1, &f, 1); o->y = g64_lim((int)((oy + g64_vezes(b, q)) >> 16), -1024, 1023, 1, &f, 1); o->z = c; o->estouro = f != 0;
    }
}
int gte64_frente(const G64Ponto *p, const uint16_t *t, int n, uint16_t *frente) {
    int k = 0;
    for (int i = 0; i < n; i++, t += 3) { const G64Ponto *a = p + t[0], *b = p + t[1], *c = p + t[2]; if ((b->x - a->x) * (c->y - a->y) - (c->x - a->x) * (b->y - a->y) > 0) frente[k++] = i; }
    return k;
}
