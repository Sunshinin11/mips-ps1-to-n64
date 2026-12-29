/* psyq_gte: os nomes da libgte e das macros gte_* do PS1, para um projeto ja decompilado compilar no N64 sem mudar as chamadas.
 * Se o projeto ja tem o seu libgte.h, defina PSYQ_GTE_TIPOS antes de incluir este: os tipos ficam sendo os dele. */
#ifndef PSYQ_GTE_H
#define PSYQ_GTE_H
#include "gte64.h"
#ifndef PSYQ_GTE_TIPOS
typedef struct { short m[3][3]; long t[3]; } MATRIX;
typedef struct { long vx, vy, vz, pad; } VECTOR;
typedef struct __attribute__((aligned(4))) { short vx, vy, vz, pad; } SVECTOR;
typedef struct __attribute__((aligned(4))) { short vx, vy; } DVECTOR;
typedef struct __attribute__((aligned(4))) { unsigned char r, g, b, cd; } CVECTOR;
#endif
/* ---- contas */
/* em C moderno csin, ccos e catan sao outra coisa (numeros complexos): por dentro estas levam outro nome */
#define csin ps1_csin
#define ccos ps1_ccos
#define catan ps1_catan
int rsin(int a), rcos(int a), csin(int a), ccos(int a); long catan(long a), catan2(long y, long x); long ratan2(long y, long x), SquareRoot0(long a), SquareRoot12(long a), InvSquareRoot(long a, long *b, long *c);
long VectorNormal(VECTOR *v, VECTOR *o), VectorNormalS(VECTOR *v, SVECTOR *o), VectorNormalSS(SVECTOR *v, SVECTOR *o); void Square0(VECTOR *v, VECTOR *o), Square12(VECTOR *v, VECTOR *o), OuterProduct0(VECTOR *a, VECTOR *b, VECTOR *o), OuterProduct12(VECTOR *a, VECTOR *b, VECTOR *o);
/* ---- matrizes */
void LoadAverage0(VECTOR *a, VECTOR *b, long p, long q, VECTOR *o), LoadAverage12(VECTOR *a, VECTOR *b, long p, long q, VECTOR *o), LoadAverageShort0(SVECTOR *a, SVECTOR *b, long p, long q, SVECTOR *o), LoadAverageShort12(SVECTOR *a, SVECTOR *b, long p, long q, SVECTOR *o);
MATRIX *MatrixNormal(MATRIX *m, MATRIX *o), *MatrixNormal_0(MATRIX *m, MATRIX *o), *MatrixNormal_1(MATRIX *m, MATRIX *o), *MatrixNormal_2(MATRIX *m, MATRIX *o);
MATRIX *RotMatrixZYX(SVECTOR *r, MATRIX *m), *RotMatrix_gte(SVECTOR *r, MATRIX *m), *RotMatrixZYX_gte(SVECTOR *r, MATRIX *m), *RotMatrixYXZ_gte(SVECTOR *r, MATRIX *m);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m), *RotMatrixYXZ(SVECTOR *r, MATRIX *m), *RotMatrixX(long r, MATRIX *m), *RotMatrixY(long r, MATRIX *m), *RotMatrixZ(long r, MATRIX *m), *TransMatrix(MATRIX *m, VECTOR *v), *ScaleMatrix(MATRIX *m, VECTOR *v), *ScaleMatrixL(MATRIX *m, VECTOR *v), *TransposeMatrix(MATRIX *m, MATRIX *o);
MATRIX *MulMatrix0(MATRIX *a, MATRIX *b, MATRIX *o), *MulMatrix(MATRIX *a, MATRIX *b), *MulMatrix2(MATRIX *a, MATRIX *b), *MulRotMatrix0(MATRIX *b, MATRIX *o), *MulRotMatrix(MATRIX *b), *SetMulMatrix(MATRIX *a, MATRIX *b), *CompMatrix(MATRIX *a, MATRIX *b, MATRIX *o);
VECTOR *ApplyMatrix(MATRIX *m, SVECTOR *v, VECTOR *o), *ApplyMatrixLV(MATRIX *m, VECTOR *v, VECTOR *o), *ApplyRotMatrix(SVECTOR *v, VECTOR *o), *ApplyRotMatrixLV(VECTOR *v, VECTOR *o); SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v, SVECTOR *o);
void PushMatrix(void), PopMatrix(void), ReadRotMatrix(MATRIX *m), ReadLightMatrix(MATRIX *m), ReadColorMatrix(MATRIX *m);
/* ---- camera, luz e campos soltos */
void InitGeom(void), SetGeomOffset(long x, long y), SetGeomScreen(long h), ReadGeomOffset(long *x, long *y), SetRotMatrix(MATRIX *m), SetLightMatrix(MATRIX *m), SetColorMatrix(MATRIX *m), SetTransMatrix(MATRIX *m), SetTransVector(VECTOR *v);
void SetBackColor(long r, long g, long b), SetFarColor(long r, long g, long b), SetFogNear(long a, long h), SetFogFar(long a, long h), SetFogNearFar(long a, long b, long h), SetDQA(long a), SetDQB(long a); long ReadGeomScreen(void);
void SetVertex0(SVECTOR *v), SetVertex1(SVECTOR *v), SetVertex2(SVECTOR *v), SetVertexTri(SVECTOR *a, SVECTOR *b, SVECTOR *c), SetRGBcd(CVECTOR *c), SetRGBfifo(CVECTOR *a, CVECTOR *b, CVECTOR *c), SetIR0(long a), SetIR123(long a, long b, long c), SetSZfifo3(long a, long b, long c), SetSZfifo4(long a, long b, long c, long d), SetSXSYfifo(long a, long b, long c), SetRii(long a, long b, long c), SetMAC123(long a, long b, long c);
/* ---- projecao */
long RotTransPers(SVECTOR *a, long *s, long *p, long *f), RotTransPers3(SVECTOR *a, SVECTOR *b, SVECTOR *c, long *s0, long *s1, long *s2, long *p, long *f), RotTransPers4(SVECTOR *a, SVECTOR *b, SVECTOR *c, SVECTOR *d, long *s0, long *s1, long *s2, long *s3, long *p, long *f);
long RotAverage3(SVECTOR *a, SVECTOR *b, SVECTOR *c, long *s0, long *s1, long *s2, long *p, long *f), RotAverage4(SVECTOR *a, SVECTOR *b, SVECTOR *c, SVECTOR *d, long *s0, long *s1, long *s2, long *s3, long *p, long *f);
long RotAverageNclip3(SVECTOR *a, SVECTOR *b, SVECTOR *c, long *s0, long *s1, long *s2, long *p, long *z, long *f), RotAverageNclip4(SVECTOR *a, SVECTOR *b, SVECTOR *c, SVECTOR *d, long *s0, long *s1, long *s2, long *s3, long *p, long *z, long *f);
long RotAverageNclipColorCol3(SVECTOR *a, SVECTOR *b, SVECTOR *c, SVECTOR *na, SVECTOR *nb, SVECTOR *nc, CVECTOR *k, long *s0, long *s1, long *s2, CVECTOR *k0, CVECTOR *k1, CVECTOR *k2, long *z, long *f);
void RotTrans(SVECTOR *a, VECTOR *o, long *f), RotTransSV(SVECTOR *a, SVECTOR *o, long *f); long NormalClip(long a, long b, long c), NormalClipS(void), AverageZ3(long a, long b, long c), AverageZ4(long a, long b, long c, long d), AverageSZ3(void), AverageSZ4(void);
/* ---- cor */
void LocalLight(SVECTOR *n, VECTOR *o), NormalColor(SVECTOR *n, CVECTOR *o), NormalColor3(SVECTOR *a, SVECTOR *b, SVECTOR *c, CVECTOR *o0, CVECTOR *o1, CVECTOR *o2), NormalColorDpq(SVECTOR *n, CVECTOR *c, long p, CVECTOR *o), NormalColorDpq3(SVECTOR *a, SVECTOR *b, SVECTOR *c, CVECTOR *k, long p, CVECTOR *o0, CVECTOR *o1, CVECTOR *o2);
void NormalColorCol(SVECTOR *n, CVECTOR *c, CVECTOR *o), NormalColorCol3(SVECTOR *a, SVECTOR *b, SVECTOR *c, CVECTOR *k, CVECTOR *o0, CVECTOR *o1, CVECTOR *o2), ColorDpq(VECTOR *l, CVECTOR *c, long p, CVECTOR *o), ColorCol(VECTOR *l, CVECTOR *c, CVECTOR *o), DpqColor(CVECTOR *c, long p, CVECTOR *o), DpqColor3(CVECTOR *a, CVECTOR *b, CVECTOR *c, long p, CVECTOR *o0, CVECTOR *o1, CVECTOR *o2), Intpl(SVECTOR *a, long p, CVECTOR *o);

