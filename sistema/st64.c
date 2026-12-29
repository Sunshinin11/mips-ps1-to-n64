/* st64: o video do PS1 em pedacos (libcd, funcoes St*). O filme precisa estar na pasta do disco: ./disco ... --com "*.STR". Cada quadro sai com o cabecalho ja nos
 * numeros do N64, e os dados como estao no disco, prontos para DecDCTvlc. So a imagem: o som do filme vai por dados/xa.py.
 * Abrir video no processador do N64 e lento (uns poucos quadros por segundo): serve para o jogo andar; o caminho bom e dados/filme.py + filme64. */
#include <libdragon.h>
#include <string.h>
#include "disco64.h"
#include "libcd.h"
#define MAXQ 8
extern int ds64_video(void), cd64_video(void);      /* setor em que o jogo mandou ler video, ou -1 */
__attribute__((weak)) int ds64_video(void) { return -1; }
static uint8_t *s_an; static uint32_t s_ns; static struct { StHEADER h; uint32_t pos, set; uint8_t st; } Q[MAXQ];     /* st: 0 livre, 1 enchendo, 2 pronto, 3 com o jogo */
static int s_ini = -1, s_lba, s_qe = -1; static uint32_t s_t, s_pos, s_de, s_ate; static void (*s_f)(); static CdlLOC s_vol;
static uint32_t l16(const uint8_t *p) { return p[0] | p[1] << 8; } static uint32_t l32(const uint8_t *p) { return l16(p) | l16(p + 2) << 16; }
void StClearRing(void) { memset(Q, 0, sizeof Q); s_pos = 0; s_qe = -1; s_ini = -1; }
void StSetRing(unsigned long *a, unsigned long n) { s_an = (uint8_t *)a; s_ns = n; StClearRing(); }
void StUnSetRing(void) { s_an = NULL; StClearRing(); }
void StSetMask(unsigned long m, unsigned long a, unsigned long b) { s_de = a; s_ate = b; }
void StSetStream(unsigned long m, unsigned long a, unsigned long b, void (*f)(), void (*g)()) { s_de = a; s_ate = b; s_f = f; s_ini = -1; }
/* lugar para n setores seguidos no anel, sem pisar em quadro que ainda vale */
static bool cabe(uint32_t p, uint32_t n) { if (p + n > s_ns) return false; for (int i = 0; i < MAXQ; i++) if (Q[i].st && p < Q[i].pos + Q[i].set && Q[i].pos < p + n) return false; return true; }
static void setor(const uint8_t *b) {
    if (l16(b) != 0x160 || l16(b + 2) != 0x8001) return;                     /* setor de som */
    uint32_t k = l16(b + 4), n = l16(b + 6), q = l32(b + 8);
    if (!k) {
        if (s_qe >= 0) Q[s_qe].st = 0; s_qe = -1; if (q < s_de || (s_ate && q > s_ate) || !n || n > s_ns) return;
        int i = 0; while (i < MAXQ && Q[i].st) i++; uint32_t p = s_pos; if (!cabe(p, n)) p = 0; if (i == MAXQ || !cabe(p, n)) return;     /* anel cheio: o quadro se perde, como no PS1 */
        Q[i].pos = p; Q[i].set = n; Q[i].st = 1; s_pos = p + n; s_qe = i; Q[i].h = (StHEADER){ l16(b), l16(b + 2), k, n, q, l32(b + 12), l16(b + 16), l16(b + 18), l32(b + 20), l32(b + 24) };
        CdIntToPos(s_lba, (CdlLOC *)Q[i].h.loc);
    }
    if (s_qe < 0 || Q[s_qe].h.frameCount != q || k >= Q[s_qe].set) return;
    memcpy(s_an + Q[s_qe].pos * 2016 + k * 2016, b + 32, 2016); if (k == Q[s_qe].set - 1) { Q[s_qe].st = 2; s_qe = -1; if (s_f) s_f(); }
}
/* (o quadro tem so 16 linhas: um maior que o do filme estouraria a memoria que o jogo reservou)
 * filme que nao esta na ROM: em vez de prender o jogo, saem quadros pretos com a contagem correndo oito vezes mais depressa, ate ele achar que o filme acabou */
