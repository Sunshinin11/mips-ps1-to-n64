/* confere sozinho o modulo: cada operacao contra o resultado conhecido, o lote contra o um por um, e mede os ciclos. Depois mostra um cubo com luz,
 * feito com as mesmas chamadas que um jogo de PS1 faria. */
#include <libdragon.h>
#include <malloc.h>
#include <string.h>
#include "psyq_gte.h"
#include "gte64_lote.h"
#include "casos.h"
#include "libgte.h"
static const struct { const char *nome; void (*f)(void); uint32_t aviso, sem; } OP[] = {
#include "esperado.inc"
};
#define NOP ((int)(sizeof OP / sizeof *OP))
#define NP 256
static int bons, ruins;
static void ve(bool ok, const char *o) { if (ok) bons++; else { ruins++; debugf("FALHOU: %s\n", o); } }
static uint32_t resumo(int k) {
    uint32_t h = 0x811C9DC5; g_sorte = 0x12345678 + k;
    for (int c = 0; c < CASOS; c++) { memset(&gte64, 0, sizeof gte64); ENCHE(gte64_mtc, gte64_ctc); OP[k].f(); RESUME(h, gte64_mfc, gte64_cfc, 1); }
    return h;
}
static void cena(void) {
    static MATRIX m, l = { { { 2365, 2365, -2365 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } }, c = { { { 3600, 0, 0 }, { 3600, 0, 0 }, { 3600, 0, 0 } }, { 0 } };
    SVECTOR r = { 300, 500, 100, 0 }; RotMatrix(&r, &m); m.t[0] = 20; m.t[1] = -10; m.t[2] = 900;
    InitGeom(); SetGeomOffset(160, 120); SetGeomScreen(320); SetRotMatrix(&m); SetTransMatrix(&m); SetLightMatrix(&l); SetColorMatrix(&c); SetBackColor(40, 40, 50); SetFarColor(0, 0, 0);
}
/* ciclos do processador por chamada, com o codigo ja no cache */
static int mede(void (*f)(void)) { cena(); SVECTOR v[3] = { { 100, 50, 30, 0 }, { -80, 60, 10, 0 }, { 20, -90, -40, 0 } }; gte_ldv3(&v[0], &v[1], &v[2]); gte_ldsz4(900, 905, 910, 915); CVECTOR k = { 200, 100, 50, 0 }; gte_ldrgb(&k); gte_SetIR123(500, 600, 700); gte_lddp(1000);
    f(); f(); disable_interrupts(); uint32_t t = TICKS_READ(); for (int i = 0; i < 64; i++) f(); t = TICKS_READ() - t; enable_interrupts(); return t * 2 / 64; }
static void vazia(void) {}
int main(void) {
    debug_init_isviewer(); debug_init_usblog(); display_init(RESOLUTION_320x240, DEPTH_16_BPP, 3, GAMMA_NONE, FILTERS_RESAMPLE); rdpq_init();
    for (int k = 0; k < NOP; k++) ve(resumo(k) == OP[k].aviso, OP[k].nome);
    ve(libgte() == 0x80DC1846, "libgte");
    /* lote: mesmos numeros que um por um */
    static SVECTOR v[NP]; static G64Ponto p[NP], q[NP]; cena(); g_sorte = 99; for (int i = 0; i < NP; i++) { v[i].vx = sorte() % 800 - 400; v[i].vy = sorte() % 800 - 400; v[i].vz = sorte() % (i & 1 ? 800 : 4000) - 1000; }
    for (int i = 0; i < NP; i++) { gte_ldv0(&v[i]); gte_rtps(); long z; gte_stsxy(&q[i].x); gte_stsz(&z); q[i].z = z; }
    gte64_lote(p, v, NP, sizeof *v); bool ok = true; for (int i = 0; i < NP; i++) ok &= p[i].x == q[i].x && p[i].y == q[i].y && p[i].z == q[i].z; ve(ok, "lote");
    static uint16_t tri[NP][3], fr[NP]; int nf = 0; ok = true; for (int i = 0; i < NP; i++) for (int j = 0; j < 3; j++) tri[i][j] = sorte() % NP;
    int m = gte64_frente(p, tri[0], NP, fr); for (int i = 0; i < NP; i++) if (NormalClip(gte64_p(&p[tri[i][0]].x), gte64_p(&p[tri[i][1]].x), gte64_p(&p[tri[i][2]].x)) > 0) ok &= nf < m && fr[nf++] == i; ve(ok && nf == m, "frente");
    int nada = mede(vazia); for (int i = 0; i < NOP; i++) debugf("%s:%d ", OP[i].nome, mede(OP[i].f) - nada); debugf("\n");
    cena(); disable_interrupts(); uint32_t t = TICKS_READ(); for (int i = 0; i < NP; i++) { gte_ldv0(&v[i]); gte_rtps(); gte_stsxy(&q[i].x); } t = TICKS_READ() - t; uint32_t u = TICKS_READ(); gte64_lote(p, v, NP, sizeof *v); u = TICKS_READ() - u; enable_interrupts();
    debugf("por ponto: gte_rtps %lu ciclos, lote %lu\n", t * 2 / NP, u * 2 / NP); debugf("gte: %d certos, %d errados\n", bons, ruins);
    rdpq_text_register_font(1, rdpq_font_load_builtin(FONT_BUILTIN_DEBUG_MONO));
    static const short X[8][3] = { { -1, -1, -1 }, { 1, -1, -1 }, { 1, 1, -1 }, { -1, 1, -1 }, { -1, -1, 1 }, { 1, -1, 1 }, { 1, 1, 1 }, { -1, 1, 1 } };
    static const uint8_t F[6][4] = { { 0, 1, 3, 2 }, { 5, 4, 6, 7 }, { 4, 0, 7, 3 }, { 1, 5, 2, 6 }, { 4, 5, 0, 1 }, { 3, 2, 7, 6 } }; static const short N[6][3] = { { 0, 0, -1 }, { 0, 0, 1 }, { -1, 0, 0 }, { 1, 0, 0 }, { 0, -1, 0 }, { 0, 1, 0 } };
    static const CVECTOR K[6] = { { 230, 60, 50, 0 }, { 240, 160, 40, 0 }, { 60, 170, 90, 0 }, { 60, 120, 220, 0 }, { 160, 80, 200, 0 }, { 220, 220, 220, 0 } };
    for (int n = 0;; n++) {
        rdpq_attach_clear(display_get(), NULL); static MATRIX m, l, luz = { { { 1500, -2600, -2800 }, { 0, 0, 0 }, { 0, 0, 0 } }, { 0 } }; SVECTOR r = { n * 11, n * 17, n * 5, 0 };
        cena(); RotMatrix(&r, &m); m.t[0] = 0; m.t[1] = 10; m.t[2] = 700; SetRotMatrix(&m); SetTransMatrix(&m); MulMatrix0(&luz, &m, &l); SetLightMatrix(&l); SetRotMatrix(&m);
        for (int f = 0; f < 6; f++) {
            SVECTOR a[4], nn = { N[f][0] * 4096 - (N[f][0] > 0), N[f][1] * 4096, N[f][2] * 4096, 0 }; DVECTOR s[4]; CVECTOR k; long fl, z, d; for (int i = 0; i < 4; i++) { a[i].vx = X[F[f][i]][0] * 110; a[i].vy = X[F[f][i]][1] * 110; a[i].vz = X[F[f][i]][2] * 110; }
            if (RotAverageNclip4(&a[0], &a[1], &a[2], &a[3], (long *)&s[0], (long *)&s[1], (long *)&s[2], (long *)&s[3], &d, &z, &fl) <= 0) continue;
            NormalColorCol(&nn, (CVECTOR *)&K[f], &k); rdpq_set_mode_fill(RGBA32(k.r, k.g, k.b, 255)); rdpq_set_mode_standard(); rdpq_mode_combiner(RDPQ_COMBINER_FLAT); rdpq_set_prim_color(RGBA32(k.r, k.g, k.b, 255));
            float w[4][2]; for (int i = 0; i < 4; i++) { w[i][0] = s[i].vx; w[i][1] = s[i].vy; } rdpq_triangle(&TRIFMT_FILL, w[0], w[1], w[2]); rdpq_triangle(&TRIFMT_FILL, w[1], w[3], w[2]);
        }
        rdpq_text_printf(NULL, 1, 20, 20, "GTE64: %d certos, %d errados", bons, ruins); rdpq_detach_show();
    }
}
