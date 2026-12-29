/* gte64: area de trabalho da matematica 3D do PS1 e acesso aos seus campos. As contas estao em gte64_ops.h.
 *
 * Duas arrumacoes para os campos que guardam dois ou tres valores juntos (pontos, matrizes, cores):
 *   normal     como as estruturas em C (SVECTOR, MATRIX, CVECTOR) ficam no N64: carregar e guardar e uma copia. Para projeto decompilado.
 *   GTE64_PS1  como os registradores do PS1. Para o codigo traduzido por ps1aot.py.
 * Todo o projeto usa uma so (defina GTE64_PS1 em todos os arquivos ou em nenhum). gte64_mtc/mfc/ctc/cfc recebem e devolvem valores do PS1 nas duas. */
#ifndef GTE64_H
#define GTE64_H
#include <stdint.h>
typedef struct { uint32_t d[32], c[32]; } Gte64;                          /* d: dados (cop2r0-31), c: controle (cop2r32-63) */
extern Gte64 gte64;
typedef int16_t __attribute__((may_alias)) G64Meia;
typedef uint32_t __attribute__((may_alias, aligned(1))) G64Solto;         /* palavra que pode estar fora do alinhamento de 4 */
#if __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__ && !defined(GTE64_PS1)
#define G64_TROCADO 1
#else
#define G64_TROCADO 0
#endif
#if __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__ && defined(GTE64_PS1)
#define G64_L(r) (((G64Meia *)&(r))[1])
#define G64_H(r) (((G64Meia *)&(r))[0])
#else
#define G64_L(r) (((G64Meia *)&(r))[0])
#define G64_H(r) (((G64Meia *)&(r))[1])
#endif
#if G64_TROCADO
#define G64_XY(x, y) ((uint32_t)(x) << 16 | ((y) & 0xFFFF))
#define G64_R(k) ((k) >> 24)
#define G64_G(k) ((k) >> 16 & 255)
#define G64_BL(k) ((k) >> 8 & 255)
#define G64_RGB(r, g, b, cd) ((uint32_t)(r) << 24 | (uint32_t)(g) << 16 | (uint32_t)(b) << 8 | ((cd) & 0xFF))
#else
#define G64_XY(x, y) ((uint32_t)(y) << 16 | ((x) & 0xFFFF))
#define G64_R(k) ((k) & 255)
#define G64_G(k) ((k) >> 8 & 255)
#define G64_BL(k) ((k) >> 16 & 255)
#define G64_RGB(r, g, b, cd) ((uint32_t)(b) << 16 | (uint32_t)(g) << 8 | (uint32_t)(r) | ((cd) & 0xFF000000))
#endif
/* valor do PS1 <-> como o campo fica guardado (a troca e a mesma nos dois sentidos) */
static inline uint32_t gte64_troca(int cor, uint32_t v) { if (!G64_TROCADO) return v; return cor ? __builtin_bswap32(v) : v << 16 | v >> 16; }

