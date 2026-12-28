/* A mesma cena de dois jeitos, com os mesmos dados e as mesmas matrizes: como o jogo de PS1 faz (libgte + lista de primitivas) e pela malha no RSP.
 * A troca; sozinho troca a cada 4 segundos. */
#include <libdragon.h>
#include <malloc.h>
#include <string.h>
#include "psyq_gpu.h"
#include "tela64.h"
#include "psyq_gte.h"
#include "malha64.h"
#define NOBJ 4
#define OTN 1024
#ifndef QUAIS
#define QUAIS 15          /* um bit por objeto */
#endif
#ifndef DIST
#define DIST 1700         /* da camera ao centro */
#endif
#ifndef LONGE
#define LONGE 1           /* cena inteira multiplicada: LONGE 7 prova os mundos grandes */
#endif
#ifndef CONGELA
#define CONGELA -1
#endif
#ifndef MODO
#define MODO -1
#endif
static u_long s_ot[2][OTN]; static uint8_t s_prim[2][96 * 1024] __attribute__((aligned(8))), *s_pp; static uint8_t *s_tmd; static Malha64 *s_m; static MATRIX s_mat[NOBJ], s_luz, s_cor; static int s_n;
static uint32_t p32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; } static int p16(const uint8_t *p) { return (int16_t)(p[0] | p[1] << 8); }
/* ------------------------------------------------- jeito do PS1: cada face passa pelo processador */
static void ps1(int obj, u_long *ot) {
    const uint8_t *o = s_tmd + 12, *t = o + 28 * obj, *V = o + p32(t), *N = o + p32(t + 8), *q = o + p32(t + 16);
    for (int n = p32(t + 20); n > 0; n--) {
        int mo = q[3], fl = q[2]; const uint8_t *c = q + 4; q += 4 + q[1] * 4; SVECTOR v[4], nr[4]; DVECTOR s[4]; CVECTOR k = { 128, 128, 128, mo & ~1 }, r[4]; long d, z, f; int x = mo & 4 ? 16 : 0, luz = !(fl & 1), g = mo & 16;
        #define LE(d, b, i) (setVector_(&d, (b) + (i) * 8))
        #define setVector_(d, p) ((d)->vx = p16(p), (d)->vy = p16((p) + 2), (d)->vz = p16((p) + 4))
        if (luz) { if (!(mo & 4)) k = (CVECTOR){ c[0], c[1], c[2], mo }, x = 4; if (g) for (int i = 0; i < 4; i++) { LE(nr[i], N, p16(c + x + i * 4)); LE(v[i], V, p16(c + x + i * 4 + 2)); } else { LE(nr[0], N, p16(c + x)); for (int i = 0; i < 4; i++) LE(v[i], V, p16(c + x + 2 + i * 2)); } }
        else { int m = g ? 4 : 1; for (int i = 0; i < m; i++) r[i] = (CVECTOR){ c[x + i * 4], c[x + i * 4 + 1], c[x + i * 4 + 2], mo & ~1 }; for (int i = 0; i < 4; i++) LE(v[i], V, p16(c + x + m * 4 + i * 2)); }
        long a = RotAverageNclip4(&v[0], &v[1], &v[2], &v[3], (long *)&s[0], (long *)&s[1], (long *)&s[2], (long *)&s[3], &d, &z, &f); if ((a <= 0 && !(fl & 2)) || z <= 0 || z >= OTN || f < 0) continue;
        if (luz) for (int i = 0; i < (g ? 4 : 1); i++) NormalColorCol(&nr[i], &k, &r[i]);
        s_n++;
        #define XY(p) setXY4(p, s[0].vx, s[0].vy, s[1].vx, s[1].vy, s[2].vx, s[2].vy, s[3].vx, s[3].vy)
        #define UV(p) do { setUV4(p, c[0], c[1], c[4], c[5], c[8], c[9], c[12], c[13]); (p)->clut = p16(c + 2); (p)->tpage = p16(c + 6); } while (0)
        #define RGB(p, n) ((p)->r##n = r[n].r, (p)->g##n = r[n].g, (p)->b##n = r[n].b)
        if (mo & 4 && g) { POLY_GT4 *p = (void *)s_pp; s_pp += sizeof *p; setPolyGT4(p); XY(p); UV(p); RGB(p, 0); RGB(p, 1); RGB(p, 2); RGB(p, 3); addPrim(&ot[z], p); }
        else if (mo & 4) { POLY_FT4 *p = (void *)s_pp; s_pp += sizeof *p; setPolyFT4(p); setSemiTrans(p, mo & 2); XY(p); UV(p); RGB(p, 0); addPrim(&ot[z], p); }
        else if (g) { POLY_G4 *p = (void *)s_pp; s_pp += sizeof *p; setPolyG4(p); setSemiTrans(p, mo & 2); XY(p); RGB(p, 0); RGB(p, 1); RGB(p, 2); RGB(p, 3); addPrim(&ot[z], p); }
        else { POLY_F4 *p = (void *)s_pp; s_pp += sizeof *p; setPolyF4(p); XY(p); RGB(p, 0); addPrim(&ot[z], p); }
    }
}
static void carrega_gte(int i) { MATRIX l; SetRotMatrix(&s_mat[i]); SetTransMatrix(&s_mat[i]); MulMatrix0(&s_luz, &s_mat[i], &l); SetRotMatrix(&s_mat[i]); SetLightMatrix(&l); SetColorMatrix(&s_cor); SetBackColor(50, 50, 60); }
/* ------------------------------------------------- malha: uma chamada por objeto, no lugar dela na lista */
static void malha(void *a) {
    M64Camera c = { .w = 320, .h = 240, .ox = 160, .oy = 110, .dist = 300, .perto = 50 * LONGE, .longe = 6000 * LONGE, .suave = a != NULL }; rdpq_clear_z(ZBUF_MAX); malha64_comeca(&c);
    for (int i = 0; i < NOBJ; i++) if (QUAIS >> i & 1) { carrega_gte(i); malha64_desenha_gte(s_m, i); }
    malha64_termina();
}
static uint8_t *le(const char *n) { int t; return asset_load(n, &t); }
static void tim(const char *n) { uint8_t *d = le(n), *q = d + 8; for (int i = 0; i < 2; i++) { RECT r = { p16(q + 4), p16(q + 6), p16(q + 8), p16(q + 10) }; LoadImage(&r, (u_long *)(q + 12)); q += p32(q); } free(d); }
static void amplia(MATRIX *m, int n) { for (int j = 0; j < 9; j++) { m->m[j / 3][j % 3] *= n; if (j < 3) m->t[j] *= n; } }
int main(void) {
    debug_init_isviewer(); debug_init_usblog(); joypad_init(); dfs_init(DFS_DEFAULT_LOCATION); ResetGraph(0); tela64_z(display_get_zbuf);
    DRAWENV de[2]; DISPENV di[2]; for (int i = 0; i < 2; i++) { SetDefDrawEnv(&de[i], 0, i * 256, 320, 240); SetDefDispEnv(&di[i], 0, (1 - i) * 256, 320, 240); de[i].isbg = 1; setRGB0(&de[i], 24, 32, 56); }
    malha64_init(16); s_tmd = le("rom:/cena.tmd"); tim("rom:/pedra.tim"); tim("rom:/piso.tim"); s_m = malha64_abre("rom:/cena.m64"); InitGeom(); SetGeomOffset(160, 110); SetGeomScreen(300);
    s_luz = (MATRIX){ { { 1600, -2900, -2400 }, { -3000, 800, -2600 }, { 0, 0, 0 } }, { 0 } }; s_cor = (MATRIX){ { { 3000, 900, 0 }, { 2900, 500, 0 }, { 2600, 1400, 0 } }, { 0 } };
    int modo = 0, t = 0, b = 0, ang = 0; uint32_t us = 0, geo = 0;
    for (;;) {
        ClearOTagR(s_ot[b], OTN); s_pp = s_prim[b]; s_n = 0; int A = CONGELA >= 0 ? CONGELA : ang++; int M = MODO >= 0 ? MODO : modo;
        SVECTOR cam = { 300, A * 6, 0 }; MATRIX v, m; RotMatrixX(0, &v); RotMatrix(&cam, &v); v.t[0] = 0; v.t[1] = 60; v.t[2] = DIST;
        static const short onde[NOBJ][3] = { { 0, -190, 0 }, { 0, -190, 0 }, { 0, 180, 0 }, { 0, -160, -560 } }; SVECTOR gira[NOBJ] = { { 200, A * 20, 0 }, { A * 13, A * 9, 0 }, { 0, 0, 0 }, { 0, 0, 0 } };
        uint32_t t0 = TICKS_READ();
        for (int i = 0; i < NOBJ; i++) { RotMatrix(&gira[i], &m); m.t[0] = onde[i][0]; m.t[1] = onde[i][1]; m.t[2] = onde[i][2]; CompMatrix(&v, &m, &s_mat[i]); if (LONGE > 1) amplia(&s_mat[i], LONGE);
            if (!M && QUAIS >> i & 1) { carrega_gte(i); ps1(i, i == 2 ? s_ot[b] + 0 : s_ot[b]); } }
        geo += TICKS_READ() - t0; static DR_NATIVO nt[2]; if (M) { SetDrawNativo(&nt[b], malha, (void *)(M == 2)); addPrim(&s_ot[b][OTN / 2], &nt[b]); }
        DrawSync(0); static uint32_t t1, tot; tot += TICKS_READ() - t1; VSync(0); t1 = TICKS_READ(); PutDispEnv(&di[b]); us += tela64_info.us; PutDrawEnv(&de[b]); DrawOTag(&s_ot[b][OTN - 1]); SetDispMask(1); b ^= 1;
        if (++t == 120) { debugf("%s: processador %lu us por quadro (contas %lu, desenho %lu), %lu us ate a tela pronta\n", M ? M == 2 ? "malha suave" : "malha" : "PS1", (TICKS_TO_US(geo) + us) / 120, TICKS_TO_US(geo) / 120, us / 120, TICKS_TO_US(tot) / 120); if (M) debugf("  %lu objetos, %lu fora, %lu triangulos\n", malha64_info.objetos, malha64_info.fora, malha64_info.triangulos); else debugf("  %d faces\n", s_n); }
        joypad_poll(); if (t == 120 && MODO >= 0) t = 0, us = geo = tot = 0; if (t == 240 || joypad_get_buttons_pressed(JOYPAD_PORT_1).a) { modo = (modo + 1) % 3; t = 0; us = geo = tot = 0; }
    }
}
