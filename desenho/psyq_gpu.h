/* psyq_gpu: os nomes da libgpu do PS1 (primitivas, OT, LoadImage, ambientes) servidos por tela64. Use no lugar do libgpu.h do projeto: as estruturas
 * aqui estao na ordem do N64. Camada do PS1, opcional: ver o README. */
#ifndef PSYQ_GPU_H
#define PSYQ_GPU_H
#include <stdint.h>
#ifndef PSYQ_TIPOS
typedef unsigned char u_char; typedef unsigned short u_short; typedef unsigned int u_int; typedef unsigned long u_long;
#endif
typedef struct { short x, y, w, h; } RECT;
typedef struct { RECT clip; short ofs[2]; RECT tw; u_short tpage; u_char dtd, dfe, isbg, r0, g0, b0; u_long dr_env[16]; } DRAWENV;
typedef struct { RECT disp, screen; u_char isinter, isrgb24, pad0, pad1; } DISPENV;
/* tag: tamanho << 24 | endereco da proxima */
#define ALINHA __attribute__((aligned(4)))
typedef struct { u_long tag; u_char r0, g0, b0, code; } __attribute__((aligned(4), may_alias)) P_TAG; typedef u_long __attribute__((may_alias)) GPU_TAG;
typedef struct { u_long tag; u_char r0, g0, b0, code; short x0, y0; short x1, y1; short x2, y2; } ALINHA POLY_F3;
typedef struct { u_long tag; u_char r0, g0, b0, code; short x0, y0; short x1, y1; short x2, y2; short x3, y3; } ALINHA POLY_F4;
typedef struct { u_long tag; u_char r0, g0, b0, code; short x0, y0; u_char u0, v0; u_short clut; short x1, y1; u_char u1, v1; u_short tpage; short x2, y2; u_char u2, v2; u_short pad1; } ALINHA POLY_FT3;
typedef struct { u_long tag; u_char r0, g0, b0, code; short x0, y0; u_char u0, v0; u_short clut; short x1, y1; u_char u1, v1; u_short tpage; short x2, y2; u_char u2, v2; u_short pad1; short x3, y3; u_char u3, v3; u_short pad2; } ALINHA POLY_FT4;
typedef struct { u_long tag; u_char r0, g0, b0, code; short x0, y0; u_char r1, g1, b1, p1; short x1, y1; u_char r2, g2, b2, p2; short x2, y2; } ALINHA POLY_G3;
typedef struct { u_long tag; u_char r0, g0, b0, code; short x0, y0; u_char r1, g1, b1, p1; short x1, y1; u_char r2, g2, b2, p2; short x2, y2; u_char r3, g3, b3, p3; short x3, y3; } ALINHA POLY_G4;
typedef struct { u_long tag; u_char r0, g0, b0, code; short x0, y0; u_char u0, v0; u_short clut; u_char r1, g1, b1, p1; short x1, y1; u_char u1, v1; u_short tpage; u_char r2, g2, b2, p2; short x2, y2; u_char u2, v2; u_short pad1; } ALINHA POLY_GT3;
typedef struct { u_long tag; u_char r0, g0, b0, code; short x0, y0; u_char u0, v0; u_short clut; u_char r1, g1, b1, p1; short x1, y1; u_char u1, v1; u_short tpage; u_char r2, g2, b2, p2; short x2, y2; u_char u2, v2; u_short pad1; u_char r3, g3, b3, p3; short x3, y3; u_char u3, v3; u_short pad2; } ALINHA POLY_GT4;
typedef struct { u_long tag; u_char r0, g0, b0, code; short x0, y0; short x1, y1; } ALINHA LINE_F2;
typedef struct { u_long tag; u_char r0, g0, b0, code; short x0, y0; short x1, y1; short x2, y2; u_long pad; } ALINHA LINE_F3;
typedef struct { u_long tag; u_char r0, g0, b0, code; short x0, y0; short x1, y1; short x2, y2; short x3, y3; u_long pad; } ALINHA LINE_F4;
typedef struct { u_long tag; u_char r0, g0, b0, code; short x0, y0; u_char r1, g1, b1, p1; short x1, y1; } ALINHA LINE_G2;
typedef struct { u_long tag; u_char r0, g0, b0, code; short x0, y0; u_char r1, g1, b1, p1; short x1, y1; u_char r2, g2, b2, p2; short x2, y2; u_long pad; } ALINHA LINE_G3;
typedef struct { u_long tag; u_char r0, g0, b0, code; short x0, y0; u_char r1, g1, b1, p1; short x1, y1; u_char r2, g2, b2, p2; short x2, y2; u_char r3, g3, b3, p3; short x3, y3; u_long pad; } ALINHA LINE_G4;
typedef struct { u_long tag; u_char r0, g0, b0, code; short x0, y0; u_char u0, v0; u_short clut; short w, h; } ALINHA SPRT;
typedef struct { u_long tag; u_char r0, g0, b0, code; short x0, y0; u_char u0, v0; u_short clut; } ALINHA SPRT_16, SPRT_8;
typedef struct { u_long tag; u_char r0, g0, b0, code; short x0, y0, w, h; } ALINHA TILE;
typedef struct { u_long tag; u_char r0, g0, b0, code; short x0, y0; } ALINHA TILE_16, TILE_8, TILE_1;
typedef struct { u_long tag, code[2]; } DR_MODE; typedef struct { u_long tag, code[2]; } DR_TWIN, DR_AREA; typedef struct { u_long tag, code[1]; } DR_OFFSET, DR_TPAGE, DR_STP; typedef struct { u_long tag, code[15]; } DR_ENV; typedef struct { u_long tag, code[5]; } DR_MOVE; typedef struct { u_long tag, code[3], p[13]; } DR_LOAD;
typedef struct { u_long tag, code[3]; } DR_NATIVO;        /* nao existe no PS1: chama f(arg) nesta posicao da lista, para desenhar direto com rdpq ou Tiny3D */

