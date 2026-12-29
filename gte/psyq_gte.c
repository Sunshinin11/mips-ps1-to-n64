/* As funcoes da libgte do PS1, com os mesmos numeros. Escritas para o N64 a partir do que cada uma faz; nao ha codigo da Sony aqui. */
#include "psyq_gte.h"
#include "psyq_gte.inc"

/* ---------------------------------------------------------------- angulos e raizes */
int rsin(int a) { return t_sen[a & 4095]; }
int rcos(int a) { return t_sen[(a & 4095) + 1024]; }
/* A tabela das rotacoes mudou entre versoes da biblioteca do PS1. Na 4.4 e parecidas e o seno exato (padrao). Nas mais antigas o segundo e o quarto quarto de
 * volta andam um passo adiantados (o cosseno de 0 e o de 1 sao iguais, o de 1023 ja e zero): para elas, compile com -DGTE64_SENO_ANTIGO. Com a tabela trocada
 * as matrizes saem ate 13 unidades diferentes. testes/confere_libgte.py diz qual e a do seu jogo. */
#ifdef GTE64_SENO_ANTIGO
#define CS(a, c, s) do { int a_ = (a), k_ = (a_ < 0 ? -a_ : a_) & 4095, q_ = k_ >> 10 & 1; s = t_sen[k_ + q_]; if (a_ < 0) s = -s; c = t_sen[k_ + 1025 - q_]; } while (0)
#else
#define CS(a, c, s) do { int k_ = (a) & 4095; s = t_sen[k_]; c = t_sen[k_ + 1024]; } while (0)
#endif
/* csin, ccos e catan do PS1 nao usam tabela de seno: giram um vetor em passos cada vez menores, com poucas casas. O erro delas (ate 6%) e mantido */
static const short t_passo[12] = { 511, 302, 159, 81, 41, 20, 10, 5, 3, 1, 0, 0 };
static void gira6(int z, int *s, int *c) {
    int i, x = 2487, y = 0; for (i = 0; i < 6; i++) { int a = y >> i, b = x >> i; if (z < 0) { x += a; y -= b; z += t_passo[i]; } else { x -= a; y += b; z -= t_passo[i]; } }
    *c = x - ((z * y) >> 12); *s = y + ((z * x) >> 12);
}
static int quarto(int a, int *n) { a &= 4095; *n = a >> 10; return *n == 1 ? 2047 - a : *n == 2 ? a - 2048 : *n == 3 ? 4095 - a : a; }
int csin(int a) { int n, s, c, k = quarto(a < 0 ? -a : a, &n); gira6(k, &s, &c); if (n > 1) s = -s; return a < 0 ? -s : s; }
int ccos(int a) { int n, s, c, k = quarto(a < 0 ? -a : a, &n); gira6(k, &s, &c); return n == 1 || n == 2 ? -c : c; }
static int razao(int32_t a, int32_t b) { return b ? a / b : 0; }
long ratan2(long y, long x) {
    int nx = x < 0, ny = y < 0, a; if (nx) x = -x; if (ny) y = -y;
    if (!x && !y) return 0;
    if (y < x) a = t_atan[y & 0x7FE00000 ? razao(y, x >> 10) : razao((uint32_t)y << 10, x)]; else a = 1024 - t_atan[x & 0x7FE00000 ? razao(x, y >> 10) : razao((uint32_t)x << 10, y)];
    if (nx) a = 2048 - a;
    return ny ? -a : a;
}
long catan(long a) { int i, x = 4096, y = a, z = 0; for (i = 0; i < 12; i++) { int p = y >> i, q = x >> i; if (y < 0) { x -= p; y += q; z -= t_passo[i]; } else { x += p; y -= q; z += t_passo[i]; } } return z; }
long catan2(long y, long x) { return ratan2(y, x); }
/* zeros a esquerda (ou uns, se negativo), arredondado para par, e a posicao na tabela de 1/64 */
static int zeros(int32_t a) { uint32_t u = a ^ (a >> 31); return u ? gte64_zeros(u) : 32; }
static int pos(int32_t a, int z) { return (z >= 24 ? (int32_t)((uint32_t)a << (z - 24)) : a >> (24 - z)) - 64; }
static long raiz(int32_t a, int sh) {
    int z = zeros(a); if (z == 32) return 0; z &= ~1;
    int i = pos(a, z); if (i < 0) return 0;                                                 /* negativo: no PS1 a leitura cai fora da tabela */
    return (uint32_t)(t_raiz[i] << ((31 - z) >> 1)) >> sh;
}
long SquareRoot0(long a) { return raiz(a, 12); }
long SquareRoot12(long a) { return raiz(a, 6); }
long InvSquareRoot(long a, long *b, long *c) { int z = zeros(a); if (z == 32 || z == 0) return -1; z &= ~1; int i = pos(a, z); if (i < 0) return -1; *c = (31 - z) >> 1; *b = t_rinv[i]; return 1; }
static int32_t normal(int32_t *v) {
    int x = (int16_t)v[0], y = (int16_t)v[1], z = (int16_t)v[2]; int32_t q = (int32_t)((uint32_t)(x * x) + (uint32_t)(y * y) + (uint32_t)(z * z));
    int lz = zeros(q) & ~1, i = pos(q, lz), f = i >= 0 && i < 192 ? t_rinv[i] : 0; lz = ((31 - lz) >> 1) & 31;
    v[0] = (x * f) >> lz; v[1] = (y * f) >> lz; v[2] = (z * f) >> lz; return q;
}
long VectorNormal(VECTOR *v, VECTOR *o) { int32_t t[3] = { v->vx, v->vy, v->vz }; long q = normal(t); o->vx = t[0]; o->vy = t[1]; o->vz = t[2]; return q; }
long VectorNormalS(VECTOR *v, SVECTOR *o) { int32_t t[3] = { v->vx, v->vy, v->vz }; long q = normal(t); o->vx = t[0]; o->vy = t[1]; o->vz = t[2]; return q; }
long VectorNormalSS(SVECTOR *v, SVECTOR *o) { int32_t t[3] = { v->vx, v->vy, v->vz }; long q = normal(t); o->vx = t[0]; o->vy = t[1]; o->vz = t[2]; return q; }
void Square0(VECTOR *v, VECTOR *o) { gte_ldlvl(v); gte64_sqr0(); gte_stlvnl(o); }
void Square12(VECTOR *v, VECTOR *o) { gte_ldlvl(v); gte64_sqr12(); gte_stlvnl(o); }
static void vetorial(VECTOR *a, VECTOR *b, VECTOR *o, int s) {
    int ax = (int16_t)a->vx, ay = (int16_t)a->vy, az = (int16_t)a->vz, bx = (int16_t)b->vx, by = (int16_t)b->vy, bz = (int16_t)b->vz;
    o->vx = ((int64_t)(ay * bz) - az * by) >> s; o->vy = ((int64_t)(az * bx) - ax * bz) >> s; o->vz = ((int64_t)(ax * by) - ay * bx) >> s;
}
void OuterProduct0(VECTOR *a, VECTOR *b, VECTOR *o) { vetorial(a, b, o, 0); }
void OuterProduct12(VECTOR *a, VECTOR *b, VECTOR *o) { vetorial(a, b, o, 12); }

