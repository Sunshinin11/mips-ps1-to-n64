/* as bibliotecas que nao tem o original para comparar: contas que tem de fechar. A tela, o mixer, o cartao e o disco sao de mentira; o codigo do kit e o de verdade.
 * Compila para MIPS big-endian e roda no qemu-mips (sh testes/roda.sh). */
#include <libdragon.h>
#include <string.h>
#include "psyq_gte.h"
#include "psyq_gpu.h"
#include "psyq_gs.h"
#include "psyq_divide.h"
#include "tela64.h"
#include "som64.h"
#include "libspu.h"
#include "libsnd.h"
#include "libcd.h"
#include "libmcrd.h"
#include "libds.h"
#include "libc64.h"
#include "cartao64.h"
#include "disco64.h"
static int ruins, feitos; static void ve(int ok, const char *o) { feitos++; if (!ok) { ruins++; printf("FALHOU: %s\n", o); } }
/* ---- tela de mentira: guarda a lista */
struct Tela64Info tela64_info; void (*tela64_ocioso)(void); static int s_prims, s_cod[256]; static uint32_t s_xy[4];
void tela64_init(void) {} void tela64_ambiente(const Ambiente *a) {} void tela64_mostra(const Ret *d) {} void tela64_vsync(void) {} void tela64_apaga(bool s) {} void tela64_conserva(bool s) {} void tela64_espera(void) {} void tela64_z(surface_t *(*z)(void)) {}
void tela64_carrega(const Ret *r, const void *d, TmModo m) {} void tela64_guarda(const Ret *r, void *d, TmModo m) {} void tela64_move(const Ret *r, int x, int y) {} void tela64_pinta(const Ret *r, uint8_t a, uint8_t b, uint8_t c) {}
void tela64_lista(const uint32_t *o) { s_prims = 0; memset(s_cod, 0, sizeof s_cod); for (int i = 0; i < 100000; i++) { if (getlen(o)) { s_prims++; s_cod[getcode(o)]++; if (getcode(o) >> 5 == 1) s_xy[0] = o[2]; } if (isendprim(o)) return; o = (const uint32_t *)(uintptr_t)(*o & 0xFFFFFF); }     /* aqui a memoria comeca em 0, nao em 0x80000000 */ ruins++; printf("FALHOU: lista sem fim\n"); }
/* ---- cartao de mentira */
static struct { char n[24]; uint8_t *d; int t; } C[16]; static int s_ha = 1;
int cartao_estado(int p) { return p || !s_ha ? CARTAO_SEM : CARTAO_OK; }
static int acha(const char *n) { for (int i = 0; i < 16; i++) if (C[i].d && !strcmp(C[i].n, n)) return i; return -1; }
int cartao_grava(int p, const char *n, const void *d, int t) { if (cartao_estado(p)) return CARTAO_SEM; int i = acha(n); if (i < 0) for (i = 0; C[i].d; i++) {} free(C[i].d); C[i].d = malloc(t); memcpy(C[i].d, d, t); C[i].t = t; strcpy(C[i].n, n); return 0; }
int cartao_le(int p, const char *n, void *d, int m) { if (cartao_estado(p)) return CARTAO_SEM; int i = acha(n); if (i < 0) return CARTAO_NAO_HA; memcpy(d, C[i].d, C[i].t); return C[i].t; }
int cartao_apaga(int p, const char *n) { int i = acha(n); if (i < 0) return CARTAO_NAO_HA; free(C[i].d); C[i].d = NULL; return 0; }
int cartao_lista(int p, CartaoSave *l, int m) { int k = 0; if (cartao_estado(p)) return CARTAO_SEM; for (int i = 0; i < 16 && k < m; i++) if (C[i].d) { strcpy(l[k].nome, C[i].n); l[k++].bytes = C[i].t; } return k; }
int cartao_formata(int p) { return 0; }
/* ---- mixer de mentira: so anota */
static uint8_t s_vab[32 + 2048 + 512]; static int s_est[24], s_ve[24], s_vd[24], s_notas; static float s_tom[24];
bool som_banco_usado(int b) { return !b; } uint8_t *som_banco_dados(int b) { return b ? NULL : s_vab; } void som_banco_volume(int b, int v) { s_vab[24] = v; } void som_mudo(bool m) {} int som_banco_abre(int b, const void *v) { return 0; } void som_banco_fecha(int b) {} void tela64_mostra24(const Ret *d) {} int som_banco_falta(int b) { return 0; } void som_banco_corpo(int b, const void *d, int n) {}
int som_toca(int v, int b, int p, int t, int n, int f, int e, int d) { s_notas++; if (v < 0) for (v = 0; v < 23 && s_est[v]; v++) {} s_est[v] = 1; s_ve[v] = e; s_vd[v] = d; return v; }
int som_toca_nota(int v, int b, int p, int t, int n, int f, float vol, int pan) { return som_toca(v, b, p, t, n, f, vol * 127, vol * 127); }
void som_volume(int v, int e, int d) { s_ve[v] = e; s_vd[v] = d; } void som_volume_direto(int v, int e, int d) { s_ve[v] = e >> 7; s_vd[v] = d >> 7; } void som_solta(uint32_t m) { for (int v = 0; v < 24; v++) if (m >> v & 1) s_est[v] = 0; } void som_corta(int v) { s_est[v] = 0; } int som_estado(int v) { return s_est[v]; } int som_envelope(int v) { return s_est[v] ? 0x7FFF : 0; }
void som_queda(uint32_t m, int t) {} void som_mono(bool s) {} void som_mestre(float v) {} void som_ajusta(int v, int b, int p, int t, float x, int y, float e, float d) {} void som_dobra(int v, float s) { s_tom[v] = s; } void som_volume_programa(int b, int p, int v) {} void som_eco_forca(float e, float d) {} bool som_eco(int m, float e, float d) { return true; } void som_eco_vozes(uint32_t m, bool s) {}
const uint8_t *som_tom_dados(int b, int p, int t) { return b || p || t >= 2 ? NULL : s_vab + 32 + 2048 + t * 32; } int som_tons(int b, int p, int t, int *a, int *c) { const uint8_t *d = som_tom_dados(b, p, t); if (!d) return 0; *a = d[6]; *c = d[7]; return 1; }
void som_ram(uint32_t e, const void *d, int n) {} int som_amostra(uint32_t e) { return 0; } int som_toca_direto(int v, int a, int p, int e, int d, uint16_t x, uint16_t y) { s_est[v] = 1; return v; } int som_toca_ruido(int v, int r, int e, int d, uint16_t x, uint16_t y) { s_est[v] = 1; return v; } void som_ruido_relogio(int r) {} void som_tom(int v, int p) {} void som_adsr(int v, uint16_t a, uint16_t b) {} void som_passo(int n) {} void som_enche(void) {} void som_init(const SomCfg *c) {}
extern void seq_passo(int q), snd64_passo(int n); __attribute__((weak)) void cd64_volume(float e, float d) {}
/* ---- disco de mentira: um filme de 5 quadros, 3 setores de imagem e 1 de som cada, do setor 1000 em diante */
void (*disco_espera)(void); const DiscoArq *disco_no_setor(uint32_t l) { return NULL; } const DiscoArq *disco_acha(const char *n) { return NULL; } int disco_le(const DiscoArq *a, void *d, uint32_t p, uint32_t n) { return 0; } void *disco_carrega(const char *n, int *t) { return NULL; }
static void e16(uint8_t *p, int v) { p[0] = v; p[1] = v >> 8; } static void e32(uint8_t *p, uint32_t v) { e16(p, v); e16(p + 2, v >> 16); }
int disco_setores(uint32_t l, int n, void *d) { uint8_t *b = d; memset(b, 0, 2048); int k = (int)l - 1000; if (k < 0 || k >= 20) return 0; if (k % 4 == 3) return 1; e16(b, 0x160); e16(b + 2, 0x8001); e16(b + 4, k % 4); e16(b + 6, 3); e32(b + 8, k / 4 + 1); e32(b + 12, 6000); e16(b + 16, 320); e16(b + 18, 240); memset(b + 32, k, 2016); return 1; }
int cd64_video(void) { return -1; } CdlLOC *CdIntToPos(int i, CdlLOC *p) { i += 150; p->second = (i / 75 % 60) / 10 << 4 | i / 75 % 60 % 10; return p; }
static int s_lendo = -1; int ds64_video(void) { return s_lendo; }
/* ================================================================ */
static void contas(void) {
    SVECTOR r = { 300, -700, 1500 }; MATRIX a, b, c; int i, d = 0, k; SetGeomOffset(0, 0); InitGeom();
    static const struct { MATRIX *(*f)(SVECTOR *, MATRIX *); int o[3]; const char *n; } T[] = { { RotMatrix, { 0, 1, 2 }, "RotMatrix" }, { RotMatrixZYX, { 2, 1, 0 }, "RotMatrixZYX" }, { RotMatrixYXZ, { 1, 0, 2 }, "RotMatrixYXZ" }, { RotMatrixXZY, { 0, 2, 1 }, "RotMatrixXZY" }, { RotMatrixYZX, { 1, 2, 0 }, "RotMatrixYZX" }, { RotMatrixZXY, { 2, 0, 1 }, "RotMatrixZXY" } };
    for (k = 0; k < 6; k++) { a = GsIDMATRIX; for (i = 0; i < 3; i++) { b = GsIDMATRIX; (T[k].o[i] == 0 ? RotMatrixX : T[k].o[i] == 1 ? RotMatrixY : RotMatrixZ)(T[k].o[i] == 0 ? r.vx : T[k].o[i] == 1 ? r.vy : r.vz, &b); MulMatrix(&a, &b); } T[k].f(&r, &c); d = 0; for (i = 0; i < 9; i++) { int x = abs(a.m[i / 3][i % 3] - c.m[i / 3][i % 3]); if (x > d) d = x; } if (d > 6) printf("  %s: %d\n", T[k].n, d); ve(d <= 6, "ordem dos giros"); }
    /* girar e deslocar: os dois caminhos dao o mesmo ponto */
    MATRIX m; RotMatrix(&r, &m); m.t[0] = 50; m.t[1] = -20; m.t[2] = 900; SetRotMatrix(&m); SetTransMatrix(&m); SetGeomScreen(300); SVECTOR v = { 100, 60, -30 }, w = { 150, 40, 870 }; long s, s2, p, f, z = RotTransPers(&v, &s, &p, &f); RotTransPers_nom(&v); long q; ReadSXSYfifo(&q, &q, &s2); ve(s == s2 && z > 0, "RotTransPers_nom");
    long t[2]; TransRotPers(&v, &t[0], &p, &f); m.t[0] = m.t[1] = m.t[2] = 0; SetTransMatrix(&m); RotTransPers(&w, &t[1], &p, &f); ve(t[0] == t[1], "TransRotPers"); SVECTOR u = { 3, -5, 7 }; VECTOR qd; SquareSL0(&u, &qd); ve(qd.vx == 9 && qd.vy == 25 && qd.vz == 49, "SquareSL0");
}
static uint8_t s_tmd[1024]; static PACKET s_pk[2][65536]; static GsOT_TAG s_tg[2][1 << 8];
static void gs(void) {
    GsInitGraph(320, 240, GsNONINTER | GsOFSGPU, 0, 0); GsDefDispBuff(0, 0, 0, 240); GsInit3D(); GsSetProjection(300);
    GsRVIEW2 o = { 0, 0, -1000, 0, 0, 0, 0, NULL }; GsSetRefView2(&o); ve(!memcmp(GsWSMATRIX.m, GsIDMATRIX.m, 18) && GsWSMATRIX.t[2] == 1000 && !GsWSMATRIX.t[0], "camera de frente");
    int i, d = 0; for (i = 0; i < 500; i++) { GsRVIEW2 c = { rand() % 8000 - 4000, rand() % 8000 - 4000, rand() % 8000 - 4000, rand() % 2000, rand() % 2000, rand() % 2000, (rand() % 360) * 4096, NULL }; GsSetRefView2(&c); MATRIX *m = &GsWSMATRIX; long x[3]; for (int k = 0; k < 3; k++) x[k] = ((m->m[k][0] * c.vrx + m->m[k][1] * c.vry + m->m[k][2] * c.vrz) >> 12) + m->t[k]; if (labs(x[0]) > 3 || labs(x[1]) > 3 || x[2] <= 0) d++; } ve(!d, "o alvo da camera fica no centro");
    GsCOORDINATE2 pai, filho; GsInitCoordinate2(WORLD, &pai); GsInitCoordinate2(&pai, &filho); pai.coord.t[0] = 100; RotMatrixZ(1024, &pai.coord); filho.coord.t[0] = 50; MATRIX lw; GsGetLw(&filho, &lw); ve(lw.t[0] == 100 && lw.t[1] == 50, "coordenada em arvore");
    o.super = &filho; o.vpz = 0; o.vrz = 10; GsSetRefView2(&o); MATRIX ls; GsGetLs(&filho, &ls); ve(labs(ls.t[0]) < 2 && labs(ls.t[1]) < 2 && labs(ls.t[2]) < 2 && ls.m[0][0] > 4090, "camera presa ao objeto"); o.super = NULL; o.vpz = -1000; o.vrz = 0; GsSetRefView2(&o);
    /* um cubo TMD com luz, uma face de cada tipo */
    uint8_t *b = s_tmd; e32(b, 0x41); e32(b + 8, 1); uint8_t *t = b + 12, *V = t + 28, *N = V + 64, *P = N + 8; e32(t, 28); e32(t + 4, 8); e32(t + 8, 28 + 64); e32(t + 12, 1); e32(t + 16, 28 + 72); e32(t + 20, 6); for (i = 0; i < 8; i++) { e16(V + i * 8, i & 1 ? 100 : -100); e16(V + i * 8 + 2, i & 2 ? 100 : -100); e16(V + i * 8 + 4, i & 4 ? 100 : -100); } e16(N + 4, -4096);
    static const uint8_t face[6][4] = { { 0, 1, 2, 3 }, { 5, 4, 7, 6 }, { 1, 5, 3, 7 }, { 4, 0, 6, 2 }, { 4, 5, 0, 1 }, { 2, 3, 6, 7 } }; for (i = 0; i < 6; i++) { P[0] = 5; P[1] = 4; P[2] = 0; P[3] = 0x28; P[4] = 200; P[5] = 100; P[6] = 50; P[7] = 0x28; for (int k = 0; k < 4; k++) e16(P + 10 + k * 2, face[i][k]); P += 20; }
    GsDOBJ2 ob = { 0 }; GsLinkObject4((u_long)(b + 4), &ob, 0); GsF_LIGHT l = { 0, 0, 100, 255, 255, 255 }; GsSetFlatLight(0, &l); GsSetAmbient(0, 0, 0); GsOT ot = { 8, s_tg[0] }; GsClearOt(0, 0, &ot); GsSetWorkBase(s_pk[0]); GsGetLs(WORLD, &ls); GsSetLsMatrix(&ls); GsSetLightMatrix(&ls); GsSortObject4(&ob, &ot, 2, 0); GsDrawOt(&ot);
    ve(s_prims == 1 && s_cod[0x28] == 1, "cubo de frente mostra uma face"); POLY_F4 *f = (POLY_F4 *)s_pk[0]; ve(f->x0 == -34 && f->x1 == 33 && f->y2 == 33 && f->r0 >= 196 && f->r0 <= 200 && f->g0 >= 98 && f->g0 <= 100, "lugar e cor da face"); if (ruins) printf("  prims %d x0 %d x1 %d y2 %d cor %d %d %d\n", s_prims, f->x0, f->x1, f->y2, f->r0, f->g0, f->b0);
    GsCOORDINATE2 g; GsInitCoordinate2(WORLD, &g); SVECTOR r = { 512, 512, 0 }; RotMatrix(&r, &g.coord); GsGetLs(&g, &ls); GsSetLsMatrix(&ls); GsClearOt(0, 0, &ot); GsSetWorkBase(s_pk[0]); GsSortObject4(&ob, &ot, 2, 0); GsDrawOt(&ot); ve(s_prims == 3, "cubo virado mostra tres faces");
    /* sprites, cenario e lista dentro de lista */
    GsSPRITE sp = { 0, 10, 20, 16, 16, 5, 0, 0, 0, 480, 128, 128, 128, 8, 8, 4096, 4096, 0 }; GsOT o2 = { 8, s_tg[1] }; GsClearOt(0, 7, &o2); GsClearOt(0, 0, &ot); GsSetWorkBase(s_pk[1]); GsSortSprite(&sp, &o2, 3); SPRT *q = (SPRT *)s_pk[1]; ve(q->x0 == 2 && q->y0 == 12 && q->w == 16, "sprite reto: x, y e o lugar do centro"); PACKET *w = GsGetWorkBase(); sp.rotate = 90 * 4096; GsSortSprite(&sp, &o2, 3); POLY_FT4 *h = (POLY_FT4 *)w; ve(h->x0 == 18 && h->y0 == 12 && h->x3 == 2 && h->y3 == 28, "sprite girado 90 graus em volta do meio");
    GsBOXF bx = { 0, 0, 0, 5, 5, 1, 2, 3 }; GsSortBoxFill(&bx, &ot, 7); GsSortOt(&o2, &ot); GsDrawOt(&ot); ve(s_prims == 4 && s_cod[0x64] == 1 && s_cod[0x2C] == 1 && s_cod[0x60] == 1, "lista dentro da lista");
    static GsCELL ce[2] = { { 0, 0, 0, 0, 0 }, { 16, 0, 0, 1, 0 } }; static u_short ix[4] = { 0, 1, 0xFFFF, 0 }; GsMAP mp = { 16, 16, 2, 2, ce, ix }; GsBG bg = { 0, 0, 0, 32, 32, 8, 0, 128, 128, 128, &mp, 0, 0, 4096, 4096, 0 }; GsClearOt(0, 0, &ot); GsSetWorkBase(s_pk[1]); GsSortFastBg(&bg, &ot, 0, 1); GsDrawOt(&ot); ve(s_cod[0x64] == 3 && s_cod[0x2C] == 1, "cenario rolado: um ladrilho espelhado e dois vazios"); for (PACKET *k = s_pk[1]; k < GsGetWorkBase(); k += (getlen(k) & 31) * 4 + 4) if (getcode(k) == 0x2C) { POLY_FT4 *y = (POLY_FT4 *)k; ve(y->u0 == 16 && y->v0 == 15 && y->v2 == 0 && y->x0 == 8, "GsCELL bit 0 vira de cabeca para baixo"); }
    /* dividir um quadrado em 2^n por 2^n */
    SVECTOR v[4] = { { -100, -100, 0 }, { 100, -100, 0 }, { -100, 100, 0 }, { 100, 100, 0 } }; CVECTOR c = { 9, 9, 9, 0x28 }; DIVPOLYGON4 dv = { 0 }; dv.ndiv = 2; dv.pih = 320; dv.piv = 240; dv.ot = (u_long *)&s_tg[0][5]; GsGetLs(WORLD, &ls); GsSetLsMatrix(&ls); SetGeomOffset(160, 120); GsClearOt(0, 0, &ot); u_long *e = DivideF4(&v[0], &v[1], &v[2], &v[3], &c, (POLY_F4 *)s_pk[0], (u_long *)&s_tg[0][5], &dv); GsDrawOt(&ot); ve(s_prims == 16 && e == (u_long *)((POLY_F4 *)s_pk[0] + 16), "DivideF4 em 16"); if (s_prims != 16) printf("  %d\n", s_prims);
}
static void cartao(void) {
    static uint8_t a[8192], b[8192]; long c, r; int i; for (i = 0; i < 8192; i++) a[i] = i * 7; MemCardInit(1); ve(MemCardSync(0, &c, &r) == -1, "nada pedido"); MemCardExist(0); ve(MemCardSync(0, &c, &r) == 1 && c == McFuncExist && r == McErrNewCard, "cartao novo"); MemCardAccept(0); MemCardSync(0, &c, &r); ve(r == McErrNone, "aceito"); MemCardExist(0); MemCardSync(0, &c, &r); ve(r == McErrNone, "ja conhecido");
    ve(MemCardCreateFile(0, "BASLUS-00001A", 1) == McErrNone && MemCardCreateFile(0, "BASLUS-00001A", 1) == McErrAlreadyExist, "criar"); MemCardWriteFile(0, "BASLUS-00001A", (u_long *)a, 0, 8192); MemCardSync(0, &c, &r); ve(!r, "gravar"); MemCardReadFile(0, "BASLUS-00001A", (u_long *)b, 128, 4096); MemCardSync(0, &c, &r); ve(!r && !memcmp(b, a + 128, 4096), "ler um pedaco");
    ve(!MemCardOpen(0, "BASLUS-00001A", 3), "abrir"); a[300] = 1; MemCardWriteData((u_long *)(a + 256), 256, 128); MemCardClose(); MemCardReadFile(0, "BASLUS-00001A", (u_long *)b, 0, 8192); ve(!memcmp(a, b, 8192), "gravar parte de arquivo aberto"); struct DIRENTRY d[4]; long n; MemCardGetDirentry(0, "BASLUS*", d, &n, 0, 4); ve(n == 1 && d[0].size == 8192, "listar"); MemCardReadFile(0, "NAOHA", (u_long *)b, 0, 128); MemCardSync(0, &c, &r); ve(r == McErrFileNotExist, "arquivo que nao ha"); ve(!MemCardDeleteFile(0, "BASLUS-00001A"), "apagar"); s_ha = 0; MemCardExist(0); MemCardSync(0, &c, &r); ve(r == McErrCardNotExist, "tirou o cartao"); s_ha = 1;
}
static void video(void) {
    static uint8_t an[12 * 2016]; u_long *d, *h; StSetRing((u_long *)an, 12); StSetStream(0, 1, 0xFFFFFFFF, 0, 0); s_lendo = 1000; int q = 0, ok = 1; uint32_t t = get_ticks_ms();
    while (q < 5 && get_ticks_ms() - t < 3000) { if (StGetNext(&d, &h)) { struct timespec e = { 0, 2000000 }; nanosleep(&e, NULL); continue; } StHEADER *s = (StHEADER *)h; if (s->frameCount != q + 1 || s->width != 320 || s->height != 240) ok = 0; for (int k = 0; k < 3; k++) if (((uint8_t *)d)[k * 2016 + 5] != q * 4 + k) ok = 0; StFreeRing(d); q++; } ve(q == 5 && ok, "cinco quadros de video em ordem");
}
static void memoria(void) {
    static uint8_t m[65536]; void *p[64] = { 0 }; int t[64], i, k, ruim = 0; InitHeap3((void *)m, sizeof m); for (i = 0; i < 20000; i++) { k = rand() % 64; if (p[k]) { for (int j = 0; j < t[k]; j++) if (((uint8_t *)p[k])[j] != k) ruim = 1; free3(p[k]); p[k] = NULL; } else { t[k] = rand() % 1500; p[k] = malloc3(t[k]); if (p[k]) memset(p[k], k, t[k]); } } for (k = 0; k < 64; k++) free3(p[k]); ve(!ruim && malloc3(65000), "malloc3: 20 mil pedidos, e a memoria volta inteira");
    ps1_srand(1); ve(ps1_rand() == 16838 && ps1_rand() == 5758, "o sorteio do PS1"); static char r[8 * 33]; long e[32]; SpuInitMalloc(32, r); ruim = 0; for (i = 0; i < 32; i++) e[i] = -1; for (i = 0; i < 5000; i++) { k = rand() % 32; if (e[k] >= 0) SpuFree(e[k]), e[k] = -1; else e[k] = SpuMalloc(t[k] = rand() % 30000 + 1); for (int j = 0; j < 32; j++) if (j != k && e[j] >= 0 && e[k] >= 0 && e[k] < e[j] + t[j] && e[j] < e[k] + t[k]) ruim = 1; if (e[k] >= 0 && (e[k] < 0x1010 || e[k] + t[k] > 0x80000)) ruim = 1; } for (k = 0; k < 32; k++) if (e[k] >= 0) SpuFree(e[k]); ve(!ruim && SpuMalloc(0x80000 - 0x1010) == 0x1010, "SpuMalloc: sem sobrepor, e volta inteira"); SpuFree(0x1010); ve(SpuMallocWithStartAddr(0x20000, 4096) == 0x20000 && SpuMallocWithStartAddr(0x20800, 64) == -1, "SpuMallocWithStartAddr");
}
static void som(void) {
    int i; memcpy(s_vab, "pBAV", 4); e32(s_vab + 4, 7); s_vab[24] = 100; e16(s_vab + 18, 1); e16(s_vab + 20, 2); s_vab[32] = 2; s_vab[33] = 90; for (i = 0; i < 2; i++) { uint8_t *d = s_vab + 32 + 2048 + i * 32; d[2] = 100; d[3] = 64; d[4] = 60; d[6] = i ? 61 : 0; d[7] = i ? 127 : 60; d[12] = 2; d[13] = 12; e16(d + 16, 0x80FF); e16(d + 22, i + 1); }
    VabHdr h; ve(!SsUtGetVabHdr(0, &h) && h.ver == 7 && h.ts == 2 && h.mvol == 100, "SsUtGetVabHdr"); VagAtr g; ve(!SsUtGetVagAtr(0, 0, 1, &g) && g.min == 61 && g.adsr1 == 0x80FF && g.vag == 2, "SsUtGetVagAtr"); g.adsr1 = 0x1234; SsUtSetVagAtr(0, 0, 1, &g); g.adsr1 = 0; SsUtGetVagAtr(0, 0, 1, &g); ve(g.adsr1 == 0x1234, "SsUtSetVagAtr");
    ve(SsPitchFromNote(60, 0, 60, 0) == 4096 && SsPitchFromNote(72, 0, 60, 0) == 8192 && SsPitchFromNote(48, 0, 60, 0) == 2048, "SsPitchFromNote"); long m = SsVoKeyOn(0, 64 << 8, 100, 100); ve(m && !(m & (m - 1)), "SsVoKeyOn escolhe um tom"); int v = __builtin_ctz(m); SsUtPitchBend(v, 0, 0, 64, 127); ve(s_tom[v] == 12, "SsUtPitchBend"); SsUtSetVVol(v, 0, 0); SsUtAutoVol(v, 0, 100, 50); snd64_passo(25); ve(s_ve[v] == 50, "SsUtAutoVol na metade"); snd64_passo(40); ve(s_ve[v] == 100, "SsUtAutoVol no fim"); ve(SsVoKeyOff(0, 64 << 8) == m && !s_est[v], "SsVoKeyOff");
    SpuVoiceAttr a = { .voice = 1 << 5, .mask = SPU_VOICE_VOLL | SPU_VOICE_PITCH, .volume = { 0x1000, 0 }, .pitch = 0x800 }, b = { .voice = 1 << 5 }; SpuSetVoiceAttr(&a); SpuGetVoiceAttr(&b); ve(b.volume.left == 0x1000 && b.pitch == 0x800, "SpuGetVoiceAttr"); SpuSetVoiceARAttr(5, 10, 5); uint16_t x; long y; SpuGetVoiceARAttr(5, &x, &y); ve(x == 10 && y == 5, "SpuSetVoiceARAttr");
    /* SEQ: 480 por seminima, 120 bpm, uma nota por seminima, 8 notas = 4 segundos */
    static uint8_t s[128]; uint8_t *p = s; memcpy(p, "pQES", 4); p[7] = 1; p[8] = 1; p[9] = 0xE0; p[10] = 0x07; p[11] = 0xA1; p[12] = 0x20; p[13] = 4; p[14] = 2; p += 15; *p++ = 0; *p++ = 0xC0; *p++ = 0; *p++ = 0; *p++ = 0xB0; *p++ = 7; *p++ = 127; for (i = 0; i < 8; i++) { *p++ = 0; *p++ = 0x90; *p++ = 60; *p++ = 100; *p++ = 0x83; *p++ = 0x60; *p++ = 0x90; *p++ = 60; *p++ = 0; } *p++ = 0; *p++ = 0xFF; *p++ = 0x2F; *p++ = 0;
    int q = SsSeqOpen((void *)s, 0); s_notas = 0; SsSeqPlay(q, SSPLAY_PLAY, 1); for (i = 0; i < 118; i++) seq_passo(1); ve(s_notas == 4, "SEQ a 120 por minuto: 4 notas em 2 segundos"); if (s_notas != 4) printf("  %d\n", s_notas); SsSetTempo(q, 0, 240); s_notas = 0; for (i = 0; i < 62; i++) seq_passo(1); ve(s_notas == 4 && !seq_tocando(q), "SsSetTempo dobra"); if (s_notas != 4) printf("  %d\n", s_notas);
    int o = SsSeqOpen((void *)s, 0); SsSeqSetNext(q, o); SsSeqPlay(q, SSPLAY_PLAY, 1); for (i = 0; i < 245; i++) seq_passo(1); ve(!seq_tocando(q) && seq_tocando(o), "SsSeqSetNext"); SsSeqStop(o); SsSeqSetNext(q, -1); SsSeqPlay(q, SSPLAY_PLAY, 1); SsChannelMute(q, 0, 1); s_notas = 0; for (i = 0; i < 100; i++) seq_passo(1); ve(!s_notas && seq_tocando(q), "SsChannelMute");
}
int main(void) { contas(); gs(); cartao(); video(); memoria(); som(); printf("bibliotecas: %s (%d conferencias, %d ruins)\n", ruins ? "ERRO" : "certo", feitos, ruins); return ruins; }