#define setlen(p, n) (*(GPU_TAG *)(p) = (*(GPU_TAG *)(p) & 0xFFFFFF) | (u_long)(n) << 24)
#define getlen(p) ((u_char)(*(GPU_TAG *)(p) >> 24))
#define setaddr(p, a) (*(GPU_TAG *)(p) = (*(GPU_TAG *)(p) & 0xFF000000) | ((u_long)(a) & 0xFFFFFF))
#define getaddr(p) (*(GPU_TAG *)(p) & 0xFFFFFF)
#define setcode(p, c) (((P_TAG *)(p))->code = (u_char)(c))
#define getcode(p) (((P_TAG *)(p))->code)
#define nextPrim(p) ((void *)(getaddr(p) | 0x80000000))
#define isendprim(p) (getaddr(p) == 0xFFFFFF)
#define addPrim(ot, p) (setaddr(p, getaddr(ot)), setaddr(ot, p))
#define addPrims(ot, a, b) (setaddr(b, getaddr(ot)), setaddr(ot, a))
#define catPrim(a, b) setaddr(a, b)
#define termPrim(p) setaddr(p, 0xFFFFFF)
#define setSemiTrans(p, a) ((a) ? (getcode(p) |= 2) : (getcode(p) &= ~2))
#define setShadeTex(p, t) ((t) ? (getcode(p) |= 1) : (getcode(p) &= ~1))
#define getTPage(tp, abr, x, y) (((tp) & 3) << 7 | ((abr) & 3) << 5 | ((y) & 0x100) >> 4 | ((x) & 0x3FF) >> 6 | ((y) & 0x200) << 2)
#define getClut(x, y) (((y) << 6) | (((x) >> 4) & 0x3F))
#define setPolyF3(p) (setlen(p, 4), setcode(p, 0x20))
#define setPolyF4(p) (setlen(p, 5), setcode(p, 0x28))
#define setPolyFT3(p) (setlen(p, 7), setcode(p, 0x24))
#define setPolyFT4(p) (setlen(p, 9), setcode(p, 0x2C))
#define setPolyG3(p) (setlen(p, 6), setcode(p, 0x30))
#define setPolyG4(p) (setlen(p, 8), setcode(p, 0x38))
#define setPolyGT3(p) (setlen(p, 9), setcode(p, 0x34))
#define setPolyGT4(p) (setlen(p, 12), setcode(p, 0x3C))
#define setLineF2(p) (setlen(p, 3), setcode(p, 0x40))
#define setLineG2(p) (setlen(p, 4), setcode(p, 0x50))
#define setLineF3(p) (setlen(p, 5), setcode(p, 0x48), (p)->pad = 0x55555555)
#define setLineF4(p) (setlen(p, 6), setcode(p, 0x4C), (p)->pad = 0x55555555)
#define setLineG3(p) (setlen(p, 7), setcode(p, 0x58), (p)->pad = 0x55555555)
#define setLineG4(p) (setlen(p, 9), setcode(p, 0x5C), (p)->pad = 0x55555555)
#define setSprt(p) (setlen(p, 4), setcode(p, 0x64))
#define setSprt8(p) (setlen(p, 3), setcode(p, 0x74))
#define setSprt16(p) (setlen(p, 3), setcode(p, 0x7C))
#define setTile(p) (setlen(p, 3), setcode(p, 0x60))
#define setTile1(p) (setlen(p, 2), setcode(p, 0x68))
#define setTile8(p) (setlen(p, 2), setcode(p, 0x70))
#define setTile16(p) (setlen(p, 2), setcode(p, 0x78))
#define setRECT(r, a, b, c, d) ((r)->x = (a), (r)->y = (b), (r)->w = (c), (r)->h = (d))
#define setTPage(p, tp, abr, x, y) ((p)->tpage = getTPage(tp, abr, x, y))
#define setClut(p, x, y) ((p)->clut = getClut(x, y))
#define setRGB0(p, r, g, b) ((p)->r0 = (r), (p)->g0 = (g), (p)->b0 = (b))
#define setRGB1(p, r, g, b) ((p)->r1 = (r), (p)->g1 = (g), (p)->b1 = (b))
#define setRGB2(p, r, g, b) ((p)->r2 = (r), (p)->g2 = (g), (p)->b2 = (b))
#define setRGB3(p, r, g, b) ((p)->r3 = (r), (p)->g3 = (g), (p)->b3 = (b))
#define setXY0(p, a, b) ((p)->x0 = (a), (p)->y0 = (b))
#define setXY2(p, a, b, c, d) ((p)->x0 = (a), (p)->y0 = (b), (p)->x1 = (c), (p)->y1 = (d))
#define setXY3(p, a, b, c, d, e, f) ((p)->x0 = (a), (p)->y0 = (b), (p)->x1 = (c), (p)->y1 = (d), (p)->x2 = (e), (p)->y2 = (f))
#define setXY4(p, a, b, c, d, e, f, g, h) ((p)->x0 = (a), (p)->y0 = (b), (p)->x1 = (c), (p)->y1 = (d), (p)->x2 = (e), (p)->y2 = (f), (p)->x3 = (g), (p)->y3 = (h))
#define setXYWH(p, a, b, c, d) ((p)->x0 = (a), (p)->y0 = (b), (p)->x1 = ((a) + (c)), (p)->y1 = (b), (p)->x2 = (a), (p)->y2 = ((b) + (d)), (p)->x3 = ((a) + (c)), (p)->y3 = ((b) + (d)))
#define setWH(p, a, b) ((p)->w = (a), (p)->h = (b))
#define setUV0(p, a, b) ((p)->u0 = (a), (p)->v0 = (b))
#define setUV3(p, a, b, c, d, e, f) ((p)->u0 = (a), (p)->v0 = (b), (p)->u1 = (c), (p)->v1 = (d), (p)->u2 = (e), (p)->v2 = (f))
#define setUV4(p, a, b, c, d, e, f, g, h) ((p)->u0 = (a), (p)->v0 = (b), (p)->u1 = (c), (p)->v1 = (d), (p)->u2 = (e), (p)->v2 = (f), (p)->u3 = (g), (p)->v3 = (h))
#define setUVWH(p, a, b, c, d) ((p)->u0 = (a), (p)->v0 = (b), (p)->u1 = ((a) + (c)), (p)->v1 = (b), (p)->u2 = (a), (p)->v2 = ((b) + (d)), (p)->u3 = ((a) + (c)), (p)->v3 = ((b) + (d)))