/* ---------------------------------------------------------------- matrizes */
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m) {
    int sx, cx, sy, cy, sz, cz, t; CS(r->vx, cx, sx); CS(r->vy, cy, sy); CS(r->vz, cz, sz);
    m->m[0][2] = sy; m->m[1][2] = -(cy * sx) >> 12; m->m[2][2] = (cy * cx) >> 12; m->m[0][0] = (cz * cy) >> 12; m->m[0][1] = -(sz * cy) >> 12;
    t = (cz * -sy) >> 12; m->m[1][0] = ((sz * cx) >> 12) - ((t * sx) >> 12); m->m[2][0] = ((sz * sx) >> 12) + ((t * cx) >> 12);
    t = (sz * -sy) >> 12; m->m[1][1] = ((cz * cx) >> 12) + ((t * sx) >> 12); m->m[2][1] = ((cz * sx) >> 12) - ((t * cx) >> 12); return m;
}
MATRIX *RotMatrixYXZ(SVECTOR *r, MATRIX *m) {
    int sx, cx, sy, cy, sz, cz; CS(r->vx, cx, sx); CS(r->vy, cy, sy); CS(r->vz, cz, sz); int a = (sy * sx) >> 12, b = (cy * sx) >> 12;
    m->m[0][0] = ((cy * cz) >> 12) + ((a * sz) >> 12); m->m[0][1] = ((a * cz) >> 12) - ((cy * sz) >> 12); m->m[0][2] = (sy * cx) >> 12;
    m->m[1][0] = (cx * sz) >> 12; m->m[1][1] = (cx * cz) >> 12; m->m[1][2] = -sx;
    m->m[2][0] = ((b * sz) >> 12) - ((sy * cz) >> 12); m->m[2][1] = ((sy * sz) >> 12) + ((b * cz) >> 12); m->m[2][2] = (cy * cx) >> 12; return m;
}
MATRIX *RotMatrixZYX(SVECTOR *r, MATRIX *m) {
    int sx, cx, sy, cy, sz, cz; CS(r->vx, cx, sx); CS(r->vy, cy, sy); CS(r->vz, cz, sz); int a = (sy * sx) >> 12, b = (sy * cx) >> 12;
    m->m[0][0] = (cz * cy) >> 12; m->m[0][1] = ((cz * a) >> 12) - ((sz * cx) >> 12); m->m[0][2] = ((cz * b) >> 12) + ((sz * sx) >> 12);
    m->m[1][0] = (sz * cy) >> 12; m->m[1][1] = ((sz * a) >> 12) + ((cz * cx) >> 12); m->m[1][2] = ((sz * b) >> 12) - ((cz * sx) >> 12);
    m->m[2][0] = -sy; m->m[2][1] = (cy * sx) >> 12; m->m[2][2] = (cy * cx) >> 12; return m;
}
/* as versoes _gte: mesma matriz, mas esta arredonda em outra ordem (ate 3 unidades) */
MATRIX *RotMatrix_gte(SVECTOR *r, MATRIX *m) {
    int sx, cx, sy, cy, sz, cz; CS(r->vx, cx, sx); CS(r->vy, cy, sy); CS(r->vz, cz, sz); int a = (sx * sy) >> 12, b = (cx * sy) >> 12;
    m->m[0][0] = (cz * cy) >> 12; m->m[0][1] = -((sz * cy) >> 12); m->m[0][2] = sy;
    m->m[1][0] = ((cx * sz) >> 12) + ((cz * a) >> 12); m->m[1][1] = ((cx * cz) >> 12) - ((sz * a) >> 12); m->m[1][2] = -((cy * sx) >> 12);
    m->m[2][0] = ((sx * sz) >> 12) - ((cz * b) >> 12); m->m[2][1] = ((sx * cz) >> 12) + ((sz * b) >> 12); m->m[2][2] = (cy * cx) >> 12; return m;
}
MATRIX *RotMatrixZYX_gte(SVECTOR *r, MATRIX *m) { return RotMatrixZYX(r, m); }
MATRIX *RotMatrixYXZ_gte(SVECTOR *r, MATRIX *m) { return RotMatrixYXZ(r, m); }
static void gira(short *a, short *b, int ang, int k) { int c, s; CS(ang, c, s); s *= k; for (int i = 0; i < 3; i++) { int x = a[i], y = b[i]; a[i] = (c * x + s * y) >> 12; b[i] = (c * y - s * x) >> 12; } }
MATRIX *RotMatrixX(long r, MATRIX *m) { gira(m->m[1], m->m[2], r, -1); return m; }
MATRIX *RotMatrixY(long r, MATRIX *m) { gira(m->m[0], m->m[2], r, 1); return m; }
MATRIX *RotMatrixZ(long r, MATRIX *m) { gira(m->m[0], m->m[1], r, -1); return m; }
MATRIX *TransMatrix(MATRIX *m, VECTOR *v) { m->t[0] = v->vx; m->t[1] = v->vy; m->t[2] = v->vz; return m; }
#define VEZES(a, b) ((int32_t)((uint32_t)(int)(a) * (uint32_t)(b)) >> 12)
MATRIX *ScaleMatrix(MATRIX *m, VECTOR *v) { for (int i = 0; i < 3; i++) { m->m[i][0] = VEZES(m->m[i][0], v->vx); m->m[i][1] = VEZES(m->m[i][1], v->vy); m->m[i][2] = VEZES(m->m[i][2], v->vz); } return m; }
MATRIX *ScaleMatrixL(MATRIX *m, VECTOR *v) { long k[3] = { v->vx, v->vy, v->vz }; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) m->m[i][j] = VEZES(m->m[i][j], k[i]); return m; }
MATRIX *TransposeMatrix(MATRIX *m, MATRIX *o) { MATRIX t = *m; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) o->m[i][j] = t.m[j][i]; return o; }
static inline int sat16(int64_t v) { return v < -32768 ? -32768 : v > 32767 ? 32767 : (int)v; }
static inline int64_t linha(const short *m, int x, int y, int z) { return ((int64_t)(m[0] * x) + m[1] * y + m[2] * z) >> 12; }
static void mul(const short a[3][3], const short b[3][3], short o[3][3]) {
    short r[3][3]; for (int j = 0; j < 3; j++) { int x = b[0][j], y = b[1][j], z = b[2][j]; for (int i = 0; i < 3; i++) r[i][j] = sat16(linha(a[i], x, y, z)); }
    __builtin_memcpy(o, r, sizeof r);
}
static void mat_le(int n, short m[3][3]) { for (int i = 0; i < 9; i++) m[i / 3][i % 3] = i & 1 ? G64_H(GTE_C[n * 8 + (i >> 1)]) : G64_L(GTE_C[n * 8 + (i >> 1)]); }
/* como no PS1, multiplicar deixa a primeira matriz carregada como a de rotacao */
MATRIX *MulMatrix0(MATRIX *a, MATRIX *b, MATRIX *o) { gte64_ldm(0, a); mul(a->m, b->m, o->m); return o; }
MATRIX *MulMatrix(MATRIX *a, MATRIX *b) { return MulMatrix0(a, b, a); }
MATRIX *MulMatrix2(MATRIX *a, MATRIX *b) { return MulMatrix0(a, b, b); }
MATRIX *MulRotMatrix0(MATRIX *b, MATRIX *o) { short r[3][3]; mat_le(0, r); mul(r, b->m, o->m); return o; }
MATRIX *MulRotMatrix(MATRIX *b) { return MulRotMatrix0(b, b); }
MATRIX *SetMulMatrix(MATRIX *a, MATRIX *b) { MATRIX t; mul(a->m, b->m, t.m); gte64_ldm(0, &t); return a; }
MATRIX *CompMatrix(MATRIX *a, MATRIX *b, MATRIX *o) {
    long t[3]; for (int i = 0; i < 3; i++) t[i] = (int32_t)linha(a->m[i], (int16_t)b->t[0], (int16_t)b->t[1], (int16_t)b->t[2]) + a->t[i];
    gte64_ldm(0, a); mul(a->m, b->m, o->m); o->t[0] = t[0]; o->t[1] = t[1]; o->t[2] = t[2]; return o;
}
VECTOR *ApplyRotMatrix(SVECTOR *v, VECTOR *o) { gte_ldv0(v); gte64_rtv0(); gte_stlvl(o); return o; }
VECTOR *ApplyMatrix(MATRIX *m, SVECTOR *v, VECTOR *o) { gte64_ldm(0, m); gte_ldv0(v); gte64_rtv0(); gte_stlvnl(o); return o; }
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v, SVECTOR *o) { gte64_ldm(0, m); gte_ldv0(v); gte64_rtv0(); gte_stsv(o); return o; }
VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v, VECTOR *o) {                                    /* 32 bits de entrada, em duas partes de 15 como no PS1 (o arredondamento e esse) */
    const long k[3] = { v->vx, v->vy, v->vz }; int a[3], b[3]; long r[3]; gte64_ldm(0, m);
    for (int i = 0; i < 3; i++) { int32_t x = k[i]; if (x < 0) { x = -(uint32_t)x; a[i] = (int16_t)-(x >> 15); b[i] = -(x & 0x7FFF); } else { a[i] = (int16_t)(x >> 15); b[i] = x & 0x7FFF; } }
    for (int i = 0; i < 3; i++) { const short *l = m->m[i]; r[i] = (int32_t)((uint32_t)(l[0] * a[0] + l[1] * a[1] + l[2] * a[2]) << 3) + (int32_t)linha(l, b[0], b[1], b[2]); }
    o->vx = r[0]; o->vy = r[1]; o->vz = r[2]; return o;
}
VECTOR *ApplyRotMatrixLV(VECTOR *v, VECTOR *o) { MATRIX m; mat_le(0, m.m); return ApplyMatrixLV(&m, v, o); }
void LoadAverage0(VECTOR *a, VECTOR *b, long p, long q, VECTOR *o) { gte_lddp(p); gte_ldlvl(a); gte64_gpf0(); gte_lddp(q); gte_ldlvl(b); gte64_gpl0(); gte_stlvl(o); }
void LoadAverage12(VECTOR *a, VECTOR *b, long p, long q, VECTOR *o) { gte_lddp(p); gte_ldlvl(a); gte64_gpf12(); gte_lddp(q); gte_ldlvl(b); gte64_gpl12(); gte_stlvl(o); }
void LoadAverageShort0(SVECTOR *a, SVECTOR *b, long p, long q, SVECTOR *o) { gte_lddp(p); gte_ldsv(a); gte64_gpf0(); gte_lddp(q); gte_ldsv(b); gte64_gpl0(); gte_stsv(o); }
void LoadAverageShort12(SVECTOR *a, SVECTOR *b, long p, long q, SVECTOR *o) { gte_lddp(p); gte_ldsv(a); gte64_gpf12(); gte_lddp(q); gte_ldsv(b); gte64_gpl12(); gte_stsv(o); }
/* endireita uma matriz: a linha n fica como esta, as outras viram perpendiculares a ela; todas com tamanho 4096 */
static MATRIX *direita(MATRIX *m, MATRIX *o, int n) {
    VECTOR v[3]; int i, a = n, b = (n + 1) % 3, c = (n + 2) % 3; if (n == 2) a = 2, b = 0, c = 1;
    for (i = 0; i < 3; i++) { v[i].vx = m->m[i][0]; v[i].vy = m->m[i][1]; v[i].vz = m->m[i][2]; }
    OuterProduct12(&v[a], &v[b], &v[c]); OuterProduct12(&v[c == 2 ? 1 : c], &v[c == 2 ? 2 : a], &v[c == 2 ? 0 : b]);
    for (i = 0; i < 3; i++) { VectorNormal(&v[i], &v[i]); o->m[i][0] = v[i].vx; o->m[i][1] = v[i].vy; o->m[i][2] = v[i].vz; } return o;
}
MATRIX *MatrixNormal_0(MATRIX *m, MATRIX *o) { return direita(m, o, 0); }
MATRIX *MatrixNormal_1(MATRIX *m, MATRIX *o) { return direita(m, o, 1); }
MATRIX *MatrixNormal_2(MATRIX *m, MATRIX *o) { return direita(m, o, 2); }
MATRIX *MatrixNormal(MATRIX *m, MATRIX *o) { return direita(m, o, 0); }
static uint32_t s_pilha[20][8]; static int s_topo;
void PushMatrix(void) { if (s_topo < 20) { for (int i = 0; i < 8; i++) s_pilha[s_topo][i] = GTE_C[i]; s_topo++; } }
void PopMatrix(void) { if (s_topo > 0) { s_topo--; for (int i = 0; i < 8; i++) GTE_C[i] = s_pilha[s_topo][i]; } }
static void devolve(int n, MATRIX *m) { mat_le(n, m->m); for (int i = 0; i < 3; i++) m->t[i] = GTE_C[n * 8 + 5 + i]; }
void ReadRotMatrix(MATRIX *m) { devolve(0, m); }
void ReadLightMatrix(MATRIX *m) { devolve(1, m); }
void ReadColorMatrix(MATRIX *m) { devolve(2, m); }

