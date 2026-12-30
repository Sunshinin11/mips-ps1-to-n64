/* aparelho64: jogos que escrevem direto nos chips do PS1, sem passar pela biblioteca (drivers de som proprios, listas mandadas a mao para a GPU).
 * Nao ha emulador: cada registrador vira o pedido equivalente aos modulos do kit. Um acesso custa uma excecao, perto de 2 microssegundos. */
#include "ponte64_nat.h"
#include <stdlib.h>
#include "som64.h"
#include "tela64.h"
#pragma weak som_ram
#pragma weak som_amostra
#pragma weak som_toca_direto
#pragma weak som_toca_ruido
#pragma weak som_ruido_relogio
#pragma weak som_tom
#pragma weak som_volume_direto
#pragma weak som_adsr
#pragma weak som_envelope
#pragma weak som_estado
#pragma weak som_solta
#pragma weak som_mestre
#pragma weak som_eco_vozes
extern volatile uint32_t ponte_vb; static uint16_t R[0x800];      /* o que o jogo escreveu, para as leituras */
static void falta(uint32_t a, bool le) { static uint16_t v[32]; static int n; uint16_t k = a & 0xFFF; for (int i = 0; i < n; i++) if (v[i] == k) return; if (n < 32) { v[n++] = k; debugf("ponte: o jogo %s o registrador %08lx, que o kit nao atende\n", le ? "le" : "escreve", (unsigned long)a); } }
/* ---- GPU: GP0 (1810) recebe palavras; cada comando completo vira um pacote da lista de sempre */
static uint32_t G[2 + 260], s_disp; static bool s_24; static int s_gn, s_larg = 320, s_alt = 240; static struct { Ret r; uint32_t *b; int n, i; } I, O;
static int quantas(const uint32_t *g, int n) {
    int c = g[0] >> 24, t = c >> 5;
    if (t == 1) { int v = c & 8 ? 4 : 3; return 1 + v + (c & 4 ? v : 0) + (c & 0x10 ? v - 1 : 0); }
    if (t == 2) { if (!(c & 8)) return c & 0x10 ? 4 : 3; return n > 3 && (g[n - 1] & 0xF000F000) == 0x50005000 ? n : n >= 256 ? n : n + 1; }
    if (t == 3) return 2 + (c & 4 ? 1 : 0) + (c & 0x18 ? 0 : 1);
    return t == 4 ? 4 : t == 5 || t == 6 ? 3 : c == 2 ? 3 : 1;
}
static Ret area(uint32_t p, uint32_t z) { return (Ret){ p & 1023, p >> 16 & 511, ((z & 0xFFFF) - 1 & 1023) + 1, ((z >> 16) - 1 & 511) + 1 }; }
static void gp0(uint32_t w) {
    if (I.n) { I.b[I.i++] = w; if (I.i == I.n) { tela64_carrega(&I.r, I.b, TM_PALAVRA); free(I.b); I.n = 0; } return; }
    uint32_t *g = G + 1; if (!s_gn && !(w >> 24)) return; g[s_gn++] = w; if (s_gn < quantas(g, s_gn)) return; int c = g[0] >> 24, n = s_gn; s_gn = 0;
    if (c >> 5 == 5) { I.r = area(g[1], g[2]); I.n = (I.r.w * I.r.h + 1) / 2; I.i = 0; I.b = malloc(I.n * 4); assertf(I.b, "ponte: sem memoria para a imagem"); return; }
    if (c >> 5 == 6) { free(O.b); O.r = area(g[1], g[2]); O.n = (O.r.w * O.r.h + 1) / 2; O.i = 0; O.b = malloc(O.n * 4 + 4); assertf(O.b, "ponte: sem memoria para a imagem"); tela64_guarda(&O.r, O.b, TM_PALAVRA); return; }
    if (c >> 5 == 4) { Ret r = area(g[1], g[3]); tela64_move(&r, g[2] & 1023, g[2] >> 16 & 511); return; }
    if (c == 2) { Ret r = area(g[1], g[2]); r.x &= ~15; r.w = (r.w + 15) & ~15; tela64_pinta(&r, g[0], g[0] >> 8, g[0] >> 16); return; }
    if (c == 1 || c == 0x1F) return; G[0] = (uint32_t)n << 24 | 0xFFFFFF; tela64_lista(G);
}
static void gp1(uint32_t w) {
    int c = w >> 24 & 63; if (c == 0 || c == 1) { s_gn = 0; if (I.n) free(I.b); I.n = 0; if (!c) tela64_apaga(true); } else if (c == 3) tela64_apaga(w & 1);
    else if (c == 5) { s_disp = w; Ret r = { w & 1023, w >> 10 & 511, s_larg, s_alt }; if (s_24) tela64_mostra24(&r); else tela64_mostra(&r); ponte_info.quadros++; } else if (c == 8) { static const int L[4] = { 256, 320, 512, 640 }; s_larg = w & 64 ? 368 : L[w & 3]; s_alt = (w & 0x24) == 0x24 ? 480 : 240; s_24 = w & 16; }
}
/* ---- DMA: canal 2 (GPU), 4 (som) e 6 (limpa a lista de ordem) */
static uint32_t s_ma[7], s_bc[7], s_ch[7], s_spu;
static void dma(int k) {
    uint32_t a = (s_ma[k] & 0x1FFFFC) | 0x80000000, c = s_ch[k], n = (s_bc[k] & 0xFFFF ? s_bc[k] & 0xFFFF : 0x10000) * (c >> 9 & 3 ? s_bc[k] >> 16 ? s_bc[k] >> 16 : 0x10000 : 1); uint32_t *p = (uint32_t *)a; if (a + n * 4 > 0x80200000) n = (0x80200000 - a) / 4;
    if (k == 6) { uint32_t q = a; for (uint32_t i = s_bc[k] & 0xFFFF ? s_bc[k] & 0xFFFF : 0x10000; i > 1 && q > 0x80000000; i--, q -= 4) ps1_w32(q, (q - 4) & 0xFFFFFF); ps1_w32(q, 0xFFFFFF); }
    else if (k == 2 && (c >> 9 & 3) == 2) tela64_lista(p);
    else if (k == 2 && c & 1) { if (I.n && !I.i && n >= (uint32_t)I.n) { tela64_carrega(&I.r, p, TM_PALAVRA); free(I.b); p += I.n; n -= I.n; I.n = 0; } while (n--) gp0(*p++); }
    else if (k == 2) while (n--) *p++ = O.b && O.i < O.n ? O.b[O.i++] : 0;
    else if (k == 4) { if (c & 1 && som_ram) { PtCru q; void *d = pt_cru(&q, a, n * 4); som_ram(s_spu, d, n * 4); pt_cru_fim(&q, false); } else if (!(c & 1)) memset(p, 0, n * 4); s_spu += n * 4; }
    else falta(0x1F801080 + k * 16, false);
    s_ch[k] &= ~0x11000000; if (k == 2) DeliverEvent(0xF0000002, 0x20); if (k == 4) DeliverEvent(0xF0000009, 0x20);
}
/* ---- som: 24 vozes de 16 bytes em 1C00, e os comandos gerais */
static uint32_t s_ruido, s_eco; static uint8_t s_por[64]; static int s_np;
static void porta(void) { if (s_np && som_ram) { som_ram(s_spu, s_por, s_np); s_spu += s_np; } s_np = 0; }
static void liga(uint32_t m) { if (som_toca_direto) for (int v = 0; v < 24; v++) if (m >> v & 1) { const uint16_t *r = &R[(0xC00 + v * 16) / 2]; int l = (int16_t)(r[0] << 1) >> 1, d = (int16_t)(r[1] << 1) >> 1; if (r[0] >> 15) l = 0x3FFF; if (r[1] >> 15) d = 0x3FFF;
    if (s_ruido >> v & 1) som_toca_ruido(v, R[0xDAA / 2] >> 8 & 63, l, d, r[4], r[5]); else som_toca_direto(v, som_amostra(r[3] * 8), r[2], l, d, r[4], r[5]); } }
