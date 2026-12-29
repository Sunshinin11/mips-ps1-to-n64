/* encspu64: amostras de 16 bits -> ADPCM do PS1 (EncSPU). Para cada bloco de 28 escolhe, entre os cinco filtros e as treze escalas, o que erra menos */
#include <stdint.h>
#include <string.h>
#include "libpress.h"
static int sat(int v) { return v < -32768 ? -32768 : v > 32767 ? 32767 : v; }
int EncSPU(ENCSPUENV *e) {
    static const int8_t F[5][2] = { { 0, 0 }, { 60, 0 }, { 115, -52 }, { 98, -55 }, { 122, -60 } }; int n = e->size / 2, h1 = 0, h2 = 0, bl = (n + 27) / 28, volta = e->loop ? e->loop_start / 2 / 28 : -1; uint8_t *o = (uint8_t *)e->dest; if (n <= 0) return -1;
    memset(o, 0, 16); o += 16;                                     /* a biblioteca comeca sempre com um bloco mudo */
    for (int b = 0; b < bl; b++, o += 16) {
        int s[28], mf = 0, ms = 0, m1 = 0, m2 = 0; int64_t me = INT64_MAX; for (int i = 0; i < 28; i++) { int k = b * 28 + i, v = k < n ? e->src[k] : 0; s[i] = e->byte_swap ? (int16_t)__builtin_bswap16(v) : v; }
        for (int f = 0; f < 5; f++) for (int sh = 0; sh < 13; sh++) {
            int a = h1, c = h2; int64_t er = 0; uint8_t d[14] = { 0 };
            for (int i = 0; i < 28 && er < me; i++) { int p = (a * F[f][0] + c * F[f][1] + 32) >> 6, u = 4096 >> sh, q = s[i] - p; q = q >= 0 ? (q + u / 2) / u : -((-q + u / 2) / u); q = q > 7 ? 7 : q < -8 ? -8 : q; int y = sat(((q * 4096) >> sh) + p); c = a; a = y; er += (int64_t)(y - s[i]) * (y - s[i]); d[i >> 1] |= (q & 15) << (i & 1) * 4; }
            if (er < me) { me = er; mf = f; ms = sh; m1 = a; m2 = c; memcpy(o + 2, d, 14); }
        }
        o[0] = mf << 4 | ms; o[1] = b == bl - 1 ? volta >= 0 ? 3 : 1 : volta >= 0 && b >= volta ? b == volta ? 6 : 2 : 0; h1 = m1; h2 = m2;
    }
    if (volta < 0) { memset(o, 0, 16); o[1] = 7; o += 16; }
    return o - (uint8_t *)e->dest;
}
int EncSPU2(ENCSPUENV *e) { return EncSPU(e); }