/* ---------------------------------------------------------------- camera, luz e campos soltos */
void InitGeom(void) { GTE_C[29] = 341; GTE_C[30] = 256; gte_SetGeomScreen(1000); gte_SetDQA(-0x1062); gte_SetDQB(0x1400000); gte_SetGeomOffset(0, 0); }
void SetGeomOffset(long x, long y) { gte_SetGeomOffset(x, y); }
void SetGeomScreen(long h) { gte_SetGeomScreen(h); }
void ReadGeomOffset(long *x, long *y) { *x = (int32_t)GTE_C[24] >> 16; *y = (int32_t)GTE_C[25] >> 16; }
long ReadGeomScreen(void) { return (int16_t)GTE_C[26]; }
void SetRotMatrix(MATRIX *m) { gte64_ldm(0, m); }
void SetLightMatrix(MATRIX *m) { gte64_ldm(1, m); }
void SetColorMatrix(MATRIX *m) { gte64_ldm(2, m); }
void SetTransMatrix(MATRIX *m) { gte_SetTransMatrix(m); }
void SetTransVector(VECTOR *v) { gte_SetTransVector(v); }
void SetBackColor(long r, long g, long b) { gte_SetBackColor(r, g, b); }
void SetFarColor(long r, long g, long b) { gte_SetFarColor(r, g, b); }
void SetFogNear(long a, long h) { gte_SetDQA(h ? -(a * 320) / h : 0); gte_SetDQB(0x1400000); }
void SetFogNearFar(long a, long b, long h) { if (b - a >= 100) { long k = ((-a * b) / (b - a) << 8) / h; gte_SetDQA(k < -32768 ? -32768 : k > 32767 ? 32767 : k); gte_SetDQB((b << 12) / (b - a) << 12); } }
void SetFogFar(long a, long h) { SetFogNearFar(a * 2 / 10, a, h); }
void SetDQA(long a) { gte_SetDQA(a); }
void SetDQB(long a) { gte_SetDQB(a); }
void SetVertex0(SVECTOR *v) { gte_ldv0(v); }
void SetVertex1(SVECTOR *v) { gte_ldv1(v); }
void SetVertex2(SVECTOR *v) { gte_ldv2(v); }
void SetVertexTri(SVECTOR *a, SVECTOR *b, SVECTOR *c) { gte_ldv3(a, b, c); }
void SetRGBcd(CVECTOR *c) { gte_ldrgb(c); }
void SetRGBfifo(CVECTOR *a, CVECTOR *b, CVECTOR *c) { gte_SetRGBfifo(a, b, c); }
void SetIR0(long a) { gte_lddp(a); }
void SetIR123(long a, long b, long c) { gte_SetIR123(a, b, c); }
void SetSZfifo3(long a, long b, long c) { gte_ldsz3(a, b, c); }
void SetSZfifo4(long a, long b, long c, long d) { gte_ldsz4(a, b, c, d); }
void SetSXSYfifo(long a, long b, long c) { gte_ldsxy3(a, b, c); }
void SetRii(long a, long b, long c) { gte_SetRii(a, b, c); }
void SetMAC123(long a, long b, long c) { gte_SetMAC123(a, b, c); }