static bool s_falso;
__attribute__((weak)) bool filme64_no_setor(int l) { return false; }      /* dados/filme64.c */
static void quadro_preto(void) {
    static uint32_t b[504]; if (!s_ns) return; for (int i = 0; i < MAXQ; i++) if (Q[i].st >= 2) return;
    if (!b[0]) { uint8_t *o = (uint8_t *)b; uint32_t bits = 0; int nb = 0, p = 8; static const uint8_t c[8] = { 120, 0, 0, 0x38, 1, 0, 2, 0 }; memcpy(o, c, 8);
        for (int k = 0; k < 120; k++) { int dc = k % 6 < 2 ? 0 : 0x200; bits = bits << 12 | dc << 2 | 2; nb += 12; while (nb >= 16) { uint16_t w = bits >> (nb - 16); o[p++] = w; o[p++] = w >> 8; nb -= 16; } } }
    memcpy(s_an, b, sizeof b); uint32_t q = (uint32_t)(get_ticks_ms() - s_t) * 120 / 1000 + (s_de ? s_de : 1); if (s_ate && q > s_ate) q = s_ate;
    Q[0].pos = 0; Q[0].set = 1; Q[0].st = 2; Q[0].h = (StHEADER){ 0x160, 0x8001, 0, 1, q, 192, 320, 16, 0, 0 }; CdIntToPos(s_ini + q * 10, (CdlLOC *)Q[0].h.loc); if (s_f) s_f();
}
/* o disco anda sozinho, 150 setores por segundo, desde o pedido de leitura */
void StCdInterrupt(void) {
    int v = ds64_video(); if (v < 0) v = cd64_video(); if (v < 0 || !s_an) { s_ini = -1; return; }
    if (v != s_ini) {
        s_ini = s_lba = v; s_t = get_ticks_ms(); s_falso = false;
        if (filme64_no_setor(v)) { s_falso = true; s_t = get_ticks_ms() - 3600000; }      /* ja passou inteiro: para o jogo, o filme esta no fim */
    }
    if (s_falso) { quadro_preto(); return; }
    int ate = v + 8 + (int)((uint32_t)(get_ticks_ms() - s_t) * 3 / 20), livres = 0; for (int i = 0; i < MAXQ; i++) livres += Q[i].st < 2;
    static uint8_t b[2048] __attribute__((aligned(8)));
    for (int n = 0; s_lba < ate && n < 40; n++) {
        if (s_qe < 0 && livres < 6) { s_t += (ate - s_lba) * 20 / 3; break; }      /* o jogo esta atrasado: o disco espera por ele em vez de perder quadros */
        if (!disco_setores(s_lba, 1, b)) { if (s_lba == v) { s_falso = true; debugf("st64: o filme do setor %d nao esta na ROM: passa em branco. Para ele aparecer, converta-o com dados/filme.py\n", s_lba); quadro_preto(); return; } s_lba = ate; break; }
        setor(b); s_lba++;
    }
}
unsigned long StGetNext(unsigned long **d, unsigned long **c) {
    StCdInterrupt(); int m = -1; for (int i = 0; i < MAXQ; i++) if (Q[i].st == 2 && (m < 0 || Q[i].h.frameCount < Q[m].h.frameCount)) m = i;
    if (m < 0) return 1;
    Q[m].st = 3; *d = (unsigned long *)(s_an + Q[m].pos * 2016); if (c) *c = (unsigned long *)&Q[m].h; memcpy(&s_vol, Q[m].h.loc, 4); return 0;
}
unsigned long StFreeRing(unsigned long *d) { for (int i = 0; i < MAXQ; i++) if (Q[i].st == 3 && (uint8_t *)d == s_an + Q[i].pos * 2016) { Q[i].st = 0; return 0; } return 1; }
int StGetBackloc(CdlLOC *l) { *l = s_vol; return l->minute | l->second | l->sector ? 0 : -1; }
