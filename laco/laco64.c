/* laco64: manda um laco para o RSP, espera e encaixa os pacotes na lista de desenho. Ver laco.py. */
#include <libdragon.h>
#include <string.h>
#include <stdlib.h>
#include "laco64.h"
#include "gte64.h"
#include "ram64.h"
extern rsp_ucode_t *const laco64_u[];
uint32_t laco64_r[36] __attribute__((aligned(16))), laco64_c[32];                    /* 32 registradores, situacao, bytes de anotacao */
static uint32_t s_id[8], s_an[3 * 1024] __attribute__((aligned(16)));
uint32_t laco64_feitos, laco64_cpu, laco64_erros;
#define NARAM(p, n) (((p) >> 21) == 0x400 && (((p) + (n)) >> 21) == 0x400)            /* nos 2 MB do jogo */
static void encaixa(int n) { for (uint32_t *p = s_an, *f = p + n / 4; p < f; p += 3) { uint32_t *o = (uint32_t *)p[0], v = *o; *o = p[1]; *(uint32_t *)p[2] |= v; } }
#ifdef LACO_CONFERE
#define DEIXA(...) do { static int k; if (k++ < 4) debugf("laco: a CPU faz: " __VA_ARGS__); laco64_cpu++; return 0; } while (0)
#else
#define DEIXA(...) do { laco64_cpu++; return 0; } while (0)
#endif
#ifdef LACO_CONFERE
static uint32_t s_ant[16384], s_rsp[16384], s_ot[1024], s_reg[32], s_gte[32], s_ent[32], s_gent[32]; static uint32_t s_de; static int s_tam, s_nan, s_qual = -1;
#endif
__attribute__((section(".text.quente"))) int laco64(int n) {
    const Laco64 *l = &laco64_t[n]; uint32_t v = laco64_r[l->conta];
    if (v - 1 >= 1023) DEIXA("%lu voltas\n", v);
    if (l->luz) for (int i = 13; i < 16; i++) if (gte64.c[i] + 0x10000000u >= 0x20000000u) DEIXA("cor de fundo %08lx\n", gte64.c[i]);
    for (const LacoArea *a = l->a; a->reg; a++) { uint32_t p = laco64_r[a->reg] + a->lo; int t = a->hi - a->lo + v * a->passo; if (!a->grava && p >> 10 == 0x1F800000 >> 10) continue; if (!NARAM(p, a->grava ? t : 0)) DEIXA("$%d em %08lx\n", a->reg, p); }
#ifdef LACO_CONFERE
    s_tam = 0; memcpy(s_ent, laco64_r, 128); memcpy(s_gent, gte64.d, 128);
    for (const LacoArea *a = l->a; a->reg; a++) if (a->grava) { s_de = (laco64_r[a->reg] + a->lo) & ~3; s_tam = (a->hi - a->lo + v * a->passo + 7) & ~3; if (s_tam > sizeof s_ant) return 0; memcpy(s_ant, (void *)s_de, s_tam); }
#endif
    /* o RSP nao enxerga 1F800000: recebe o endereco verdadeiro, e a volta e desfeita no fim */
    const uint32_t rapida = (uint32_t)ram64_rapida - 0x1F800000; uint32_t tr = 0; for (const LacoArea *a = l->a; a->reg; a++) if (laco64_r[a->reg] >> 10 == 0x1F800000 >> 10) { tr |= 1u << a->reg; laco64_r[a->reg] += rapida; }
    for (const LacoArea *a = l->a; a->reg; a++) {
        uint32_t p = laco64_r[a->reg] + a->lo; int t = a->hi - a->lo + v * a->passo + (p & 15); p &= ~15;
        if (a->grava) data_cache_hit_writeback_invalidate((void *)p, t); else data_cache_hit_writeback((void *)p, t);
    }
    if (!s_id[l->micro]) { rspq_init(); s_id[l->micro] = rspq_overlay_register(laco64_u[l->micro]); data_cache_hit_writeback_invalidate(s_an, sizeof s_an); }
    laco64_r[32] = 0; data_cache_hit_writeback_invalidate(laco64_r, 144); data_cache_hit_writeback_invalidate(&gte64, sizeof gte64); data_cache_hit_invalidate(s_an, (v * 12 + 207) & ~15);
    volatile uint32_t *fim = UncachedAddr(&laco64_r[32]);
    rspq_write(s_id[l->micro], l->comando, 0, PhysicalAddr(laco64_r), PhysicalAddr(&gte64), PhysicalAddr(s_an)); rspq_flush();
    while (!fim[0]) {}
    for (const LacoArea *a = l->a; a->reg; a++) if (tr >> a->reg & 1) laco64_r[a->reg] -= rapida;
    if (fim[0] != 1) DEIXA("indice acima de 127, laco %d\n", n);
#ifdef LACO_CONFERE
    s_nan = fim[1]; memcpy(s_rsp, (void *)s_de, s_tam); memcpy(s_reg, laco64_r, 128); memcpy(s_gte, gte64.d, 128); s_qual = n;
    memcpy(laco64_r, s_ent, 128); memcpy(gte64.d, s_gent, 128); memcpy((void *)s_de, s_ant, s_tam); for (int i = 0; i < s_nan / 12; i++) s_ot[i] = *(uint32_t *)s_an[i * 3];
    return 0;
#endif
    encaixa(fim[1]); laco64_feitos++; return 1;
}
void laco64_confere(void) {
#ifdef LACO_CONFERE
    if (s_qual < 0) return; const Laco64 *l = &laco64_t[s_qual]; int e = 0; static int avisos, feitos;
    /* a lista como ficaria: cada pacote guarda o que havia no lugar dele; dois encaixes no mesmo lugar formam corrente */
    for (int i = 0; i < s_nan / 12; i++) {
        uint32_t *p = &s_an[i * 3], v = s_ot[i]; for (int j = 0; j < i; j++) if (s_an[j * 3] == p[0]) v = s_an[j * 3 + 1];
        s_rsp[(p[2] - s_de) / 4] |= v;
        bool ult = true; for (int j = i + 1; j < s_nan / 12; j++) if (s_an[j * 3] == p[0]) ult = false;
        if (ult && *(uint32_t *)p[0] != p[1]) { e++; if (avisos++ < 20) debugf("laco %d: lista em %08lx cpu %08lx rsp %08lx\n", s_qual, p[0], *(uint32_t *)p[0], p[1]); }
    }
    for (int i = 0; i < s_tam / 4; i++) if (((uint32_t *)s_de)[i] != s_rsp[i]) { e++; if (avisos++ < 20) debugf("laco %d: +%x cpu %08lx rsp %08lx\n", s_qual, i * 4, ((uint32_t *)s_de)[i], s_rsp[i]); }
    for (int r = 2; r < 26; r++) if (l->sai >> r & 1 && laco64_c[r] != s_reg[r]) { e++; if (avisos++ < 20) debugf("laco %d: $%d cpu %08lx rsp %08lx\n", s_qual, r, laco64_c[r], s_reg[r]); }
    for (int r = 0; r < 31; r++) if (gte64.d[r] != s_gte[r]) { e++; if (avisos++ < 20) debugf("laco %d: gte %d cpu %08lx rsp %08lx\n", s_qual, r, gte64.d[r], s_gte[r]); }
    if (e) laco64_erros++; if (++feitos % 500 == 0) debugf("laco: %d conferidos, %lu com diferenca, %lu deixados para a CPU\n", feitos, laco64_erros, laco64_cpu); s_qual = -1;
#endif
}