/* ---------------------------------------------------------------- projecao */
#define FLG ((int32_t)GTE_C[31])
long RotTransPers(SVECTOR *a, long *s, long *p, long *f) { gte_ldv0(a); gte64_rtps(); gte_stsxy(s); gte_stdp(p); *f = FLG; return GTE_D[19] >> 2; }
long RotTransPers3(SVECTOR *a, SVECTOR *b, SVECTOR *c, long *s0, long *s1, long *s2, long *p, long *f) { gte_ldv3(a, b, c); gte64_rtpt(); gte_stsxy3(s0, s1, s2); gte_stdp(p); *f = FLG; return GTE_D[19] >> 2; }
long RotTransPers4(SVECTOR *a, SVECTOR *b, SVECTOR *c, SVECTOR *d, long *s0, long *s1, long *s2, long *s3, long *p, long *f) { long g; RotTransPers3(a, b, c, s0, s1, s2, p, &g); long z = RotTransPers(d, s3, p, f); *f |= g; return z; }
long RotAverage3(SVECTOR *a, SVECTOR *b, SVECTOR *c, long *s0, long *s1, long *s2, long *p, long *f) { RotTransPers3(a, b, c, s0, s1, s2, p, f); gte64_avsz3(); return GTE_D[7]; }
long RotAverage4(SVECTOR *a, SVECTOR *b, SVECTOR *c, SVECTOR *d, long *s0, long *s1, long *s2, long *s3, long *p, long *f) { RotTransPers4(a, b, c, d, s0, s1, s2, s3, p, f); gte64_avsz4(); return GTE_D[7]; }
long RotAverageNclip3(SVECTOR *a, SVECTOR *b, SVECTOR *c, long *s0, long *s1, long *s2, long *p, long *z, long *f) {
    gte_ldv3(a, b, c); gte64_rtpt(); *f = FLG; gte64_nclip(); long n = (int32_t)GTE_D[24]; if (n <= 0) return n;
    gte_stsxy3(s0, s1, s2); gte_stdp(p); gte64_avsz3(); gte_stotz(z); return n;
}
long RotAverageNclip4(SVECTOR *a, SVECTOR *b, SVECTOR *c, SVECTOR *d, long *s0, long *s1, long *s2, long *s3, long *p, long *z, long *f) {
    gte_ldv3(a, b, c); gte64_rtpt(); long g = *f = FLG; gte64_nclip(); long n = (int32_t)GTE_D[24]; if (n <= 0) return n;
    gte_stsxy3(s0, s1, s2); gte_ldv0(d); gte64_rtps(); gte_stsxy(s3); gte_stdp(p); *f = FLG | g; gte64_avsz4(); gte_stotz(z); return n;
}
long RotAverageNclipColorCol3(SVECTOR *a, SVECTOR *b, SVECTOR *c, SVECTOR *na, SVECTOR *nb, SVECTOR *nc, CVECTOR *k, long *s0, long *s1, long *s2, CVECTOR *k0, CVECTOR *k1, CVECTOR *k2, long *z, long *f) {
    gte_ldv3(a, b, c); gte64_rtpt(); *f = FLG; gte64_nclip(); long n = (int32_t)GTE_D[24]; if (n <= 0) return n;
    gte_ldv3(na, nb, nc); gte_ldrgb(k); gte64_ncct(); gte_stsxy3(s0, s1, s2); gte_strgb3(k0, k1, k2); gte64_avsz3(); gte_stotz(z); return n;
}
void RotTrans(SVECTOR *a, VECTOR *o, long *f) { gte_ldv0(a); gte64_rtv0tr(); gte_stlvnl(o); *f = FLG; }
void RotTransSV(SVECTOR *a, SVECTOR *o, long *f) { gte_ldv0(a); gte64_rtv0tr(); gte_stsv(o); *f = FLG; }
long NormalClipS(void) { gte64_nclip(); return (int32_t)GTE_D[24]; }
long NormalClip(long a, long b, long c) { gte_ldsxy3(a, b, c); return NormalClipS(); }
long AverageSZ3(void) { gte64_avsz3(); return GTE_D[7]; }
long AverageSZ4(void) { gte64_avsz4(); return GTE_D[7]; }
long AverageZ3(long a, long b, long c) { gte_ldsz3(a, b, c); return AverageSZ3(); }
long AverageZ4(long a, long b, long c, long d) { gte_ldsz4(a, b, c, d); return AverageSZ4(); }