/* ---- versoes _nom: o resultado fica nos campos do GTE */
long RotTransPers_nom(SVECTOR *a), RotTransPers3_nom(SVECTOR *a, SVECTOR *b, SVECTOR *c), RotTransPers4_nom(SVECTOR *a, SVECTOR *b, SVECTOR *c, SVECTOR *d), RotAverage3_nom(SVECTOR *a, SVECTOR *b, SVECTOR *c), RotNclip3_nom(SVECTOR *a, SVECTOR *b, SVECTOR *c), RotAverageNclip3_nom(SVECTOR *a, SVECTOR *b, SVECTOR *c); void RotTrans_nom(SVECTOR *a);
long RotAverageNclipColorCol3_nom(SVECTOR *a, SVECTOR *b, SVECTOR *c, SVECTOR *na, SVECTOR *nb, SVECTOR *nc, CVECTOR *k), RotAverageNclipColorDpq3_nom(SVECTOR *a, SVECTOR *b, SVECTOR *c, SVECTOR *na, SVECTOR *nb, SVECTOR *nc, CVECTOR *k), RotColorDpq_nom(SVECTOR *a, SVECTOR *n, CVECTOR *k), RotColorDpq3_nom(SVECTOR *a, SVECTOR *b, SVECTOR *c, SVECTOR *na, SVECTOR *nb, SVECTOR *nc, CVECTOR *k);
long RotNclip3(SVECTOR *a, SVECTOR *b, SVECTOR *c, long *s0, long *s1, long *s2, long *p, long *z, long *f), RotNclip4(SVECTOR *a, SVECTOR *b, SVECTOR *c, SVECTOR *d, long *s0, long *s1, long *s2, long *s3, long *p, long *z, long *f);
long RotAverageNclipColorDpq3(SVECTOR *a, SVECTOR *b, SVECTOR *c, SVECTOR *na, SVECTOR *nb, SVECTOR *nc, CVECTOR *k, long *s0, long *s1, long *s2, CVECTOR *k0, CVECTOR *k1, CVECTOR *k2, long *z, long *f), RotColorDpq(SVECTOR *a, SVECTOR *n, CVECTOR *k, long *s, CVECTOR *o, long *f), RotColorDpq3(SVECTOR *a, SVECTOR *b, SVECTOR *c, SVECTOR *na, SVECTOR *nb, SVECTOR *nc, CVECTOR *k, long *s0, long *s1, long *s2, CVECTOR *k0, CVECTOR *k1, CVECTOR *k2, long *f);
void RotTransPersN(SVECTOR *v, DVECTOR *s, unsigned short *sz, unsigned short *p, unsigned short *f, long n), RotTransPers3N(SVECTOR *v, DVECTOR *s, unsigned short *sz, unsigned short *f, long n);
long TransRotPers(SVECTOR *a, long *s, long *p, long *f), TransRotPers3(SVECTOR *a, SVECTOR *b, SVECTOR *c, long *s0, long *s1, long *s2, long *p, long *f); void TransRot_32(VECTOR *a, VECTOR *o, long *f);
MATRIX *RotMatrixC(SVECTOR *r, MATRIX *m), *RotMatrixXZY(SVECTOR *r, MATRIX *m), *RotMatrixYZX(SVECTOR *r, MATRIX *m), *RotMatrixZXY(SVECTOR *r, MATRIX *m), *SetMulRotMatrix(MATRIX *m);
VECTOR *SquareSL0(SVECTOR *v, VECTOR *o), *SquareSL12(SVECTOR *v, VECTOR *o); SVECTOR *SquareSS0(SVECTOR *v, SVECTOR *o), *SquareSS12(SVECTOR *v, SVECTOR *o);
void ReadRGBfifo(CVECTOR *a, CVECTOR *b, CVECTOR *c), ReadSXSYfifo(long *a, long *b, long *c), ReadSZfifo3(long *a, long *b, long *c), ReadSZfifo4(long *x, long *a, long *b, long *c);

