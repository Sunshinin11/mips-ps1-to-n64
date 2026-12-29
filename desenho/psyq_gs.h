/* psyq_gs: a libgs do PS1 (coordenadas em arvore, camera, luzes, modelos TMD, sprites, cenarios) por cima dos modulos gte e desenho. Mesma ressalva deles: e uma
 * camada do PS1. Modelo pesado deve ir para o malha. Nao ha HMD nem PMD (GsSortObject3). */
#ifndef PSYQ_GS_H
#define PSYQ_GS_H
#include "psyq_gte.h"
#include "psyq_gpu.h"
#define GsOFSGTE 0
#define GsOFSGPU 4
#define GsINTER 1
#define GsNONINTER 0
#define GsRESET0 0
#define GsRESET3 (3 << 4)
#define GsLMODE_NORMAL 0
#define GsLMODE_FOG 1
#define GsLMODE_LOFF 2
#define GsDOFF (1u << 31)
#define GsAON (1 << 30)
#define GsAONE (1 << 28)
#define GsATWO (2 << 28)
#define GsATHREE (3 << 28)
#define GsAZERO 0
#define GsROTOFF (1 << 27)
#define GsBMOD4 0
#define GsBMOD8 (1 << 24)
#define GsBMOD15 (2 << 24)
#define GsFOG (1 << 3)
#define GsMATE (1 << 4)
#define GsLLMOD (1 << 5)
#define GsLOFF (1 << 6)
#define GsZLMOD (1 << 7)
#define GsDIV1 (1 << 9)
#define GsDIV2 (2 << 9)
#define GsDIV3 (3 << 9)
#define GsDIV4 (4 << 9)
#define GsDIV5 (5 << 9)
#define PSBASEX 0
#define PSBASEY 0
#define WORLD ((GsCOORDINATE2 *)0)
typedef u_char PACKET; typedef struct { unsigned num : 8, p : 24; } GsOT_TAG; typedef struct { u_long length; GsOT_TAG *org; u_long offset, point; GsOT_TAG *tag; } GsOT;
typedef struct { VECTOR scale; SVECTOR rotate; VECTOR trans; } GsCOORD2PARAM; typedef struct _GsCOORDINATE2 { u_long flg; MATRIX coord, workm; GsCOORD2PARAM *param; struct _GsCOORDINATE2 *super, *sub; } GsCOORDINATE2;
typedef struct { u_long attribute; GsCOORDINATE2 *coord2; u_long *tmd, id; } GsDOBJ2; typedef struct { u_long attribute; GsCOORDINATE2 *coord2; u_long *tmd, *packet, id; } GsDOBJ5;
typedef struct { u_char u, v; u_short cba, flag, tpage; } GsCELL; typedef struct { u_char cellw, cellh; u_short ncellw, ncellh; GsCELL *base; u_short *index; } GsMAP;
typedef struct { u_long attribute; short x, y, w, h, scrollx, scrolly; u_char r, g, b; GsMAP *map; short mx, my, scalex, scaley; long rotate; } GsBG;
typedef struct { u_long attribute; short x, y; u_short w, h; u_char r, g, b; } GsBOXF; typedef struct { u_long attribute; short x0, y0, x1, y1; u_char r, g, b; } GsLINE; typedef struct { u_long attribute; short x0, y0, x1, y1; u_char r0, g0, b0, r1, g1, b1; } GsGLINE;
typedef struct { u_long attribute; short x, y; u_short w, h, tpage; u_char u, v; short cx, cy; u_char r, g, b; short mx, my, scalex, scaley; long rotate; } GsSPRITE;
typedef struct { u_long pmode; short px, py; u_short pw, ph; u_long *pixel; short cx, cy; u_short cw, ch; u_long *clut; } GsIMAGE;
typedef struct { short dqa; long dqb; u_char rfc, gfc, bfc; } GsFOGPARAM; typedef struct { long vx, vy, vz; u_char r, g, b; } GsF_LIGHT;
typedef struct { long vpx, vpy, vpz, vrx, vry, vrz, rz; GsCOORDINATE2 *super; } GsRVIEW2; typedef struct { MATRIX view; GsCOORDINATE2 *super; } GsVIEW2;
extern MATRIX GsIDMATRIX, GsWSMATRIX, GsLIGHTWSMATRIX, GsLSMATRIX; extern DRAWENV GsDRAWENV; extern DISPENV GsDISPENV; extern short PSDIDX, PSDOFSX[2], PSDOFSY[2]; extern u_long PSDCNT; extern int GsLIGHT_MODE; extern long HWD0, VWD0;
void GsInitGraph(int w, int h, int modo, int dith, int vram), GsInitGraph2(int w, int h, int modo, int dith, int vram), GsDefDispBuff(int x0, int y0, int x1, int y1), GsDefDispBuff2(int x0, int y0, int x1, int y1), GsSwapDispBuff(void), GsSetDrawBuffClip(void), GsSetDrawBuffOffset(void), GsSetOffset(long x, long y), GsSetOrign(long x, long y), GsSetClip(RECT *r); int GsGetActiveBuff(void);
void GsSetWorkBase(PACKET *p); PACKET *GsGetWorkBase(void); void GsClearOt(int of, int ponto, GsOT *o), GsDrawOt(GsOT *o), GsDrawOtIO(GsOT *o); GsOT *GsSortOt(GsOT *de, GsOT *para), *GsCutOt(GsOT *de, GsOT *para); void GsSortClear(int r, int g, int b, GsOT *o);
void GsInit3D(void), GsInitCoordinate2(GsCOORDINATE2 *pai, GsCOORDINATE2 *c), GsMulCoord2(MATRIX *a, MATRIX *b), GsMulCoord3(MATRIX *a, MATRIX *b), GsGetLw(GsCOORDINATE2 *c, MATRIX *m), GsGetLs(GsCOORDINATE2 *c, MATRIX *m), GsGetLws(GsCOORDINATE2 *c, MATRIX *w, MATRIX *s), GsSetLsMatrix(MATRIX *m), GsSetLightMatrix(MATRIX *m), GsSetLightMatrix2(MATRIX *m); void GsScaleScreen(SVECTOR *s);
int GsSetRefView2(GsRVIEW2 *v), GsSetRefView2L(GsRVIEW2 *v), GsSetView2(GsVIEW2 *v), GsSetFlatLight(int i, GsF_LIGHT *l); void GsSetProjection(long h), GsSetAmbient(long r, long g, long b), GsSetLightMode(int m), GsSetFogParam(GsFOGPARAM *f), GsSetNearClip(long h), GsSetAzwh(short z, short w, short h);
void GsMapModelingData(u_long *p), GsLinkObject4(u_long tmd, GsDOBJ2 *o, int n), GsLinkObject5(u_long tmd, GsDOBJ5 *o, int n), GsSortObject4(GsDOBJ2 *o, GsOT *t, int desl, u_long *rasc), GsSortObject4J(GsDOBJ2 *o, GsOT *t, int desl, u_long *rasc), GsSortObject5(GsDOBJ5 *o, GsOT *t, int desl, u_long *rasc), GsSortObject5J(GsDOBJ5 *o, GsOT *t, int desl, u_long *rasc); u_long *GsPresetObject(GsDOBJ5 *o, u_long *p);
void GsGetTimInfo(u_long *t, GsIMAGE *i), GsSortSprite(GsSPRITE *s, GsOT *o, int pri), GsSortFastSprite(GsSPRITE *s, GsOT *o, int pri), GsSortFlipSprite(GsSPRITE *s, GsOT *o, int pri), GsSortBg(GsBG *b, GsOT *o, int pri), GsSortFastBg(GsBG *b, GsOT *o, PACKET *p, int desl), GsInitFixBg16(GsBG *b, u_long *w), GsSortFixBg16(GsBG *b, u_long *w, GsOT *o, int pri);
void GsSortBoxFill(GsBOXF *b, GsOT *o, int pri), GsSortLine(GsLINE *l, GsOT *o, int pri), GsSortGLine(GsGLINE *l, GsOT *o, int pri), GsSortPoly(void *p, GsOT *o, int pri); void GsInitVcount(void), GsClearVcount(void); long GsGetVcount(void);
#define GsIncFrame() (PSDCNT++, PSDCNT = PSDCNT ? PSDCNT : 1, PSDIDX ^= 1)
#endif