/* ---- funcoes */
int ResetGraph(int m), SetGraphDebug(int n), DrawSync(int m); void SetDispMask(int m); 
int LoadImage(RECT *r, u_long *p), StoreImage(RECT *r, u_long *p), MoveImage(RECT *r, int x, int y), ClearImage(RECT *r, u_char a, u_char b, u_char c), ClearImage2(RECT *r, u_char a, u_char b, u_char c);
u_short GetTPage(int tp, int abr, int x, int y), GetClut(int x, int y), LoadTPage(u_long *p, int tp, int abr, int x, int y, int w, int h), LoadClut(u_long *p, int x, int y), LoadClut2(u_long *p, int x, int y);
u_long *ClearOTag(u_long *ot, int n), *ClearOTagR(u_long *ot, int n); void DrawOTag(u_long *p), DrawOTagEnv(u_long *p, DRAWENV *e), DrawPrim(void *p);
DRAWENV *PutDrawEnv(DRAWENV *e), *SetDefDrawEnv(DRAWENV *e, int x, int y, int w, int h), *GetDrawEnv(DRAWENV *e); DISPENV *PutDispEnv(DISPENV *e), *SetDefDispEnv(DISPENV *e, int x, int y, int w, int h), *GetDispEnv(DISPENV *e);
void SetDrawEnv(DR_ENV *p, DRAWENV *e), SetDrawMode(DR_MODE *p, int dfe, int dtd, int tp, RECT *tw), SetTexWindow(DR_TWIN *p, RECT *tw), SetDrawArea(DR_AREA *p, RECT *r), SetDrawOffset(DR_OFFSET *p, u_short *ofs), SetDrawTPage(DR_TPAGE *p, int dfe, int dtd, int tp), SetDrawStp(DR_STP *p, int pbw), SetDrawMove(DR_MOVE *p, RECT *r, int x, int y), SetDrawLoad(DR_LOAD *p, RECT *r), SetDrawNativo(DR_NATIVO *p, void (*f)(void *), void *arg);
#define setDrawTPage(p, dfe, dtd, tp) SetDrawTPage(p, dfe, dtd, tp)
#define setDrawMode(p, dfe, dtd, tp, tw) SetDrawMode(p, dfe, dtd, tp, tw)
void AddPrim(void *ot, void *p), AddPrims(void *ot, void *a, void *b), CatPrim(void *a, void *b), TermPrim(void *p), *NextPrim(void *p), SetSemiTrans(void *p, int a), SetShadeTex(void *p, int a); int MargePrim(void *a, void *b), IsEndPrim(void *p);
void SetPolyF3(POLY_F3 *p), SetPolyF4(POLY_F4 *p), SetPolyFT3(POLY_FT3 *p), SetPolyFT4(POLY_FT4 *p), SetPolyG3(POLY_G3 *p), SetPolyG4(POLY_G4 *p), SetPolyGT3(POLY_GT3 *p), SetPolyGT4(POLY_GT4 *p), SetLineF2(LINE_F2 *p), SetLineF3(LINE_F3 *p), SetLineF4(LINE_F4 *p), SetLineG2(LINE_G2 *p), SetLineG3(LINE_G3 *p), SetLineG4(LINE_G4 *p), SetSprt(SPRT *p), SetSprt8(SPRT_8 *p), SetSprt16(SPRT_16 *p), SetTile(TILE *p), SetTile1(TILE_1 *p), SetTile8(TILE_8 *p), SetTile16(TILE_16 *p);
/* LoadImage le os dados como vieram do disco. Quando o proprio jogo calcula a imagem ou a paleta em memoria (vetor de u_short), use LoadImage16, ou diga aqui
 * como cada endereco esta: devolva 0 = do disco, 1 = u_short calculado, 2 = u_short dentro de palavras de 32 bits */
