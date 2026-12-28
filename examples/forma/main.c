/* Modelos que mudam de forma, do jeito do PS1 e pela malha no RSP, com os mesmos dados: pano (pontos calculados a cada quadro), cabeca (mistura de
 * expressoes) e braco (ossos, com faces ligando um osso ao outro). A troca; sozinho troca a cada 4 segundos. */
#include <libdragon.h>
#include <malloc.h>
#include "psyq_gpu.h"
#include "tela64.h"
#include "psyq_gte.h"
#include "malha64.h"
#define OTN 1024
#define OSSOS 6
#ifndef QUAIS
#define QUAIS 7           /* um bit por modelo */
#endif
#ifndef CONGELA
#define CONGELA -1
#endif
#ifndef MODO
#define MODO -1
#endif
typedef struct { uint16_t i[4]; uint8_t uv[4][2]; } Face; typedef struct { int nv, nf; SVECTOR *v, *n; Face *f; } Modelo;
static Modelo s_mo[3]; static SVECTOR *s_dif[2]; static u_long s_ot[2][OTN]; static uint8_t s_prim[2][64 * 1024] __attribute__((aligned(8))), *s_pp;
static Malha64 *s_m; static M64Forma *s_f[2]; static MATRIX s_mat[2], s_osso[OSSOS], s_luz, s_cor; static SVECTOR s_p[2][256], s_n[2][256];
/* ------------------------------------------------- a animacao: igual nos dois jeitos */
static void pano(int t) {
    for (int k = 0; k < s_mo[0].nv; k++) {
        const SVECTOR *b = &s_mo[0].v[k]; int a = b->vx * 5 + t * 50, c = b->vy * 4 + t * 34; s_p[0][k] = (SVECTOR){ b->vx, b->vy, (rsin(a) * 70 + rsin(c) * 40) >> 12 };
        int dx = -(rcos(a) * 70 >> 12) * 5 * 628 / 1000, dy = -(rcos(c) * 40 >> 12) * 4 * 628 / 1000; VECTOR n = { dx * 4, dy * 4, -4096 }; VectorNormalS(&n, &s_n[0][k]);      /* inclinacao da onda */
    }
}
static void cabeca(int t) { long w[2] = { (rsin(t * 40) + 4096) / 2, (rsin(t * 23) + 4096) / 2 }; malha64_mime(s_p[1], s_mo[1].v, (const SVECTOR *const *)s_dif, w, 2, s_mo[1].nv); }
static void braco(int t, const MATRIX *cam) {
    MATRIX m = *cam; for (int i = 0; i < OSSOS; i++) { SVECTOR a = { rsin(t * 30 + i * 300) / 12, 0, rsin(t * 21 + i * 500) / 9 }; MATRIX l; RotMatrix(&a, &l); l.t[0] = 0; l.t[1] = i ? 120 : 0; l.t[2] = 0; CompMatrix(&m, &l, &s_osso[i]); m = s_osso[i]; }
}
/* ------------------------------------------------- jeito do PS1: cada ponto e cada face pelo processador */
static void luz(const MATRIX *o) { MATRIX l; MulMatrix0(&s_luz, (MATRIX *)o, &l); SetLightMatrix(&l); }
/* ponto de costura: media de dois ossos vizinhos, projetada de novo */
static void costura(const MATRIX *m, const SVECTOR *v, const SVECTOR *n, DVECTOR *s, short *z, CVECTOR *c) {
    SVECTOR b = *v, u, w; b.vy -= 120; VECTOR p, q; long f, k; const CVECTOR cor = { 128, 128, 128, 0x3C }; MATRIX id = { { { 4096, 0, 0 }, { 0, 4096, 0 }, { 0, 0, 4096 } }, { 0 } };
    SetRotMatrix((MATRIX *)&m[0]); SetTransMatrix((MATRIX *)&m[0]); RotTrans((SVECTOR *)v, &p, &f); SetRotMatrix((MATRIX *)&m[1]); SetTransMatrix((MATRIX *)&m[1]); RotTrans(&b, &q, &f); u = (SVECTOR){ (p.vx + q.vx) / 2, (p.vy + q.vy) / 2, (p.vz + q.vz) / 2 };
    ApplyMatrix((MATRIX *)&m[0], (SVECTOR *)n, &p); ApplyMatrix((MATRIX *)&m[1], (SVECTOR *)n, &q); p.vx += q.vx; p.vy += q.vy; p.vz += q.vz; VectorNormalS(&p, &w);
    SetRotMatrix(&id); SetTransMatrix(&id); *z = RotTransPers(&u, (long *)s, &k, &f); SetLightMatrix(&s_luz); NormalColorCol(&w, (CVECTOR *)&cor, c);
}
static void ps1(const Modelo *o, const SVECTOR *v, const SVECTOR *n, const MATRIX *mat, bool ossos, bool dupla, u_long *ot) {
    static DVECTOR s[256]; static short z[256]; static CVECTOR c[256]; const CVECTOR k = { 128, 128, 128, 0x3C }; int osso = -1;
    for (int i = 0; i < o->nv; i++) { int q = ossos ? o->v[i].pad : 0; if (q >= 100) { costura(&mat[q - 100], &v[i], &n[i], &s[i], &z[i], &c[i]); osso = -1; continue; } if (q != osso) { osso = q; luz(&mat[q]); SetRotMatrix((MATRIX *)&mat[q]); SetTransMatrix((MATRIX *)&mat[q]); } long p, f; z[i] = RotTransPers((SVECTOR *)&v[i], (long *)&s[i], &p, &f); NormalColorCol((SVECTOR *)&n[i], (CVECTOR *)&k, &c[i]); }
    for (int i = 0; i < o->nf; i++) {
        const Face *f = &o->f[i]; int a = f->i[0], b = f->i[1], d = f->i[2], e = f->i[3]; if (!dupla && (s[b].vx - s[a].vx) * (s[d].vy - s[a].vy) - (s[d].vx - s[a].vx) * (s[b].vy - s[a].vy) <= 0) continue;
        int m = (z[a] + z[b] + z[d] + z[e]) >> 2; if (m <= 0 || m >= OTN) continue; POLY_GT4 *p = (void *)s_pp; s_pp += sizeof *p; setPolyGT4(p); setXY4(p, s[a].vx, s[a].vy, s[b].vx, s[b].vy, s[d].vx, s[d].vy, s[e].vx, s[e].vy);
        setUV4(p, f->uv[0][0], f->uv[0][1], f->uv[1][0], f->uv[1][1], f->uv[2][0], f->uv[2][1], f->uv[3][0], f->uv[3][1]); p->clut = 480 << 6 | 640 >> 4; p->tpage = 640 >> 6;
        setRGB0(p, c[a].r, c[a].g, c[a].b); setRGB1(p, c[b].r, c[b].g, c[b].b); setRGB2(p, c[d].r, c[d].g, c[d].b); setRGB3(p, c[e].r, c[e].g, c[e].b); addPrim(&ot[m], p);
    }
}
/* ------------------------------------------------- malha */
static void malha(void *a) {
    M64Camera c = { .w = 320, .h = 240, .ox = 160, .oy = 120, .dist = 300, .perto = 50, .longe = 5000 }; rdpq_clear_z(ZBUF_MAX); malha64_comeca(&c); malha64_luz(&s_luz, &s_cor, 60, 60, 60);
    for (int i = 0; i < 2; i++) if (QUAIS >> i & 1) malha64_desenha_forma(s_f[i], &s_mat[i], NULL);
    if (QUAIS & 4) malha64_desenha_ossos(s_m, 2, s_osso, NULL);
    malha64_termina();
}
int main(void) {
    debug_init_isviewer(); debug_init_usblog(); joypad_init(); dfs_init(DFS_DEFAULT_LOCATION); ResetGraph(0); tela64_z(display_get_zbuf); int tam;
    DRAWENV de[2]; DISPENV di[2]; for (int i = 0; i < 2; i++) { SetDefDrawEnv(&de[i], 0, i * 256, 320, 240); SetDefDispEnv(&di[i], 0, (1 - i) * 256, 320, 240); de[i].isbg = 1; setRGB0(&de[i], 24, 32, 56); }
    uint8_t *t = asset_load("rom:/estampa.tim", &tam); RECT r = { 640, 480, 16, 1 }; LoadImage(&r, (u_long *)(t + 20)); r = (RECT){ 640, 0, 32, 128 }; LoadImage(&r, (u_long *)(t + 64));
    uint8_t *b = asset_load("rom:/cena.bin", &tam); for (int i = 0; i < 3; i++) { Modelo *o = &s_mo[i]; o->nv = ((uint16_t *)b)[0]; o->nf = ((uint16_t *)b)[1]; o->v = (SVECTOR *)(b + 4); o->n = o->v + o->nv; o->f = (Face *)(o->n + o->nv); b = (uint8_t *)(o->f + o->nf); if (i == 1) for (int k = 0; k < 2; k++) s_dif[k] = (SVECTOR *)b, b += o->nv * 8; }
    malha64_init(16); s_m = malha64_abre("rom:/cena.m64"); for (int i = 0; i < 2; i++) s_f[i] = malha64_forma(s_m, i); InitGeom(); SetGeomOffset(160, 120); SetGeomScreen(300);
    s_luz = (MATRIX){ { { 1600, -2400, -2900 }, { -3000, 800, -2600 }, { 0, 0, 0 } }, { 0 } }; s_cor = (MATRIX){ { { 3000, 900, 0 }, { 2900, 500, 0 }, { 2600, 1400, 0 } }, { 0 } }; SetColorMatrix(&s_cor); SetBackColor(60, 60, 60);
    int modo = 0, q = 0, d = 0, ang = 0; uint32_t us = 0, geo = 0, ani = 0;
    for (;;) {
        ClearOTagR(s_ot[d], OTN); s_pp = s_prim[d]; int A = CONGELA >= 0 ? CONGELA : ang++, M = MODO >= 0 ? MODO : modo;
        static const short onde[3][3] = { { 0, 0, 1900 }, { -420, 0, 1300 }, { 430, -340, 1300 } }; SVECTOR gira[3] = { { 200, rsin(A * 12) / 6, 0 }, { 0, rsin(A * 9) / 4, 0 }, { 0, A * 10, 0 } }; MATRIX mb;
        for (int i = 0; i < 3; i++) { MATRIX *m = i < 2 ? &s_mat[i] : &mb; RotMatrix(&gira[i], m); for (int k = 0; k < 3; k++) m->t[k] = onde[i][k]; }
        uint32_t t0 = TICKS_READ(); if (QUAIS & 1) pano(A); if (QUAIS & 2) cabeca(A); if (QUAIS & 4) braco(A, &mb); uint32_t t1 = TICKS_READ(); ani += t1 - t0;
        if (!M) { if (QUAIS & 1) ps1(&s_mo[0], s_p[0], s_n[0], &s_mat[0], false, true, s_ot[d]); if (QUAIS & 2) ps1(&s_mo[1], s_p[1], s_mo[1].n, &s_mat[1], false, false, s_ot[d]); if (QUAIS & 4) ps1(&s_mo[2], s_mo[2].v, s_mo[2].n, s_osso, true, false, s_ot[d]); }
        else { if (QUAIS & 1) malha64_poe(s_f[0], s_p[0], s_n[0]); if (QUAIS & 2) malha64_poe(s_f[1], s_p[1], NULL); static DR_NATIVO nt[2]; SetDrawNativo(&nt[d], malha, NULL); addPrim(&s_ot[d][OTN / 2], &nt[d]); }
        geo += TICKS_READ() - t1; DrawSync(0); VSync(0); PutDispEnv(&di[d]); us += tela64_info.us; PutDrawEnv(&de[d]); DrawOTag(&s_ot[d][OTN - 1]); SetDispMask(1); d ^= 1;
        if (++q % 120 == 0) { debugf("%s: animacao %lu us, contas %lu, desenho %lu\n", M ? "malha" : "PS1", TICKS_TO_US(ani) / 120, TICKS_TO_US(geo) / 120, us / 120); if (M) debugf("  %lu objetos, %lu fora, %lu triangulos\n", malha64_info.objetos, malha64_info.fora, malha64_info.triangulos); us = geo = ani = 0; }
        joypad_poll(); if (q == 240 || joypad_get_buttons_pressed(JOYPAD_PORT_1).a) { modo ^= 1; q = 0; us = geo = ani = 0; }
    }
}