/* ---------------------------------------------------------------- cor */
void LocalLight(SVECTOR *n, VECTOR *o) { gte_ldv0(n); gte64_ll(); gte_stlvl(o); }
void NormalColor(SVECTOR *n, CVECTOR *o) { gte_ldv0(n); gte64_ncs(); gte_strgb(o); }
void NormalColor3(SVECTOR *a, SVECTOR *b, SVECTOR *c, CVECTOR *o0, CVECTOR *o1, CVECTOR *o2) { gte_ldv3(a, b, c); gte64_nct(); gte_strgb3(o0, o1, o2); }
void NormalColorDpq(SVECTOR *n, CVECTOR *c, long p, CVECTOR *o) { gte_ldv0(n); gte_ldrgb(c); gte_lddp(p); gte64_ncds(); gte_strgb(o); }
void NormalColorDpq3(SVECTOR *a, SVECTOR *b, SVECTOR *c, CVECTOR *k, long p, CVECTOR *o0, CVECTOR *o1, CVECTOR *o2) { gte_ldv3(a, b, c); gte_ldrgb(k); gte_lddp(p); gte64_ncdt(); gte_strgb3(o0, o1, o2); }
void NormalColorCol(SVECTOR *n, CVECTOR *c, CVECTOR *o) { gte_ldv0(n); gte_ldrgb(c); gte64_nccs(); gte_strgb(o); }
void NormalColorCol3(SVECTOR *a, SVECTOR *b, SVECTOR *c, CVECTOR *k, CVECTOR *o0, CVECTOR *o1, CVECTOR *o2) { gte_ldv3(a, b, c); gte_ldrgb(k); gte64_ncct(); gte_strgb3(o0, o1, o2); }
void ColorDpq(VECTOR *l, CVECTOR *c, long p, CVECTOR *o) { gte_ldlvl(l); gte_ldrgb(c); gte_lddp(p); gte64_cdp(); gte_strgb(o); }
void ColorCol(VECTOR *l, CVECTOR *c, CVECTOR *o) { gte_ldlvl(l); gte_ldrgb(c); gte64_cc(); gte_strgb(o); }
void DpqColor(CVECTOR *c, long p, CVECTOR *o) { gte_ldrgb(c); gte_lddp(p); gte64_dpcs(); gte_strgb(o); }
void DpqColor3(CVECTOR *a, CVECTOR *b, CVECTOR *c, long p, CVECTOR *o0, CVECTOR *o1, CVECTOR *o2) { gte_ldrgb3(a, b, c); gte_lddp(p); gte64_dpct(); gte_strgb3(o0, o1, o2); }
void Intpl(SVECTOR *a, long p, CVECTOR *o) { gte_ldsv(a); gte_lddp(p); gte64_intpl(); gte_strgb(o); }

