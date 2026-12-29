/* libgpu do PS1 sobre tela64. Ver psyq_gpu.h */
#include <libdragon.h>
#include <string.h>
#include <stdarg.h>
#include <stdlib.h>
#define PSYQ_GPU_C
#include "psyq_gpu.h"
#include "tela64.h"
#define FRACA __attribute__((weak))
FRACA void bios64_passo(void) {}         /* sistema/bios64.c: contadores do PS1 */
static DRAWENV s_env; static DISPENV s_disp; int (*psyq_gpu_modo)(const void *p); static bool s_pronto;
static int modo(const void *p) { return psyq_gpu_modo ? psyq_gpu_modo(p) : TM_DISCO; }
#ifdef KIT_LOGO
#include "logo64.h"
#else
#define logo64()
#endif
int ResetGraph(int m) { if (!s_pronto) { s_pronto = true; logo64(); tela64_init(); tela64_apaga(true); } return 0; }
int SetGraphDebug(int n) { return 0; }
void SetDispMask(int m) { tela64_apaga(!m); }
static void (*s_dcb)(void);
int DrawSync(int m) { if (!m) tela64_espera(); return 0; }
int LoadImage(RECT *r, u_long *p) { tela64_carrega((Ret *)r, p, modo(p)); return 0; }
int StoreImage(RECT *r, u_long *p) { tela64_guarda((Ret *)r, p, modo(p)); return 0; }
int LoadImage16(RECT *r, u_short *p) { tela64_carrega((Ret *)r, p, TM_VALOR); return 0; }
int StoreImage16(RECT *r, u_short *p) { tela64_guarda((Ret *)r, p, TM_VALOR); return 0; }
int MoveImage(RECT *r, int x, int y) { tela64_move((Ret *)r, x, y); return 0; }
int ClearImage(RECT *r, u_char a, u_char b, u_char c) { tela64_pinta((Ret *)r, a, b, c); return 0; }
int ClearImage2(RECT *r, u_char a, u_char b, u_char c) { return ClearImage(r, a, b, c); }
u_short GetTPage(int tp, int abr, int x, int y) { return getTPage(tp, abr, x, y); }
u_short GetClut(int x, int y) { return getClut(x, y); }
u_short LoadTPage(u_long *p, int tp, int abr, int x, int y, int w, int h) { RECT r = { x, y, tp == 0 ? w / 4 : tp == 1 ? w / 2 : w, h }; LoadImage(&r, p); return getTPage(tp, abr, x, y); }
u_short LoadClut(u_long *p, int x, int y) { RECT r = { x, y, 256, 1 }; LoadImage(&r, p); return getClut(x, y); }
u_short LoadClut2(u_long *p, int x, int y) { RECT r = { x, y, 16, 1 }; LoadImage(&r, p); return getClut(x, y); }
u_long *ClearOTag(u_long *ot, int n) { for (int i = 0; i < n - 1; i++) ot[i] = (u_long)&ot[i + 1] & 0xFFFFFF; ot[n - 1] = 0xFFFFFF; return ot; }
u_long *ClearOTagR(u_long *ot, int n) { for (int i = n - 1; i > 0; i--) ot[i] = (u_long)&ot[i - 1] & 0xFFFFFF; ot[0] = 0xFFFFFF; return ot; }
void DrawOTag(u_long *p) { tela64_lista((const uint32_t *)p); if (s_dcb) s_dcb(); }      /* o aviso de fim sai aqui: a lista ja foi entregue ao RDP */
void DrawPrim(void *p) { u_long t = *(u_long *)p; termPrim(p); tela64_lista(p); *(u_long *)p = t; }
void DrawOTagEnv(u_long *p, DRAWENV *e) { PutDrawEnv(e); DrawOTag(p); }
DRAWENV *PutDrawEnv(DRAWENV *e) {
    s_env = *e; Ambiente a = { .ox = e->ofs[0], .oy = e->ofs[1], .pagina = e->tpage, .limpa = e->isbg, .r = e->r0, .g = e->g0, .b = e->b0 }; memcpy(&a.clip, &e->clip, 8); memcpy(&a.janela, &e->tw, 8);
    tela64_ambiente(&a); return e;
}
DRAWENV *GetDrawEnv(DRAWENV *e) { *e = s_env; return e; }
DISPENV *PutDispEnv(DISPENV *e) { s_disp = *e; if (e->isrgb24) tela64_mostra24((Ret *)&e->disp); else tela64_mostra((Ret *)&e->disp); return e; }
DISPENV *GetDispEnv(DISPENV *e) { *e = s_disp; return e; }
DRAWENV *SetDefDrawEnv(DRAWENV *e, int x, int y, int w, int h) { memset(e, 0, sizeof *e); setRECT(&e->clip, x, y, w, h); e->ofs[0] = x; e->ofs[1] = y; e->tpage = 10; e->dtd = 1; e->dfe = h <= 256; return e; }
DISPENV *SetDefDispEnv(DISPENV *e, int x, int y, int w, int h) { memset(e, 0, sizeof *e); setRECT(&e->disp, x, y, w, h); return e; }
/* pacotes de estado: levam o bit TELA64_ESTADO no tamanho */
static u_long janela(RECT *t) { return t && t->w && t->h ? 0xE2000000 | (~(t->w - 1) & 255) >> 3 | ((~(t->h - 1) & 255) >> 3) << 5 | (t->x & 255) >> 3 << 10 | (t->y & 255) >> 3 << 15 : 0xE2000000; }
static u_long pagina(int dfe, int dtd, int tp) { return 0xE1000000 | (dtd ? 0x200 : 0) | (dfe ? 0x400 : 0) | (tp & 0x9FF); }
static u_long ponta(int op, int x, int y) { return (u_long)op << 24 | (y & 1023) << 10 | (x & 1023); }
#define TAM(p, n) setlen(p, (n) | TELA64_ESTADO)
void SetDrawEnv(DR_ENV *d, DRAWENV *e) {
    u_long *c = d->code; int n = 6; c[0] = ponta(0xE3, e->clip.x, e->clip.y); c[1] = ponta(0xE4, e->clip.x + e->clip.w - 1, e->clip.y + e->clip.h - 1); c[2] = 0xE5000000 | (e->ofs[1] & 2047) << 11 | (e->ofs[0] & 2047); c[3] = pagina(e->dfe, e->dtd, e->tpage); c[4] = janela(&e->tw); c[5] = 0xE6000000;
    if (e->isbg) { c[6] = 0x02000000 | e->b0 << 16 | e->g0 << 8 | e->r0; c[7] = (u_long)e->clip.y << 16 | (e->clip.x & 0xFFFF); c[8] = (u_long)e->clip.h << 16 | (e->clip.w & 0xFFFF); n = 9; } TAM(d, n);
}
void SetDrawMode(DR_MODE *p, int dfe, int dtd, int tp, RECT *tw) { TAM(p, 2); p->code[0] = pagina(dfe, dtd, tp); p->code[1] = janela(tw); }
void SetTexWindow(DR_TWIN *p, RECT *tw) { TAM(p, 2); p->code[0] = janela(tw); p->code[1] = 0; }
void SetDrawArea(DR_AREA *p, RECT *r) { TAM(p, 2); p->code[0] = ponta(0xE3, r->x, r->y); p->code[1] = ponta(0xE4, r->x + r->w - 1, r->y + r->h - 1); }
void SetDrawOffset(DR_OFFSET *p, u_short *o) { TAM(p, 1); p->code[0] = 0xE5000000 | (o[1] & 2047) << 11 | (o[0] & 2047); }
void SetDrawTPage(DR_TPAGE *p, int dfe, int dtd, int tp) { TAM(p, 1); p->code[0] = pagina(dfe, dtd, tp); }
void SetDrawStp(DR_STP *p, int pbw) { TAM(p, 1); p->code[0] = 0xE6000000 | !!pbw; }
void SetDrawMove(DR_MOVE *p, RECT *r, int x, int y) { TAM(p, 4); p->code[0] = 0x80000000; p->code[1] = (u_long)r->y << 16 | (r->x & 0xFFFF); p->code[2] = (u_long)y << 16 | (x & 0xFFFF); p->code[3] = (u_long)r->h << 16 | (r->w & 0xFFFF); }
void SetDrawLoad(DR_LOAD *p, RECT *r) { TAM(p, 3 + (r->w * r->h + 1) / 2); p->code[0] = 0xA0000000; p->code[1] = (u_long)r->y << 16 | (r->x & 0xFFFF); p->code[2] = (u_long)r->h << 16 | (r->w & 0xFFFF); }
void SetDrawNativo(DR_NATIVO *p, void (*f)(void *), void *arg) { TAM(p, 3); p->code[0] = 0xB0000000; p->code[1] = (u_long)f; p->code[2] = (u_long)arg; }
void AddPrim(void *ot, void *p) { addPrim(ot, p); }
void AddPrims(void *ot, void *a, void *b) { addPrims(ot, a, b); }
void CatPrim(void *a, void *b) { catPrim(a, b); }
void TermPrim(void *p) { termPrim(p); }
void *NextPrim(void *p) { return nextPrim(p); }
int IsEndPrim(void *p) { return isendprim(p); }
int MargePrim(void *a, void *b) { int n = getlen(a) + getlen(b) + 1; if (n > 16 || ((getlen(a) ^ getlen(b)) & TELA64_ESTADO)) return -1; setlen(a, n); *(u_long *)b = 0; return 0; }
void SetSemiTrans(void *p, int a) { setSemiTrans(p, a); }
void SetShadeTex(void *p, int a) { setShadeTex(p, a); }
void SetPolyF3(POLY_F3 *p) { setPolyF3(p); }
void SetPolyF4(POLY_F4 *p) { setPolyF4(p); }
void SetPolyFT3(POLY_FT3 *p) { setPolyFT3(p); }
void SetPolyFT4(POLY_FT4 *p) { setPolyFT4(p); }
void SetPolyG3(POLY_G3 *p) { setPolyG3(p); }
void SetPolyG4(POLY_G4 *p) { setPolyG4(p); }
void SetPolyGT3(POLY_GT3 *p) { setPolyGT3(p); }
void SetPolyGT4(POLY_GT4 *p) { setPolyGT4(p); }
void SetLineF2(LINE_F2 *p) { setLineF2(p); }
void SetLineF3(LINE_F3 *p) { setLineF3(p); }
void SetLineF4(LINE_F4 *p) { setLineF4(p); }
void SetLineG2(LINE_G2 *p) { setLineG2(p); }
void SetLineG3(LINE_G3 *p) { setLineG3(p); }
void SetLineG4(LINE_G4 *p) { setLineG4(p); }
void SetSprt(SPRT *p) { setSprt(p); }
void SetSprt8(SPRT_8 *p) { setSprt8(p); }
void SetSprt16(SPRT_16 *p) { setSprt16(p); }
void SetTile(TILE *p) { setTile(p); }
void SetTile1(TILE_1 *p) { setTile1(p); }
void SetTile8(TILE_8 *p) { setTile8(p); }
void SetTile16(TILE_16 *p) { setTile16(p); }
static volatile uint32_t s_vb; static uint32_t s_ult; static void (*s_vcb)(void); static bool s_vi; static void vb(void) { s_vb++; }
static void vi(void) { if (!s_vi) { s_vi = true; register_VI_handler(vb); } }
FRACA int VSyncCallback(void (*f)(void)) { s_vcb = f; return 0; }
static void (*s_vcs[8])(void); int VSyncCallbacks(int c, void (*f)(void)) { if (c == 4) return VSyncCallback(f); if (c < 0 || c > 7) return 0; s_vcs[c] = f; return 1; }
FRACA int VSync(int m) {
    bios64_passo(); vi(); if (m < 0) return s_vb; if (m == 1) return 0; tela64_vsync(); uint32_t alvo = m > 1 ? s_ult + m : s_vb + 1, antes = s_ult;
    while ((int32_t)(s_vb - alvo) < 0) { bios64_passo(); if (tela64_ocioso) tela64_ocioso(); }
    s_ult = s_vb; for (uint32_t i = antes; i != s_ult && i < antes + 4; i++) { if (s_vcb) s_vcb(); for (int k = 0; k < 8; k++) if (s_vcs[k]) s_vcs[k](); } return 0;
}