static void spu(uint32_t o, uint16_t w) {
    R[o / 2] = w; if (!som_ram) return; if (o < 0xD80) { int v = (o - 0xC00) / 16; const uint16_t *r = &R[(0xC00 + v * 16) / 2]; int k = o & 15; if (k < 4) som_volume_direto(v, r[0] >> 15 ? 0x3FFF : (int16_t)(r[0] << 1) >> 1, r[1] >> 15 ? 0x3FFF : (int16_t)(r[1] << 1) >> 1); else if (k == 4) som_tom(v, w); else if (k == 8 || k == 10) som_adsr(v, r[4], r[5]); return; }
    int alto = o & 2 ? 16 : 0; uint32_t m = (uint32_t)w << alto, qual = 0xFFFFu << alto;
    switch (o & ~2) {
    case 0xD80: { int l = (int16_t)(R[0xD80 / 2] << 1) >> 1, r = (int16_t)(R[0xD82 / 2] << 1) >> 1; som_mestre((l > r ? l : r) / 16383.f); return; }
    case 0xD88: porta(); liga(m); return; case 0xD8C: som_solta(m & 0xFFFFFF); return; case 0xD94: s_ruido = (s_ruido & ~qual) | m; return;
    case 0xD98: s_eco = (s_eco & ~qual) | m; som_eco_vozes(0xFFFFFF, false); som_eco_vozes(s_eco & 0xFFFFFF, true); return; }
    if (o == 0xDA6) { porta(); s_spu = w * 8; } else if (o == 0xDA8) { s_por[s_np++] = w; s_por[s_np++] = w >> 8; if (s_np == 64) porta(); } else if (o == 0xDAA) { porta(); som_ruido_relogio(w >> 8 & 63); }
}
/* ---- contadores */
static struct { uint32_t t0; uint16_t alvo, modo; } T[3];
static uint32_t conta(int k) { static const uint32_t HZ[3] = { 33868800, 33868800, 33868800 }; uint32_t hz = HZ[k]; int f = T[k].modo >> 8 & 3; if (k == 0 && f & 1) hz = 5322240; if (k == 1 && f & 1) hz = 15734; if (k == 2 && f & 2) hz /= 8; uint64_t v = (uint64_t)(uint32_t)TICKS_DISTANCE(T[k].t0, TICKS_READ()) * hz / TICKS_PER_SECOND; uint32_t z = T[k].modo & 8 && T[k].alvo ? T[k].alvo + 1u : 0x10000; return v % z; }
static uint32_t s_ack, s_ist;
static uint32_t le(uint32_t o, int z) {           /* o = endereco - 1F801000; z = bytes */
    if (o >= 0xC00 && o < 0xE00) { if (z == 4) return le(o, 2) | le(o + 2, 2) << 16; if (o < 0xD80 && (o & 15) == 12) return som_envelope ? som_envelope((o - 0xC00) / 16) : 0; if (o == 0xDAE) return R[0xDAA / 2] & 63; if (o == 0xDA6) return R[o / 2]; if (o == 0xD9C || o == 0xD9E) { uint32_t m = 0; for (int v = 0; som_estado && v < 24; v++) if (!som_estado(v)) m |= 1u << v; return m >> (o & 2) * 8 & 0xFFFF; } return R[o / 2]; }
    if (o == 0x814) return 0x1C000000 | (ponte_vb & 1) << 31 | (O.b && O.i < O.n) << 27 | (uint32_t)(s_larg == 320) << 17; if (o == 0x810) return O.b && O.i < O.n ? O.b[O.i++] : 0;
    if (o >= 0x80 && o < 0xF0) { int k = (o - 0x80) / 16; return (o & 12) == 0 ? s_ma[k] : (o & 12) == 4 ? s_bc[k] : s_ch[k]; }
    if (o >= 0x100 && o < 0x130) { int k = (o - 0x100) / 16; return (o & 12) == 0 ? conta(k) : (o & 12) == 4 ? T[k].modo | 0x1C00 : T[k].alvo; }
    if ((o & ~3) == 0x70) { if (ponte_vb != s_ack) s_ist |= 1; return s_ist >> (o & 2) * 8; }
    if (o >= 0x40 && o < 0x60) return o == 0x44 ? 5 : 0xFF; if (o >= 0x800 && o < 0x830) falta(0x1F801000 + o, true);
    return z == 4 ? R[o / 2] | (uint32_t)R[o / 2 + 1] << 16 : z == 2 ? R[o / 2] : R[o / 2] >> (o & 1) * 8 & 255;
}
static void escreve(uint32_t o, uint32_t w, int z) {
    if (o >= 0xC00 && o < 0xE00) { spu(o & ~1, w); if (z == 4) spu((o & ~1) + 2, w >> 16); return; }
    if (o == 0x810) { gp0(w); return; } if (o == 0x814) { gp1(w); return; }
    if (o >= 0x80 && o < 0xF0) { int k = (o - 0x80) / 16; if ((o & 12) == 0) s_ma[k] = w; else if ((o & 12) == 4) { if (z == 2) s_bc[k] = o & 2 ? (s_bc[k] & 0xFFFF) | w << 16 : (s_bc[k] & 0xFFFF0000) | (w & 0xFFFF); else s_bc[k] = w; } else { s_ch[k] = w; if (w & 0x01000000) dma(k); } return; }
    if (o >= 0x100 && o < 0x130) { int k = (o - 0x100) / 16; if ((o & 12) == 8) T[k].alvo = w; else { if ((o & 12) == 4) T[k].modo = w; T[k].t0 = TICKS_READ(); } return; }
    if ((o & ~3) == 0x70) { if (z == 2) w |= o & 2 ? 0xFFFF : 0xFFFF0000; if (ponte_vb != s_ack) s_ist |= 1; s_ack = ponte_vb; s_ist &= w; return; }
    if (o >= 0x800 && o < 0x830) falta(0x1F801000 + o, false);
    if (z == 4) R[o / 2] = w, R[o / 2 + 1] = w >> 16; else if (z == 2) R[o / 2] = w; else { int d = (o & 1) * 8; R[o / 2] = (R[o / 2] & ~(255 << d)) | (w & 255) << d; }
}
/* o salto cujo lugar de espera tinha o acesso: para onde ele vai */
static uint32_t salto(uint32_t *r, uint32_t pc, uint32_t i) {
    int op = i >> 26, s = r[i >> 21 & 31], t = r[i >> 16 & 31]; uint32_t d = pc + 4 + ((int16_t)i << 2), n = pc + 8; int k = i >> 16 & 31;
    switch (op) { case 0: if ((i & 63) == 9) r[i >> 11 & 31] = n; return (i & 63) == 8 || (i & 63) == 9 ? s : n; case 1: { bool v = k & 1 ? s >= 0 : s < 0; if (k & 16) r[31] = n; return v ? d : n; }
    case 3: r[31] = n; case 2: return (pc + 4 & 0xF0000000) | (i & 0x3FFFFFF) << 2; case 4: return s == t ? d : n; case 5: return s != t ? d : n; case 6: return s <= 0 ? d : n; case 7: return s > 0 ? d : n; } return n;
}
void ponte_liga(void);
uint32_t ps1aot_aparelho(uint32_t *r, uint32_t pc, uint32_t causa) {
    bool at = causa >> 31; uint32_t i = *(uint32_t *)(pc + (at ? 4 : 0)), base = r[i >> 21 & 31]; int op = i >> 26, rt = i >> 16 & 31; uint32_t v = r[rt];
    uint32_t vai = at ? salto(r, pc, *(uint32_t *)pc) : pc + 4, a = base + (int16_t)i; int z = (op & 3) == 3 ? 4 : (op & 3) == 1 ? 2 : 1; uint32_t o = (z == 4 ? a : z == 2 ? a ^ 2 : a ^ 3) & 0xFFF;
    if (i == 0xAC201FF0 && !at) { ponte_liga(); return vai; }                     /* chamada para um modulo que acabou de ser aberto na memoria (Aot.ligado) */
    if (a - 0x80000000u < 0x200000u && !(a & (z - 1))) {                             /* RAM do jogo: o endereco so tinha dado a volta em 32 bits. O codigo ja trocou a posicao dos bytes */
        switch (op) { case 0x23: v = *(uint32_t *)a; break; case 0x20: v = (int8_t)*(uint8_t *)a; break; case 0x24: v = *(uint8_t *)a; break; case 0x21: v = (int16_t)*(uint16_t *)a; break; case 0x25: v = *(uint16_t *)a; break;
            case 0x2B: *(uint32_t *)a = v; return vai; case 0x29: *(uint16_t *)a = v; return vai; case 0x28: *(uint8_t *)a = v; return vai; default: assertf(0, "ponte: acesso que nao sei fazer: %08lx em %08lx", (unsigned long)i, (unsigned long)pc); }
        if (rt) r[rt] = v; return vai;
    }
    if (op == 0x23 || op == 0x20 || op == 0x21 || op == 0x24 || op == 0x25) { uint32_t w = le(o, z); if (z == 2) w = op & 4 ? w & 0xFFFF : (uint32_t)(int16_t)w; if (z == 1) w = op & 4 ? w & 255 : (uint32_t)(int8_t)w; if (rt) r[rt] = w; }
    else if (op == 0x2B || op == 0x28 || op == 0x29) escreve(o, z == 4 ? v : z == 2 ? v & 0xFFFF : v & 255, z);
    else assertf(0, "ponte: acesso que nao sei fazer: %08lx em %08lx, endereco %08lx, $sp %08lx", (unsigned long)i, (unsigned long)pc, (unsigned long)a, (unsigned long)r[29]);
    r[0] = 0; return vai;
}