/* ---------------------------------------------------------------- o resto da libgte */
#define SZ4 (GTE_D[19] >> 2)
long RotTransPers_nom(SVECTOR *a) { gte_ldv0(a); gte64_rtps(); return SZ4; }
long RotTransPers3_nom(SVECTOR *a, SVECTOR *b, SVECTOR *c) { gte_ldv3(a, b, c); gte64_rtpt(); return SZ4; }
long RotTransPers4_nom(SVECTOR *a, SVECTOR *b, SVECTOR *c, SVECTOR *d) { RotTransPers3_nom(a, b, c); return RotTransPers_nom(d); }
void RotTrans_nom(SVECTOR *a) { gte_ldv0(a); gte64_rtv0tr(); }
long RotAverage3_nom(SVECTOR *a, SVECTOR *b, SVECTOR *c) { RotTransPers3_nom(a, b, c); gte64_avsz3(); return GTE_D[7]; }
long RotNclip3_nom(SVECTOR *a, SVECTOR *b, SVECTOR *c) { RotTransPers3_nom(a, b, c); return NormalClipS(); }
long RotAverageNclip3_nom(SVECTOR *a, SVECTOR *b, SVECTOR *c) { long n = RotNclip3_nom(a, b, c); if (n > 0) gte64_avsz3(); return n; }
long RotAverageNclipColorCol3_nom(SVECTOR *a, SVECTOR *b, SVECTOR *c, SVECTOR *na, SVECTOR *nb, SVECTOR *nc, CVECTOR *k) { long n = RotAverageNclip3_nom(a, b, c); if (n > 0) { gte_ldv3(na, nb, nc); gte_ldrgb(k); gte64_ncct(); } return n; }
long RotAverageNclipColorDpq3_nom(SVECTOR *a, SVECTOR *b, SVECTOR *c, SVECTOR *na, SVECTOR *nb, SVECTOR *nc, CVECTOR *k) { long n = RotAverageNclip3_nom(a, b, c); if (n > 0) { gte_ldv3(na, nb, nc); gte_ldrgb(k); gte64_ncdt(); } return n; }
long RotColorDpq_nom(SVECTOR *a, SVECTOR *n, CVECTOR *k) { long z = RotTransPers_nom(a); gte_ldv0(n); gte_ldrgb(k); gte64_ncds(); return z; }
long RotColorDpq3_nom(SVECTOR *a, SVECTOR *b, SVECTOR *c, SVECTOR *na, SVECTOR *nb, SVECTOR *nc, CVECTOR *k) { long z = RotTransPers3_nom(a, b, c); gte_ldv3(na, nb, nc); gte_ldrgb(k); gte64_ncdt(); return z; }
long RotNclip3(SVECTOR *a, SVECTOR *b, SVECTOR *c, long *s0, long *s1, long *s2, long *p, long *z, long *f) { gte_ldv3(a, b, c); gte64_rtpt(); *f = FLG; long n = NormalClipS(); if (n <= 0) return n; gte_stsxy3(s0, s1, s2); gte_stdp(p); *z = SZ4; return n; }
long RotNclip4(SVECTOR *a, SVECTOR *b, SVECTOR *c, SVECTOR *d, long *s0, long *s1, long *s2, long *s3, long *p, long *z, long *f) { long n = RotNclip3(a, b, c, s0, s1, s2, p, z, f), g = *f; if (n <= 0) return n; *z = RotTransPers(d, s3, p, f); *f |= g; return n; }
long RotAverageNclipColorDpq3(SVECTOR *a, SVECTOR *b, SVECTOR *c, SVECTOR *na, SVECTOR *nb, SVECTOR *nc, CVECTOR *k, long *s0, long *s1, long *s2, CVECTOR *k0, CVECTOR *k1, CVECTOR *k2, long *z, long *f) {
    gte_ldv3(a, b, c); gte64_rtpt(); *f = FLG; long n = NormalClipS(); if (n <= 0) return n; gte_ldv3(na, nb, nc); gte_ldrgb(k); gte64_ncdt(); gte_stsxy3(s0, s1, s2); gte_strgb3(k0, k1, k2); gte64_avsz3(); gte_stotz(z); return n;
}
long RotColorDpq(SVECTOR *a, SVECTOR *n, CVECTOR *k, long *s, CVECTOR *o, long *f) { gte_ldv0(a); gte64_rtps(); *f = FLG; gte_stsxy(s); long z = SZ4; gte_ldv0(n); gte_ldrgb(k); gte64_ncds(); gte_strgb(o); return z; }
long RotColorDpq3(SVECTOR *a, SVECTOR *b, SVECTOR *c, SVECTOR *na, SVECTOR *nb, SVECTOR *nc, CVECTOR *k, long *s0, long *s1, long *s2, CVECTOR *k0, CVECTOR *k1, CVECTOR *k2, long *f) { gte_ldv3(a, b, c); gte64_rtpt(); *f = FLG; gte_stsxy3(s0, s1, s2); long z = SZ4; gte_ldv3(na, nb, nc); gte_ldrgb(k); gte64_ncdt(); gte_strgb3(k0, k1, k2); return z; }
void RotTransPersN(SVECTOR *v, DVECTOR *s, unsigned short *sz, unsigned short *p, unsigned short *f, long n) { for (; n > 0; n--, v++, s++) { gte_ldv0(v); gte64_rtps(); gte_stsxy(s); *sz++ = GTE_D[19]; *p++ = GTE_D[8]; *f++ = GTE_C[31] >> 12; } }
void RotTransPers3N(SVECTOR *v, DVECTOR *s, unsigned short *sz, unsigned short *f, long n) { for (; n > 0; n--, v += 3, s += 3) { gte_ldv3(v, v + 1, v + 2); gte64_rtpt(); gte_stsxy3(s, s + 1, s + 2); *sz++ = GTE_D[17]; *sz++ = GTE_D[18]; *sz++ = GTE_D[19]; *f++ = GTE_C[31] >> 12; } }
/* desloca primeiro, gira depois */
static void solta_t(long *t) { for (int i = 0; i < 3; i++) t[i] = GTE_C[5 + i], GTE_C[5 + i] = 0; } static void volta_t(const long *t) { for (int i = 0; i < 3; i++) GTE_C[5 + i] = t[i]; }
static SVECTOR anda(const SVECTOR *a, const long *t) { SVECTOR o = { a->vx + t[0], a->vy + t[1], a->vz + t[2] }; return o; }
long TransRotPers(SVECTOR *a, long *s, long *p, long *f) { long t[3]; solta_t(t); SVECTOR v = anda(a, t); long z = RotTransPers(&v, s, p, f); volta_t(t); return z; }
long TransRotPers3(SVECTOR *a, SVECTOR *b, SVECTOR *c, long *s0, long *s1, long *s2, long *p, long *f) { long t[3]; solta_t(t); SVECTOR u = anda(a, t), v = anda(b, t), w = anda(c, t); long z = RotTransPers3(&u, &v, &w, s0, s1, s2, p, f); volta_t(t); return z; }
void TransRot_32(VECTOR *a, VECTOR *o, long *f) { VECTOR v = { a->vx + (int32_t)GTE_C[5], a->vy + (int32_t)GTE_C[6], a->vz + (int32_t)GTE_C[7] }; ApplyRotMatrixLV(&v, o); *f = 0; }
/* as outras ordens de giro: produto das tres rotacoes simples */
static MATRIX *ordem(SVECTOR *r, MATRIX *m, int a, int b, int c) {
    short k[3][3][3]; for (int e = 0; e < 3; e++) { int s, co; CS(e == 0 ? r->vx : e == 1 ? r->vy : r->vz, co, s); int i = (e + 1) % 3, j = (e + 2) % 3; for (int q = 0; q < 9; q++) k[e][q / 3][q % 3] = 0; k[e][e][e] = 4096; k[e][i][i] = k[e][j][j] = co; k[e][i][j] = -s; k[e][j][i] = s; }
    short t[3][3]; mul(k[a], k[b], t); mul(t, k[c], m->m); return m;
}
MATRIX *RotMatrixC(SVECTOR *r, MATRIX *m) { return RotMatrix(r, m); }
MATRIX *RotMatrixXZY(SVECTOR *r, MATRIX *m) { return ordem(r, m, 0, 2, 1); }
MATRIX *RotMatrixYZX(SVECTOR *r, MATRIX *m) { return ordem(r, m, 1, 2, 0); }
MATRIX *RotMatrixZXY(SVECTOR *r, MATRIX *m) { return ordem(r, m, 2, 0, 1); }
MATRIX *SetMulRotMatrix(MATRIX *m) { MATRIX a; mat_le(0, a.m); mul(a.m, m->m, a.m); gte64_ldm(0, &a); return m; }
VECTOR *SquareSL0(SVECTOR *v, VECTOR *o) { gte_ldsv(v); gte64_sqr0(); gte_stlvnl(o); return o; }
VECTOR *SquareSL12(SVECTOR *v, VECTOR *o) { gte_ldsv(v); gte64_sqr12(); gte_stlvnl(o); return o; }
SVECTOR *SquareSS0(SVECTOR *v, SVECTOR *o) { gte_ldsv(v); gte64_sqr0(); gte_stsv(o); return o; }
SVECTOR *SquareSS12(SVECTOR *v, SVECTOR *o) { gte_ldsv(v); gte64_sqr12(); gte_stsv(o); return o; }
void ReadRGBfifo(CVECTOR *a, CVECTOR *b, CVECTOR *c) { gte_strgb3(a, b, c); }
void ReadSXSYfifo(long *a, long *b, long *c) { gte_stsxy3(a, b, c); }
void ReadSZfifo3(long *a, long *b, long *c) { gte_stsz3(a, b, c); }
void ReadSZfifo4(long *x, long *a, long *b, long *c) { gte_stsz4(x, a, b, c); }