/* ---- TIM: como veio do disco (little-endian) */
static const u_char *s_tim; static u_long le32(const u_char *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u_long)p[3] << 24; }
static const u_char *tim_parte(const u_char *p, RECT *r, u_long **d) { r->x = p[4] | p[5] << 8; r->y = p[6] | p[7] << 8; r->w = p[8] | p[9] << 8; r->h = p[10] | p[11] << 8; *d = (u_long *)(p + 12); return p + le32(p); }
int OpenTIM(u_long *p) { s_tim = (const u_char *)p; return 0; }
TIM_IMAGE *ReadTIM(TIM_IMAGE *t) {
    static RECT guarda[16][2]; static int vez; const u_char *p = s_tim; if (!p || le32(p) != 0x10 || le32(p + 4) & ~15u) return NULL;
    RECT *r = guarda[vez = (vez + 1) & 15]; t->mode = le32(p + 4); p += 8; t->crect = NULL; t->caddr = NULL;
    if (t->mode & 8) p = tim_parte(p, t->crect = &r[0], &t->caddr);
    s_tim = tim_parte(p, t->prect = &r[1], &t->paddr); return t;
}

/* ---- FntPrint: o texto de depuracao, com a fonte embutida do SDK. A posicao na memoria de video (FntLoad) nao importa aqui */
#define FNT_N 8
#define FNT_T 1024
static struct { short x, y, w, h; bool fundo; int max, n; char *t; } s_fnt[FNT_N]; static int s_fntn, s_fnta;
static void fnt_poe(void *a) {
    typeof(s_fnt[0]) *f = a; static bool foi; if (!foi) { foi = true; rdpq_text_register_font(250, rdpq_font_load_builtin(FONT_BUILTIN_DEBUG_MONO)); }
    if (f->fundo) { rdpq_set_mode_fill(RGBA32(0, 0, 0, 255)); rdpq_fill_rectangle(f->x, f->y, f->x + f->w, f->y + f->h); }
    if (f->n) rdpq_text_printn(&(rdpq_textparms_t){ .width = f->w, .height = f->h, .wrap = WRAP_CHAR }, 250, f->x, f->y + 8, f->t, f->n);
}
void FntLoad(int tx, int ty) { for (int i = 0; i < s_fntn; i++) { free(s_fnt[i].t); s_fnt[i].t = NULL; } s_fntn = s_fnta = 0; }
int FntOpen(int x, int y, int w, int h, int isbg, int n) {
    if (s_fntn == FNT_N) return -1;
    typeof(s_fnt[0]) *f = &s_fnt[s_fntn]; if (n < 1 || n > FNT_T) n = FNT_T;
    *f = (typeof(s_fnt[0])){ x, y, w, h, isbg != 0, n, 0, malloc(n + 1) }; return s_fntn++;
}
int SetDumpFnt(int id) { if (id >= 0 && id < s_fntn) s_fnta = id; return s_fnta; }
/* FntPrint("...") escreve na janela atual; FntPrint(id, "...") na janela id, como no PS1. "~c888" (cor) e ignorado */
int FntPrint(const char *m, ...) {
    va_list v; va_start(v, m); int id = s_fnta; if ((uintptr_t)m < FNT_N) { id = (int)(uintptr_t)m; m = va_arg(v, const char *); } if (id >= s_fntn) { va_end(v); return -1; }
    char b[256]; int n = vsnprintf(b, sizeof b, m, v); va_end(v); if (n > (int)sizeof b - 1) n = sizeof b - 1;
    typeof(s_fnt[0]) *f = &s_fnt[id];
    for (int i = 0; i < n && f->n < f->max; i++) { if (b[i] == '~' && b[i + 1] == 'c') { i += 4; continue; } f->t[f->n++] = b[i] == '^' || b[i] == '$' ? ' ' : b[i]; }        /* ^ e $ sao comandos no texto do SDK */
    return f->n;
}
u_long *FntFlush(int id) {
    if (id < 0) id = s_fnta;
    if (id >= s_fntn) return NULL;
    static DR_NATIVO p; SetDrawNativo(&p, fnt_poe, &s_fnt[id]); termPrim(&p); DrawPrim(&p); DrawSync(0); s_fnt[id].n = 0; return (u_long *)&p;
}