/* ---- macros gte_*: carregar, calcular, guardar */
static inline uint32_t gte64_p(const void *p) { return *(const G64Solto *)p; }                /* copia de 4 bytes; aceita endereco fora do alinhamento */
static inline void gte64_g(void *p, uint32_t v) { *(G64Solto *)p = v; }
#define GTE_D gte64.d
#define GTE_C gte64.c
static inline void gte64_ldv(int n, const void *p) { GTE_D[n * 2] = gte64_p(p); GTE_D[n * 2 + 1] = gte64_p((const char *)p + 4); }
static inline void gte64_ldm(int n, const void *p) { int i; for (i = 0; i < 4; i++) GTE_C[n * 8 + i] = gte64_p((const char *)p + i * 4); G64_L(GTE_C[n * 8 + 4]) = ((const G64Meia *)p)[8]; }
#define gte_ldv0(a) gte64_ldv(0, a)
#define gte_ldv1(a) gte64_ldv(1, a)
#define gte_ldv2(a) gte64_ldv(2, a)
#define gte_ldv3(a, b, c) do { gte_ldv0(a); gte_ldv1(b); gte_ldv2(c); } while (0)
#define gte_ldv01(a, b) do { gte_ldv0(a); gte_ldv1(b); } while (0)
#define gte_ldv3c(a) do { const char *g_ = (const char *)(a); gte_ldv0(g_); gte_ldv1(g_ + 8); gte_ldv2(g_ + 16); } while (0)
#define gte_ldv01c(a) do { const char *g_ = (const char *)(a); gte_ldv0(g_); gte_ldv1(g_ + 8); } while (0)
#define gte_ldrgb(a) ((void)(GTE_D[6] = gte64_p(a)))
#define gte_ldrgb3(a, b, c) do { GTE_D[20] = gte64_p(a); GTE_D[21] = gte64_p(b); GTE_D[22] = gte64_p(c); GTE_D[6] = GTE_D[22]; } while (0)
#define gte_SetRGBfifo(a, b, c) do { GTE_D[20] = gte64_p(a); GTE_D[21] = gte64_p(b); GTE_D[22] = gte64_p(c); } while (0)
#define gte_lddp(p) ((void)(GTE_D[8] = (int16_t)(p)))
#define gte_ldsxy3(a, b, c) do { GTE_D[12] = (a); GTE_D[13] = (b); GTE_D[14] = (c); } while (0)
#define gte_ldsz3(a, b, c) do { GTE_D[17] = (uint16_t)(a); GTE_D[18] = (uint16_t)(b); GTE_D[19] = (uint16_t)(c); } while (0)
#define gte_ldsz4(a, b, c, d) do { GTE_D[16] = (uint16_t)(a); gte_ldsz3(b, c, d); } while (0)
#define gte_SetIR123(a, b, c) do { GTE_D[9] = (int16_t)(a); GTE_D[10] = (int16_t)(b); GTE_D[11] = (int16_t)(c); } while (0)
#define gte_SetMAC123(a, b, c) do { GTE_D[25] = (a); GTE_D[26] = (b); GTE_D[27] = (c); } while (0)
#define gte_ldlvl(v) do { const VECTOR *g_ = (const VECTOR *)(v); gte_SetIR123(g_->vx, g_->vy, g_->vz); } while (0)
#define gte_ldsv(v) do { const G64Meia *g_ = (const G64Meia *)(v); gte_SetIR123(g_[0], g_[1], g_[2]); } while (0)
#define gte_ldlv0(v) do { const VECTOR *g_ = (const VECTOR *)(v); G64_L(GTE_D[0]) = g_->vx; G64_H(GTE_D[0]) = g_->vy; G64_L(GTE_D[1]) = g_->vz; } while (0)
#define gte_ldopv1(v) do { const VECTOR *g_ = (const VECTOR *)(v); G64_L(GTE_C[0]) = g_->vx; G64_L(GTE_C[2]) = g_->vy; G64_L(GTE_C[4]) = g_->vz; } while (0)
#define gte_ldopv2(v) gte_ldlvl(v)
#define gte_ldopv1SV(v) do { const G64Meia *g_ = (const G64Meia *)(v); G64_L(GTE_C[0]) = g_[0]; G64_L(GTE_C[2]) = g_[1]; G64_L(GTE_C[4]) = g_[2]; } while (0)
#define gte_ldopv2SV(v) gte_ldsv(v)
#define gte_ldclmv(m) do { const G64Meia *g_ = (const G64Meia *)(m); gte_SetIR123(g_[0], g_[3], g_[6]); } while (0)
#define gte_stclmv(m) do { G64Meia *g_ = (G64Meia *)(m); g_[0] = GTE_D[9]; g_[3] = GTE_D[10]; g_[6] = GTE_D[11]; } while (0)
#define gte_SetRotMatrix(m) gte64_ldm(0, m)
#define gte_SetLightMatrix(m) gte64_ldm(1, m)
#define gte_SetColorMatrix(m) gte64_ldm(2, m)
#define gte_SetRii(a, b, c) do { GTE_C[0] = G64_XY(a, (a) >> 16); GTE_C[2] = G64_XY(b, (b) >> 16); G64_L(GTE_C[4]) = (c); } while (0)
#define gte_ldtr(x, y, z) do { GTE_C[5] = (x); GTE_C[6] = (y); GTE_C[7] = (z); } while (0)
#define gte_ldtx(x) ((void)(GTE_C[5] = (x)))
#define gte_ldty(x) ((void)(GTE_C[6] = (x)))
#define gte_ldtz(x) ((void)(GTE_C[7] = (x)))
#define gte_SetTransMatrix(m) do { const MATRIX *g_ = (const MATRIX *)(m); gte_ldtr(g_->t[0], g_->t[1], g_->t[2]); } while (0)
#define gte_SetTransVector(v) do { const VECTOR *g_ = (const VECTOR *)(v); gte_ldtr(g_->vx, g_->vy, g_->vz); } while (0)
#define gte_SetGeomOffset(x, y) do { GTE_C[24] = (uint32_t)(x) << 16; GTE_C[25] = (uint32_t)(y) << 16; } while (0)
#define gte_SetGeomScreen(h) ((void)(GTE_C[26] = (int16_t)(h)))
#define gte_SetBackColor(r, g, b) do { GTE_C[13] = (r) * 16; GTE_C[14] = (g) * 16; GTE_C[15] = (b) * 16; } while (0)
#define gte_SetFarColor(r, g, b) do { GTE_C[21] = (r) * 16; GTE_C[22] = (g) * 16; GTE_C[23] = (b) * 16; } while (0)
#define gte_SetDQA(a) ((void)(GTE_C[27] = (int16_t)(a)))
#define gte_SetDQB(a) ((void)(GTE_C[28] = (a)))
#define gte_stsxy(a) gte64_g(a, GTE_D[14])
#define gte_stsxy2(a) gte64_g(a, GTE_D[14])
#define gte_stsxy1(a) gte64_g(a, GTE_D[13])
#define gte_stsxy0(a) gte64_g(a, GTE_D[12])
#define gte_stsxy3(a, b, c) do { gte_stsxy0(a); gte_stsxy1(b); gte_stsxy2(c); } while (0)
#define gte_stsxy3c(a) do { char *g_ = (char *)(a); gte_stsxy3(g_, g_ + 4, g_ + 8); } while (0)
#define gte_stsxy01(a, b) do { gte_stsxy0(a); gte_stsxy1(b); } while (0)
#define gte_stsxy01c(a) do { char *g_ = (char *)(a); gte_stsxy01(g_, g_ + 4); } while (0)
#define GTE64_ST3(p, a, b, c) do { char *g_ = (char *)(p); gte_stsxy3(g_ + (a), g_ + (b), g_ + (c)); } while (0)
#define gte_stsxy3_f3(p) GTE64_ST3(p, 8, 12, 16)
#define gte_stsxy3_g3(p) GTE64_ST3(p, 8, 16, 24)
#define gte_stsxy3_ft3(p) GTE64_ST3(p, 8, 16, 24)
#define gte_stsxy3_gt3(p) GTE64_ST3(p, 8, 20, 32)
#define gte_stsxy3_f4(p) GTE64_ST3(p, 8, 12, 16)
#define gte_stsxy3_g4(p) GTE64_ST3(p, 8, 16, 24)
#define gte_stsxy3_ft4(p) GTE64_ST3(p, 8, 16, 24)
#define gte_stsxy3_gt4(p) GTE64_ST3(p, 8, 20, 32)
#define gte_strgb3_f3(p) gte_strgb((char *)(p) + 4)
#define GTE64_COR3(p, a, b, c) do { char *g_ = (char *)(p); gte_strgb3(g_ + (a), g_ + (b), g_ + (c)); } while (0)
#define gte_strgb3_g3(p) GTE64_COR3(p, 4, 12, 20)
#define gte_strgb3_g4(p) GTE64_COR3(p, 4, 12, 20)
#define gte_strgb3_gt3(p) GTE64_COR3(p, 4, 16, 28)
#define gte_strgb3_gt4(p) GTE64_COR3(p, 4, 16, 28)
#define gte_strgb(a) gte64_g(a, GTE_D[22])
#define gte_strgb3(a, b, c) do { gte64_g(a, GTE_D[20]); gte64_g(b, GTE_D[21]); gte64_g(c, GTE_D[22]); } while (0)
#define gte_stdp(a) (*(int32_t *)(a) = (int16_t)GTE_D[8])
#define gte_stflg(a) (*(int32_t *)(a) = GTE_C[31])
#define gte_stotz(a) (*(int32_t *)(a) = GTE_D[7])
#define gte_stopz(a) (*(int32_t *)(a) = GTE_D[24])
#define gte_stsz(a) (*(int32_t *)(a) = GTE_D[19])
#define gte_stszotz(a) (*(int32_t *)(a) = GTE_D[19] >> 2)
#define gte_stsz3(a, b, c) do { *(int32_t *)(a) = GTE_D[17]; *(int32_t *)(b) = GTE_D[18]; *(int32_t *)(c) = GTE_D[19]; } while (0)
#define gte_stsz3c(p) do { int32_t *g_ = (int32_t *)(p); gte_stsz3(g_, g_ + 1, g_ + 2); } while (0)
#define gte_stsz4(a, b, c, d) do { *(int32_t *)(a) = GTE_D[16]; gte_stsz3(b, c, d); } while (0)
#define gte_stlvl(v) do { VECTOR *g_ = (VECTOR *)(v); g_->vx = (int16_t)GTE_D[9]; g_->vy = (int16_t)GTE_D[10]; g_->vz = (int16_t)GTE_D[11]; } while (0)
#define gte_stlvnl(v) do { VECTOR *g_ = (VECTOR *)(v); g_->vx = GTE_D[25]; g_->vy = GTE_D[26]; g_->vz = GTE_D[27]; } while (0)
#define gte_stsv(v) do { G64Meia *g_ = (G64Meia *)(v); g_[0] = GTE_D[9]; g_[1] = GTE_D[10]; g_[2] = GTE_D[11]; } while (0)
#define gte_ReadRotMatrix(m) ReadRotMatrix(m)
#define gte_ReadLightMatrix(m) ReadLightMatrix(m)
#define gte_ReadColorMatrix(m) ReadColorMatrix(m)
#define gte_MulMatrix0(a, b, o) do { const G64Meia *b_ = (const G64Meia *)(b); G64Meia *o_ = (G64Meia *)(o); int i_; gte_SetRotMatrix(a); for (i_ = 0; i_ < 3; i_++) { gte_ldclmv(b_ + i_); gte_rtir(); gte_stclmv(o_ + i_); } } while (0)
/* gte_NOME() chama gte64_NOME(); a lista completa esta em gte64.h */
#define gte_rtps gte64_rtps
#define gte_rtps_b gte64_rtps
#define gte_rtpt gte64_rtpt
#define gte_rtpt_b gte64_rtpt
#define gte_nclip gte64_nclip
#define gte_nclip_b gte64_nclip
#define gte_avsz3 gte64_avsz3
#define gte_avsz3_b gte64_avsz3
#define gte_avsz4 gte64_avsz4
#define gte_avsz4_b gte64_avsz4
#define gte_op0 gte64_op0
#define gte_op12 gte64_op12
#define gte_sqr0 gte64_sqr0
#define gte_sqr12 gte64_sqr12
#define gte_rt gte64_rt
#define gte_rtv0 gte64_rtv0
#define gte_rtv1 gte64_rtv1
#define gte_rtv2 gte64_rtv2
#define gte_rtir gte64_rtir
#define gte_rtir_sf0 gte64_rtir_sf0
#define gte_rtv0tr gte64_rtv0tr
#define gte_rtv1tr gte64_rtv1tr
#define gte_rtv2tr gte64_rtv2tr
#define gte_rtirtr gte64_rtirtr
#define gte_ll gte64_ll
#define gte_llv0 gte64_llv0
#define gte_llv1 gte64_llv1
#define gte_llv2 gte64_llv2
#define gte_llir gte64_llir
#define gte_lc gte64_lc
#define gte_lcv0 gte64_lcv0
#define gte_lcv1 gte64_lcv1
#define gte_lcv2 gte64_lcv2
#define gte_lcir gte64_lcir
#define gte_lcv0bk gte64_lcv0bk
#define gte_lcirbk gte64_lcirbk
#define gte_ncs gte64_ncs
#define gte_nct gte64_nct
#define gte_nccs gte64_nccs
#define gte_ncct gte64_ncct
#define gte_ncct_b gte64_ncct
#define gte_nccs_b gte64_nccs
#define gte_rtv0tr_b gte64_rtv0tr
#define gte_rtir_b gte64_rtir
#define gte_rtv0_b gte64_rtv0
#define gte_gpf0_b gte64_gpf0
#define gte_gpf12_b gte64_gpf12
#define gte_gpl0_b gte64_gpl0
#define gte_gpl12_b gte64_gpl12
#define gte_dpcs_b gte64_dpcs
#define gte_ncds_b gte64_ncds
#define gte_ncs_b gte64_ncs
#define gte_ncds gte64_ncds
#define gte_ncdt gte64_ncdt
#define gte_cc gte64_cc
#define gte_cdp gte64_cdp
#define gte_dpcs gte64_dpcs
#define gte_dpct gte64_dpct
#define gte_dcpl gte64_dcpl
#define gte_intpl gte64_intpl
#define gte_gpf0 gte64_gpf0
#define gte_gpf12 gte64_gpf12
#define gte_gpl0 gte64_gpl0
#define gte_gpl12 gte64_gpl12
#endif