/* TIM: ReadTIM devolve a proxima do arquivo aberto por OpenTIM; NULL = acabou. crect e prect sao copias, que o jogo pode mudar antes do LoadImage */
typedef struct { u_long mode; RECT *crect; u_long *caddr; RECT *prect; u_long *paddr; } TIM_IMAGE;
int OpenTIM(u_long *p); TIM_IMAGE *ReadTIM(TIM_IMAGE *t);
int LoadImage16(RECT *r, u_short *p), StoreImage16(RECT *r, u_short *p); extern int (*psyq_gpu_modo)(const void *p);
/* texto de depuracao. O primeiro argumento de FntPrint pode ser a janela, como no PS1 */
void FntLoad(int tx, int ty); int FntOpen(int x, int y, int w, int h, int isbg, int n), SetDumpFnt(int id); u_long *FntFlush(int id);
#ifndef PSYQ_GPU_C
int FntPrint();                          /* sem argumentos declarados, como na libgpu: FntPrint("x %d", x) ou FntPrint(janela, "x %d", x) */
#endif
#define FntPrintf FntPrint
int KanjiFntOpen(int x, int y, int w, int h, int dx, int dy, int cx, int cy, int isbg, int n), KanjiFntPrint(int id, const char *f, ...); u_long *KanjiFntFlush(int id); void KanjiFntClose(int id); TIM_IMAGE *Krom2Tim(u_short s, TIM_IMAGE *t);      /* sem a fonte da BIOS: letras de largura cheia saem na fonte do SDK, e as japonesas como ? */
int LoadImage2(RECT *r, u_long *p), StoreImage2(RECT *r, u_long *p), MoveImage2(RECT *r, int x, int y), GetTimSize(u_long *p), GetGraphType(void), GetGraphDebug(void), SetGraphReverse(int m), SetGraphQueue(int m), GetODE(void), IsIdleGPU(int n), CheckPrim(char *s, u_long *p);
u_long DrawSyncCallback(void (*f)(void)), *BreakDraw(void); void ContinueDraw(u_long *a, u_long *b), DrawOTag2(u_long *p), DrawOTagIO(u_long *p), GetDrawMode(int *dfe, int *dtd, int *tp, RECT *tw), GetDrawOffset(u_short *o); DRAWENV *GetDrawEnv2(DRAWENV *e); RECT *GetDrawArea(RECT *r), *GetTexWindow(RECT *r);
void DumpOTag(u_long *p), DumpDrawEnv(DRAWENV *e), DumpDispEnv(DISPENV *e), DumpTPage(u_short t), DumpClut(u_short c);
/* relogio (se o projeto nao tiver as suas) */
int VSync(int m); int VSyncCallback(void (*f)(void));
#undef ALINHA
#endif