/* ---- o resto da libgpu */
int LoadImage2(RECT *r, u_long *p) { return LoadImage(r, p); }
int StoreImage2(RECT *r, u_long *p) { return StoreImage(r, p); }
int MoveImage2(RECT *r, int x, int y) { return MoveImage(r, x, y); }
int GetTimSize(u_long *p) { const u_char *b = (const u_char *)p, *q = b + 8; if (le32(b) != 0x10) return -1; if (le32(b + 4) & 8) q += le32(q); return q + le32(q) - b; }
int GetGraphType(void) { return 0; }
int GetGraphDebug(void) { return 0; }
int SetGraphReverse(int m) { return 0; }
int SetGraphQueue(int m) { return 0; }
int GetODE(void) { return s_vb & 1; }
int IsIdleGPU(int n) { return 0; }
u_long DrawSyncCallback(void (*f)(void)) { u_long a = (u_long)s_dcb; s_dcb = f; return a; }
u_long *BreakDraw(void) { return 0; }                       /* nada a interromper: a lista vai inteira de uma vez */
void ContinueDraw(u_long *a, u_long *b) { if (a) DrawOTag(a); if (b) DrawOTag(b); }
void DrawOTag2(u_long *p) { DrawOTag(p); }
void DrawOTagIO(u_long *p) { DrawOTag(p); }
DRAWENV *GetDrawEnv2(DRAWENV *e) { return GetDrawEnv(e); }
RECT *GetDrawArea(RECT *r) { *r = s_env.clip; return r; }
RECT *GetTexWindow(RECT *r) { *r = s_env.tw; return r; }
void GetDrawOffset(u_short *o) { o[0] = s_env.ofs[0]; o[1] = s_env.ofs[1]; }
void GetDrawMode(int *dfe, int *dtd, int *tp, RECT *tw) { *dfe = s_env.dfe; *dtd = s_env.dtd; *tp = s_env.tpage; *tw = s_env.tw; }
int CheckPrim(char *s, u_long *p) { static const u_char T[8] = { 4, 7, 5, 9, 6, 9, 8, 12 }; int c = getcode(p), n = getlen(p); if (c >> 5 != 1 || n & TELA64_ESTADO || n == T[c >> 2 & 7]) return 0; debugf("%s: primitiva %02x com tamanho %d\n", s, c, n); return -1; }
void DumpOTag(u_long *p) { for (int n = 0; n < 65536; n++) { if (getlen(p)) debugf("%08lx: tamanho %d codigo %02x\n", (unsigned long)p, getlen(p), getcode(p)); if (isendprim(p)) return; p = nextPrim(p); } }
void DumpDrawEnv(DRAWENV *e) { debugf("clip (%d,%d)-(%d,%d) ofs (%d,%d) tpage %04x dtd %d dfe %d\n", e->clip.x, e->clip.y, e->clip.w, e->clip.h, e->ofs[0], e->ofs[1], e->tpage, e->dtd, e->dfe); }
void DumpDispEnv(DISPENV *e) { debugf("disp (%d,%d)-(%d,%d) isinter %d isrgb24 %d\n", e->disp.x, e->disp.y, e->disp.w, e->disp.h, e->isinter, e->isrgb24); }
void DumpTPage(u_short t) { debugf("tpage: (%d,%d,%d,%d)\n", t >> 7 & 3, t >> 5 & 3, (t & 15) << 6, (t & 16) << 4); }
void DumpClut(u_short c) { debugf("clut: (%d,%d)\n", (c & 63) << 4, c >> 6); }
int KanjiFntOpen(int x, int y, int w, int h, int dx, int dy, int cx, int cy, int isbg, int n) { return FntOpen(x, y, w, h, isbg, n); }
u_long *KanjiFntFlush(int id) { return FntFlush(id); }
void KanjiFntClose(int id) { if (id < 0) FntLoad(0, 0); }
int KanjiFntPrint(int id, const char *m, ...) {      /* Shift-JIS: numeros, letras e espaco de largura cheia viram os comuns */
    char b[512], o[512]; int k = 0; va_list v; va_start(v, m); vsnprintf(b, sizeof b, m, v); va_end(v);
    for (const u_char *p = (const u_char *)b; *p; p++) if ((*p >= 0x81 && *p < 0xA0) || *p >= 0xE0) { int c = p[0] << 8 | p[1]; if (!p[1]) break; p++; o[k++] = c >= 0x824F && c <= 0x8258 ? c - 0x824F + '0' : c >= 0x8260 && c <= 0x8279 ? c - 0x8260 + 'A' : c >= 0x8281 && c <= 0x829A ? c - 0x8281 + 'a' : c == 0x8140 ? ' ' : '?'; } else o[k++] = *p;
    o[k] = 0; return FntPrint((const char *)(uintptr_t)(id < 0 ? s_fnta : id), "%s", o);
}
TIM_IMAGE *Krom2Tim(u_short s, TIM_IMAGE *t) { return 0; }
