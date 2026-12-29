/* psyq_gs: ver psyq_gs.h */
#include <math.h>
#include <string.h>
#include "psyq_gs.h"
MATRIX GsIDMATRIX = { { { 4096, 0, 0 }, { 0, 4096, 0 }, { 0, 0, 4096 } } }, GsWSMATRIX = { { { 4096, 0, 0 }, { 0, 4096, 0 }, { 0, 0, 4096 } } }, GsLIGHTWSMATRIX, GsLSMATRIX; DRAWENV GsDRAWENV; DISPENV GsDISPENV; short PSDIDX, PSDOFSX[2], PSDOFSY[2]; u_long PSDCNT = 1; int GsLIGHT_MODE; long HWD0, VWD0;
static PACKET *s_p; static int s_ofs, s_cx, s_cy, s_perto; static MATRIX s_cor;
/* ---------------------------------------------------------------- telas e lista */
void GsInitGraph(int w, int h, int m, int dith, int vram) { ResetGraph(m >> 4 & 3); HWD0 = w; VWD0 = h; s_ofs = m & 4; SetDefDrawEnv(&GsDRAWENV, 0, 0, w, h); SetDefDispEnv(&GsDISPENV, 0, 0, w, h); GsDRAWENV.dtd = dith; GsDISPENV.isinter = m & 1; GsDISPENV.isrgb24 = vram; PSDIDX = 0; PSDCNT = 1; InitGeom(); }
void GsInitGraph2(int w, int h, int m, int d, int v) { GsInitGraph(w, h, m, d, v); }
void GsSetDrawBuffOffset(void) { int x = PSDOFSX[PSDIDX] + (s_ofs ? s_cx : 0), y = PSDOFSY[PSDIDX] + (s_ofs ? s_cy : 0); GsDRAWENV.ofs[0] = x; GsDRAWENV.ofs[1] = y; if (!s_ofs) SetGeomOffset(s_cx, s_cy); else SetGeomOffset(0, 0); PutDrawEnv(&GsDRAWENV); }
void GsSetDrawBuffClip(void) { RECT r = { PSDOFSX[PSDIDX], PSDOFSY[PSDIDX], HWD0, VWD0 }; GsDRAWENV.clip = r; PutDrawEnv(&GsDRAWENV); }
void GsDefDispBuff(int x0, int y0, int x1, int y1) { PSDOFSX[0] = x0; PSDOFSY[0] = y0; PSDOFSX[1] = x1; PSDOFSY[1] = y1; GsSetDrawBuffClip(); GsSetDrawBuffOffset(); }
void GsDefDispBuff2(int a, int b, int c, int d) { GsDefDispBuff(a, b, c, d); }
void GsSwapDispBuff(void) { RECT r = { PSDOFSX[PSDIDX], PSDOFSY[PSDIDX], HWD0, VWD0 }; GsDISPENV.disp = r; PutDispEnv(&GsDISPENV); SetDispMask(1); GsIncFrame(); GsSetDrawBuffClip(); GsSetDrawBuffOffset(); }
int GsGetActiveBuff(void) { return PSDIDX; }
void GsSetOffset(long x, long y) { GsDRAWENV.ofs[0] = PSDOFSX[PSDIDX] + x; GsDRAWENV.ofs[1] = PSDOFSY[PSDIDX] + y; PutDrawEnv(&GsDRAWENV); }
void GsSetOrign(long x, long y) { s_cx = x; s_cy = y; GsSetDrawBuffOffset(); }
void GsSetClip(RECT *r) { RECT c = { PSDOFSX[PSDIDX] + r->x, PSDOFSY[PSDIDX] + r->y, r->w, r->h }; GsDRAWENV.clip = c; PutDrawEnv(&GsDRAWENV); }
void GsSetWorkBase(PACKET *p) { s_p = p; }
PACKET *GsGetWorkBase(void) { return s_p; }
void GsClearOt(int of, int ponto, GsOT *o) { int n = 1 << o->length; ClearOTagR((u_long *)o->org, n); o->tag = o->org + n - 1; o->offset = of; o->point = ponto; }
void GsDrawOt(GsOT *o) { DrawOTag((u_long *)o->tag); }
void GsDrawOtIO(GsOT *o) { GsDrawOt(o); }
static void poe(GsOT *o, int z, void *p) { int n = (1 << o->length) - 1; z -= o->offset; addPrim(&o->org[z < 0 ? 0 : z > n ? n : z], p); }
/* uma lista dentro da outra, na profundidade point */
GsOT *GsSortOt(GsOT *a, GsOT *b) { int n = (1 << b->length) - 1, z = (int)a->point - (int)b->offset; u_long *q = (u_long *)&b->org[z < 0 ? 0 : z > n ? n : z]; addPrims(q, (u_long *)a->tag, (u_long *)a->org); return b; }
GsOT *GsCutOt(GsOT *a, GsOT *b) { b->tag = a->tag; b->org = a->org; return b; }
#define NOVA(T, p) T *p = (T *)s_p; s_p += sizeof(T)
void GsSortClear(int r, int g, int b, GsOT *o) { NOVA(TILE, t); setTile(t); setRGB0(t, r, g, b); setXY0(t, GsDRAWENV.clip.x - GsDRAWENV.ofs[0], GsDRAWENV.clip.y - GsDRAWENV.ofs[1]); setWH(t, GsDRAWENV.clip.w, GsDRAWENV.clip.h); addPrim(&o->org[(1 << o->length) - 1], t); }
/* ---------------------------------------------------------------- coordenadas */
static void vezes(const MATRIX *a, const MATRIX *b, MATRIX *o) {      /* a x b, com deslocamentos de 32 bits */
    MATRIX r; int i, j; for (i = 0; i < 3; i++) { for (j = 0; j < 3; j++) { int v = (a->m[i][0] * b->m[0][j] + a->m[i][1] * b->m[1][j] + a->m[i][2] * b->m[2][j]) >> 12; r.m[i][j] = v > 32767 ? 32767 : v < -32768 ? -32768 : v; } r.t[i] = (long)(((int64_t)a->m[i][0] * b->t[0] + (int64_t)a->m[i][1] * b->t[1] + (int64_t)a->m[i][2] * b->t[2]) >> 12) + a->t[i]; } *o = r;
}
void GsMulCoord2(MATRIX *a, MATRIX *b) { vezes(a, b, b); }
void GsMulCoord3(MATRIX *a, MATRIX *b) { vezes(a, b, a); }
void GsInitCoordinate2(GsCOORDINATE2 *pai, GsCOORDINATE2 *c) { c->coord = GsIDMATRIX; c->super = pai; c->flg = 0; if (pai) pai->sub = c; }
void GsGetLw(GsCOORDINATE2 *c, MATRIX *m) { MATRIX r = GsIDMATRIX; for (; c; c = c->super) { vezes(&c->coord, &r, &r); } *m = r; }
void GsGetLs(GsCOORDINATE2 *c, MATRIX *m) { GsGetLw(c, m); vezes(&GsWSMATRIX, m, m); }
void GsGetLws(GsCOORDINATE2 *c, MATRIX *w, MATRIX *s) { GsGetLw(c, w); vezes(&GsWSMATRIX, w, s); }
void GsSetLsMatrix(MATRIX *m) { GsLSMATRIX = *m; SetRotMatrix(m); SetTransMatrix(m); }
void GsSetLightMatrix(MATRIX *m) { MATRIX t = *m, r = GsLIGHTWSMATRIX; t.t[0] = t.t[1] = t.t[2] = r.t[0] = r.t[1] = r.t[2] = 0; vezes(&r, &t, &r); SetLightMatrix(&r); SetColorMatrix(&s_cor); }
void GsSetLightMatrix2(MATRIX *m) { GsSetLightMatrix(m); }
void GsScaleScreen(SVECTOR *s) { VECTOR v = { s->vx, s->vy, s->vz }; ScaleMatrixL(&GsWSMATRIX, &v); GsWSMATRIX.t[0] = GsWSMATRIX.t[0] * v.vx >> 12; GsWSMATRIX.t[1] = GsWSMATRIX.t[1] * v.vy >> 12; GsWSMATRIX.t[2] = GsWSMATRIX.t[2] * v.vz >> 12; }
void GsInit3D(void) { s_cx = HWD0 / 2; s_cy = VWD0 / 2; GsSetDrawBuffOffset(); GsSetNearClip(100); GsSetLightMode(0); GsWSMATRIX = GsIDMATRIX; GsSetProjection(1000); }
void GsSetProjection(long h) { SetGeomScreen(h); }
void GsSetNearClip(long h) { s_perto = h; }
void GsSetAzwh(short z, short w, short h) {}
/* a camera presa a um objeto: volta pela arvore dele */
static void presa(GsCOORDINATE2 *s) { if (!s) return; MATRIX w, i; int a, b; GsGetLw(s, &w); for (a = 0; a < 3; a++) for (b = 0; b < 3; b++) i.m[a][b] = w.m[b][a]; for (a = 0; a < 3; a++) i.t[a] = -(long)(((int64_t)i.m[a][0] * w.t[0] + (int64_t)i.m[a][1] * w.t[1] + (int64_t)i.m[a][2] * w.t[2]) >> 12); vezes(&GsWSMATRIX, &i, &GsWSMATRIX); }
int GsSetView2(GsVIEW2 *v) { GsWSMATRIX = v->view; presa(v->super); return 0; }
int GsSetRefView2(GsRVIEW2 *v) {
    float x = v->vrx - v->vpx, y = v->vry - v->vpy, z = v->vrz - v->vpz, r = sqrtf(x * x + z * z), n = sqrtf(x * x + y * y + z * z); if (n == 0) return 1;
    float a = r > 0 ? x / r : 0, b = r > 0 ? z / r : 1, s = y / n, c = r / n, m[3][3] = { { b, 0, -a }, { -a * s, c, -b * s }, { a * c, s, b * c } }, g = v->rz * (float)(M_PI / 180 / 4096), cg = cosf(g), sg = sinf(g); int i, j;
    for (j = 0; j < 3; j++) { float p = m[0][j], q = m[1][j]; m[0][j] = p * cg + q * sg; m[1][j] = q * cg - p * sg; }      /* rz: 4096 = 1 grau */
    for (i = 0; i < 3; i++) { for (j = 0; j < 3; j++) GsWSMATRIX.m[i][j] = floorf(m[i][j] * 4096 + .5f); GsWSMATRIX.t[i] = -(long)floorf(m[i][0] * v->vpx + m[i][1] * v->vpy + m[i][2] * v->vpz + .5f); } presa(v->super); return 0;
}
int GsSetRefView2L(GsRVIEW2 *v) { return GsSetRefView2(v); }
/* ---------------------------------------------------------------- luz */
int GsSetFlatLight(int i, GsF_LIGHT *l) {
    if (i < 0 || i > 2) return -1; float n = sqrtf((float)l->vx * l->vx + (float)l->vy * l->vy + (float)l->vz * l->vz); if (n == 0) return -1;
    GsLIGHTWSMATRIX.m[i][0] = -l->vx * 4096.f / n; GsLIGHTWSMATRIX.m[i][1] = -l->vy * 4096.f / n; GsLIGHTWSMATRIX.m[i][2] = -l->vz * 4096.f / n; s_cor.m[0][i] = l->r * 4096 / 255; s_cor.m[1][i] = l->g * 4096 / 255; s_cor.m[2][i] = l->b * 4096 / 255; SetColorMatrix(&s_cor); return 0;
}
void GsSetAmbient(long r, long g, long b) { SetBackColor(r >> 4, g >> 4, b >> 4); }      /* 4096 = cheia */
void GsSetLightMode(int m) { GsLIGHT_MODE = m; }
void GsSetFogParam(GsFOGPARAM *f) { SetDQA(f->dqa); SetDQB(f->dqb); SetFarColor(f->rfc, f->gfc, f->bfc); }
/* ---------------------------------------------------------------- modelos TMD, como vieram do disco */
static u_long l32(const u_char *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u_long)p[3] << 24; } static int l16(const u_char *p) { return (short)(p[0] | p[1] << 8); }
void GsMapModelingData(u_long *p) {}                         /* os enderecos sao calculados a cada uso: o arquivo nao muda */
/* tmd: endereco do arquivo (com ou sem os 4 bytes de identificacao, como nos jogos) */
static u_long *objeto(u_long t, int n) { u_char *p = (u_char *)t; if (l32(p) == 0x41) p += 4; return (u_long *)(p + 8 + n * 28); }
/* o objeto aponta para a propria linha na tabela; o comeco do arquivo fica guardado por ordem de uso */
static struct { u_long *o; u_char *base; int fixo; } s_t[256]; static int s_nt;
static void lembra(u_long t, u_long *o) { u_char *p = (u_char *)t; if (l32(p) == 0x41) p += 4; int i; for (i = 0; i < 256; i++) if (s_t[i].o == o) break; if (i == 256) { i = s_nt; s_nt = (s_nt + 1) & 255; } s_t[i].o = o; s_t[i].base = p + 8; s_t[i].fixo = l32(p) & 1; }
void GsLinkObject4(u_long t, GsDOBJ2 *o, int n) { o->tmd = objeto(t, n); lembra(t, o->tmd); }
void GsLinkObject5(u_long t, GsDOBJ5 *o, int n) { o->tmd = objeto(t, n); lembra(t, o->tmd); }
u_long *GsPresetObject(GsDOBJ5 *o, u_long *p) { o->packet = p; return p; }      /* os pacotes sao montados na hora */
static void sv(SVECTOR *v, const u_char *p) { v->vx = l16(p); v->vy = l16(p + 2); v->vz = l16(p + 4); }
static void modelo(u_long at, const u_long *tb, GsOT *ot, int desl) {
    int i, q = -1; for (i = 0; i < 256; i++) if (s_t[i].o == tb) { q = i; break; } if (q < 0 || at & GsDOFF) return;
    const u_char *b = s_t[q].fixo ? (const u_char *)0 : s_t[q].base, *t = (const u_char *)tb, *V = b + l32(t), *N = b + l32(t + 8), *p = b + l32(t + 16); int n = l32(t + 20), semi = at & GsAON, dele = at & GsLLMOD, sluz = at & GsLOFF || (!dele && GsLIGHT_MODE & 2), neb = dele ? at & GsFOG : GsLIGHT_MODE & 1;
    for (; n > 0; n--) {
        const u_char *c = p + 4; int mo = p[3], fl = p[2]; p += 4 + p[1] * 4; if (mo >> 5 != 1) continue;
        int k = mo & 8 ? 4 : 3, tex = mo >> 2 & 1, gour = mo >> 4 & 1, luz = !(fl & 1), x = tex ? k * 4 : 0, nc = luz ? tex ? 0 : fl & 4 ? k : 1 : gour ? k : 1, w, idx[4], in[4]; const u_char *cc = c + x; x += nc * 4;
        if (luz) for (i = 0; i < k; i++) { if (gour) in[i] = l16(c + x), idx[i] = l16(c + x + 2), x += 4; else { if (!i) in[0] = l16(c + x), x += 2; in[i] = in[0]; idx[i] = l16(c + x), x += 2; } } else for (i = 0; i < k; i++) idx[i] = l16(c + x), x += 2;
        SVECTOR v[4], nr; long s[4], d, f, z; for (i = 0; i < k; i++) sv(&v[i], V + (idx[i] & 0xFFFF) * 8);
        long a = RotAverageNclip3(&v[0], &v[1], &v[2], &s[0], &s[1], &s[2], &d, &z, &f); if (a <= 0) { if (!(fl & 2) || a == 0) continue; z = RotAverage3(&v[0], &v[1], &v[2], &s[0], &s[1], &s[2], &d, &f); }
        if (k == 4) { long g; RotTransPers(&v[3], &s[3], &d, &g); f |= g; AverageSZ4(); gte_stotz(&z); } if (f < 0 || z <= 0 || z * 4 < s_perto) continue;
        CVECTOR cor[4]; int multi = nc > 1 || (luz && gour); for (i = 0; i < (multi ? k : 1); i++) {
            CVECTOR e = { 128, 128, 128, 0 }; if (nc) { const u_char *r = cc + (nc > 1 ? i : 0) * 4; e.r = r[0]; e.g = r[1]; e.b = r[2]; } cor[i] = e;
            if (luz && !sluz) { sv(&nr, N + (in[i] & 0xFFFF) * 8); if (neb) NormalColorDpq(&nr, &e, d, &cor[i]); else NormalColorCol(&nr, &e, &cor[i]); } else if (neb) DpqColor(&e, d, &cor[i]);
        }
        /* a primitiva: cor, ponto e textura, canto a canto */
        u_char *o = s_p; int st = 4 + tex * 4 + multi * 4, tam = 4 + k * st + (multi ? 0 : 4); *(CVECTOR *)(o + 4) = cor[0];
        for (i = 0; i < k; i++) { u_char *e = o + 8 + i * st; *(u_long *)e = s[i]; if (tex) { e[4] = c[i * 4]; e[5] = c[i * 4 + 1]; w = i < 2 ? l16(c + i * 4 + 2) : 0; if (i == 1 && semi) w = (w & ~0x60) | (at >> 28 & 3) << 5; *(u_short *)(e + 6) = w; } if (multi && i) *(CVECTOR *)(e - 4) = cor[i]; }
        setcode(o, 0x20 | (k == 4) << 3 | tex << 2 | multi << 4 | (semi || mo & 2 ? 2 : 0) | (tex && mo & 1)); setlen(o, tam / 4 - 1); s_p += tam; poe(ot, z >> desl, o);
    }
}
void GsSortObject4(GsDOBJ2 *o, GsOT *t, int d, u_long *r) { modelo(o->attribute, o->tmd, t, d); }
void GsSortObject4J(GsDOBJ2 *o, GsOT *t, int d, u_long *r) { GsSortObject4(o, t, d, r); }
void GsSortObject5(GsDOBJ5 *o, GsOT *t, int d, u_long *r) { modelo(o->attribute, o->tmd, t, d); }
void GsSortObject5J(GsDOBJ5 *o, GsOT *t, int d, u_long *r) { GsSortObject5(o, t, d, r); }
/* ---------------------------------------------------------------- 2D */
void GsGetTimInfo(u_long *t, GsIMAGE *im) {                  /* t: depois dos 4 bytes de identificacao, como nos jogos */
    const u_char *p = (const u_char *)t; if (l32(p) == 0x10) p += 4; im->pmode = l32(p); p += 4; im->clut = 0;
    if (im->pmode & 8) { im->cx = l16(p + 4); im->cy = l16(p + 6); im->cw = l16(p + 8); im->ch = l16(p + 10); im->clut = (u_long *)(p + 12); p += l32(p); } im->px = l16(p + 4); im->py = l16(p + 6); im->pw = l16(p + 8); im->ph = l16(p + 10); im->pixel = (u_long *)(p + 12);
}
/* x, y: onde cai o centro (mx, my); com centro 0 e o canto de cima, como no GsSortFastSprite */
static void figura(u_long at, int x, int y, int w, int h, int tp, int u, int v, int clut, int r, int g, int b, int mx, int my, int sx, int sy, long rot, int esp, GsOT *o, int pri) {
    if (at & GsDOFF || w <= 0 || h <= 0) return; tp = (tp & ~0x1E0) | (at >> 24 & 3) << 7 | (at >> 28 & 3) << 5; int cru = at & GsLOFF, semi = at >> 30 & 1;
    if (at & GsROTOFF || (rot == 0 && sx == 4096 && sy == 4096)) if (!esp) {
        NOVA(SPRT, s); setSprt(s); setXY0(s, x - mx, y - my); setWH(s, w, h); setUV0(s, u, v); s->clut = clut; setRGB0(s, r, g, b); setShadeTex(s, cru); setSemiTrans(s, semi); poe(o, pri, s); NOVA(DR_TPAGE, m); setDrawTPage(m, 0, 0, tp); poe(o, pri, m); return;
    }
    if (at & GsROTOFF) rot = 0, sx = sx < 0 ? -4096 : 4096, sy = sy < 0 ? -4096 : 4096;
    int c = rcos(rot / 360), s = rsin(rot / 360), i, px[4], py[4], u1 = u + w, v1 = v + h; for (i = 0; i < 4; i++) { long a = ((i & 1 ? w : 0) - mx) * sx >> 12, d = ((i >> 1 ? h : 0) - my) * sy >> 12; px[i] = x + ((a * c - d * s) >> 12); py[i] = y + ((a * s + d * c) >> 12); }
    NOVA(POLY_FT4, p); setPolyFT4(p); setXY4(p, px[0], py[0], px[1], py[1], px[2], py[2], px[3], py[3]); if (u1 > 255) u1 = 255; if (v1 > 255) v1 = 255; if (esp & 1) { i = u; u = u1 - 1; u1 = i - 1 < 0 ? 0 : i - 1; } if (esp & 2) { i = v; v = v1 - 1; v1 = i - 1 < 0 ? 0 : i - 1; }
    setUV4(p, u, v, u1, v, u, v1, u1, v1); p->tpage = tp; p->clut = clut; setRGB0(p, r, g, b); setShadeTex(p, cru); setSemiTrans(p, semi); poe(o, pri, p);
}
void GsSortSprite(GsSPRITE *s, GsOT *o, int pri) { figura(s->attribute, s->x, s->y, s->w, s->h, s->tpage, s->u, s->v, getClut(s->cx, s->cy), s->r, s->g, s->b, s->mx, s->my, s->scalex, s->scaley, s->rotate, 0, o, pri); }
void GsSortFastSprite(GsSPRITE *s, GsOT *o, int pri) { figura(s->attribute | GsROTOFF, s->x, s->y, s->w, s->h, s->tpage, s->u, s->v, getClut(s->cx, s->cy), s->r, s->g, s->b, 0, 0, 4096, 4096, 0, 0, o, pri); }
void GsSortFlipSprite(GsSPRITE *s, GsOT *o, int pri) { figura(s->attribute, s->x, s->y, s->w, s->h, s->tpage, s->u, s->v, getClut(s->cx, s->cy), s->r, s->g, s->b, s->mx, s->my, s->scalex, s->scaley, s->rotate, (s->attribute >> 22 & 1) << 1 | (s->attribute >> 23 & 1), o, pri); }
/* cenario de ladrilhos: so os que aparecem */
static void fundo(GsBG *b, GsOT *o, int pri, int reto) {
    GsMAP *m = b->map; int cw = m->cellw, ch = m->cellh, W = cw * m->ncellw, H = ch * m->ncellh, i, j; if (b->attribute & GsDOFF || !W || !H) return; int gira = !reto && !(b->attribute & GsROTOFF) && (b->rotate || b->scalex != 4096 || b->scaley != 4096), ox = ((b->scrollx % W) + W) % W, oy = ((b->scrolly % H) + H) % H;
    for (j = -(oy % ch); j < b->h; j += ch) for (i = -(ox % cw); i < b->w; i += cw) {
        int k = m->index[(((oy + j) / ch) % m->ncellh) * m->ncellw + ((ox + i) / cw) % m->ncellw]; if (k == 0xFFFF) continue; GsCELL *c = &m->base[k]; int a = i < 0 ? -i : 0, d = j < 0 ? -j : 0, w = cw - a, h = ch - d; if (i + a + w > b->w) w = b->w - i - a; if (j + d + h > b->h) h = b->h - j - d;
        int esp = (c->flag & 1) << 1 | (c->flag >> 1 & 1);      /* bit 0 = de cabeca para baixo, bit 1 = de lado */
         figura(b->attribute | (gira ? 0 : GsROTOFF), gira ? b->x + b->mx : b->x + i + a, gira ? b->y + b->my : b->y + j + d, w, h, c->tpage, c->u + (esp & 1 ? cw - a - w : a), c->v + (esp & 2 ? ch - d - h : d), c->cba, b->r, b->g, b->b, gira ? b->mx - i - a : 0, gira ? b->my - j - d : 0, b->scalex, b->scaley, b->rotate, esp, o, pri);
    }
}
void GsSortBg(GsBG *b, GsOT *o, int pri) { fundo(b, o, pri, 0); }
void GsSortFastBg(GsBG *b, GsOT *o, PACKET *p, int d) { fundo(b, o, d, 1); }
void GsInitFixBg16(GsBG *b, u_long *w) {}
void GsSortFixBg16(GsBG *b, u_long *w, GsOT *o, int pri) { fundo(b, o, pri, 1); }
static void mistura(u_long at, GsOT *o, int pri) { if (!(at & GsAON)) return; NOVA(DR_TPAGE, m); setDrawTPage(m, 0, 0, (at >> 28 & 3) << 5); poe(o, pri, m); }
void GsSortBoxFill(GsBOXF *b, GsOT *o, int pri) { if (b->attribute & GsDOFF) return; NOVA(TILE, t); setTile(t); setXY0(t, b->x, b->y); setWH(t, b->w, b->h); setRGB0(t, b->r, b->g, b->b); setSemiTrans(t, b->attribute >> 30 & 1); poe(o, pri, t); mistura(b->attribute, o, pri); }
void GsSortLine(GsLINE *l, GsOT *o, int pri) { if (l->attribute & GsDOFF) return; NOVA(LINE_F2, t); setLineF2(t); setXY2(t, l->x0, l->y0, l->x1, l->y1); setRGB0(t, l->r, l->g, l->b); setSemiTrans(t, l->attribute >> 30 & 1); poe(o, pri, t); mistura(l->attribute, o, pri); }
void GsSortGLine(GsGLINE *l, GsOT *o, int pri) { if (l->attribute & GsDOFF) return; NOVA(LINE_G2, t); setLineG2(t); setXY2(t, l->x0, l->y0, l->x1, l->y1); setRGB0(t, l->r0, l->g0, l->b0); setRGB1(t, l->r1, l->g1, l->b1); setSemiTrans(t, l->attribute >> 30 & 1); poe(o, pri, t); mistura(l->attribute, o, pri); }
void GsSortPoly(void *p, GsOT *o, int pri) { int n = getlen(p) * 4 + 4; memcpy(s_p, p, n); poe(o, pri, s_p); s_p += n; }
static long s_v0; void GsInitVcount(void) { s_v0 = VSync(-1); } void GsClearVcount(void) { s_v0 = VSync(-1); } long GsGetVcount(void) { return (VSync(-1) - s_v0) * 263; }