/* zeros a esquerda de x (nao zero). O VR4300 nao tem instrucao para isso; o expoente do numero convertido para double da a conta sem chamar biblioteca */
static inline int gte64_zeros(uint32_t x) {
#if defined(N64)
    union { double d; uint64_t u; } e; e.d = (double)(int64_t)x; return 1054 - (int)(e.u >> 52);
#else
    return __builtin_clz(x);
#endif
}
/* escrita e leitura com os efeitos que o PS1 da a cada campo */
static inline void gte64_mtc(int r, uint32_t v) {
    switch (r) {
    case 0: case 2: case 4: case 12: case 13: case 14: case 1: case 3: case 5: gte64.d[r] = gte64_troca(0, v); break;
    case 6: case 20: case 21: case 22: gte64.d[r] = gte64_troca(1, v); break;
    case 7: case 16: case 17: case 18: case 19: gte64.d[r] = (uint16_t)v; break;
    case 15: gte64.d[12] = gte64.d[13]; gte64.d[13] = gte64.d[14]; gte64.d[14] = gte64_troca(0, v); break;          /* entra na fila de pontos */
    case 28: gte64.d[9] = (v & 0x1F) << 7; gte64.d[10] = (v & 0x3E0) << 2; gte64.d[11] = (v & 0x7C00) >> 3; break;  /* cor de 15 bits */
    case 30: { gte64.d[30] = v; uint32_t x = v ^ (uint32_t)((int32_t)v >> 31); gte64.d[31] = x ? gte64_zeros(x) : 32; break; }
    case 29: case 31: break;
    default: gte64.d[r] = v;
    }
}
static inline uint32_t gte64_mfc(int r) {
    switch (r) {
    case 0: case 2: case 4: case 12: case 13: case 14: return gte64_troca(0, gte64.d[r]);
    case 6: case 20: case 21: case 22: return gte64_troca(1, gte64.d[r]);
    case 15: return gte64_troca(0, gte64.d[14]);
    case 1: case 3: case 5: return G64_L(gte64.d[r]);
    case 8: case 9: case 10: case 11: return (int16_t)gte64.d[r];
    case 28: case 29: { uint32_t o = 0; int i; for (i = 0; i < 3; i++) { int v = (int16_t)gte64.d[9 + i] >> 7; o |= (uint32_t)(v < 0 ? 0 : v > 31 ? 31 : v) << i * 5; } return o; }
    default: return gte64.d[r];
    }
}
static inline void gte64_ctc(int r, uint32_t v) {
    if (r < 24 && (r & 7) < 5) gte64.c[r] = gte64_troca(0, v);                                                      /* as tres matrizes */
    else if (r == 31) { v &= 0x7FFFF000; gte64.c[31] = v | (v & 0x7F87E000 ? 1u << 31 : 0); }
    else gte64.c[r] = v;
}
static inline uint32_t gte64_cfc(int r) {
    if (r == 4 || r == 12 || r == 20) return G64_L(gte64.c[r]);
    if (r < 24 && (r & 7) < 5) return gte64_troca(0, gte64.c[r]);
    if (r == 26 || r == 27 || r == 29 || r == 30) return (int16_t)gte64.c[r];
    return gte64.c[r];
}

/* As operacoes, com os nomes das macros da biblioteca do PS1. sf = desloca 12 bits; os numeros sao os das instrucoes. */
#define GTE64_LISTA(X) \
    X(rtps, 0x180001) X(rtpt, 0x280030) X(nclip, 0x1400006) X(avsz3, 0x158002D) X(avsz4, 0x168002E) X(op0, 0x170000C) X(op12, 0x178000C) X(sqr0, 0xA00428) X(sqr12, 0xA80428) \
    X(rt, 0x480012) X(rtv0, 0x486012) X(rtv1, 0x48E012) X(rtv2, 0x496012) X(rtir, 0x49E012) X(rtir_sf0, 0x41E012) X(rtv0tr, 0x480012) X(rtv1tr, 0x488012) X(rtv2tr, 0x490012) X(rtirtr, 0x498012) \
    X(rtv0bk, 0x482012) X(rtv1bk, 0x48A012) X(rtv2bk, 0x492012) X(rtirbk, 0x49A012) \
    X(ll, 0x4A6412) X(llv0, 0x4A6012) X(llv1, 0x4AE012) X(llv2, 0x4B6012) X(llir, 0x4BE012) X(llv0tr, 0x4A0012) X(llv1tr, 0x4A8012) X(llv2tr, 0x4B0012) X(llirtr, 0x4B8012) X(llv0bk, 0x4A2012) X(llv1bk, 0x4AA012) X(llv2bk, 0x4B2012) X(llirbk, 0x4BA012) \
    X(lc, 0x4DA412) X(lcv0, 0x4C6012) X(lcv1, 0x4CE012) X(lcv2, 0x4D6012) X(lcir, 0x4DE012) X(lcv0tr, 0x4C0012) X(lcv1tr, 0x4C8012) X(lcv2tr, 0x4D0012) X(lcirtr, 0x4D8012) X(lcv0bk, 0x4C2012) X(lcv1bk, 0x4CA012) X(lcv2bk, 0x4D2012) X(lcirbk, 0x4DA012) \
    X(ncs, 0xC8041E) X(nct, 0xD80420) X(nccs, 0x108041B) X(ncct, 0x118043F) X(ncds, 0xE80413) X(ncdt, 0xF80416) X(cc, 0x138041C) X(cdp, 0x1280414) \
    X(dpcs, 0x780010) X(dpct, 0xF8002A) X(dcpl, 0x680029) X(intpl, 0x980011) X(gpf0, 0x190003D) X(gpf12, 0x198003D) X(gpl0, 0x1A0003E) X(gpl12, 0x1A8003E)
#define X(n, o) void gte64_##n(void);
GTE64_LISTA(X)
#undef X
#endif
