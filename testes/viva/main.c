/* testes/viva: a amostra do PS1 aberta no RSP (rsp_viva64.S) e identica, uma por uma, a aberta pelo processador? */
#include "../../som/som64.c"
static uint8_t blocos[4096 * 16] __attribute__((aligned(16))); static int16_t rsp[4 * 28 + 8] __attribute__((aligned(16)));
/* o caminho inteiro: a mesma amostra, com volta no meio ou com fim, tocada pelo mixer com um leitor e com o outro */
static int16_t mix[2][16384 * 2] __attribute__((aligned(16)));
static void mistura(int qual, const uint8_t *ini, const uint8_t *lim, float hz) {
    uint32_t g = s_vid; if (!qual) s_vid = 0; mixer_ch_stop(0); mixer_ch_set_vol(0, .5f, .4f); viva(0, 0, ini, lim, hz); s_vid = g;
    for (int i = 0; i < 16384; i += 512) mixer_poll(mix[qual] + i * 2, 512); mixer_ch_stop(0); rspq_wait();
}
static void toca_tudo(void) {
    static uint8_t t[40 * 16] __attribute__((aligned(16))); static const struct { int volta, fim, repete; float hz; const char *nome; } C_[] = { { 5, 17, 1, 22050, "volta no meio" }, { 0, 0, 1, 11025, "um bloco so, repetindo" }, { 7, 9, 1, 31000, "volta curta" }, { 0, 30, 0, 22050, "toca e acaba" }, { 3, 38, 1, 8000, "grave" }, { 2, 21, 1, 32000, "no limite" } };
    int ok = 0; uint32_t s = 99; mistura(0, blocos, blocos + sizeof blocos, 22050);      /* a primeira vez de um canal sobe o volume aos poucos: fica fora da conta */
    for (int c = 0; c < 6; c++) {
        for (int i = 0; i < 40; i++) { for (int k = 0; k < 16; k++) { s = s * 1103515245 + 12345; t[i * 16 + k] = s >> 16; } t[i * 16] = (i % 5) << 4 | (6 + i % 5); t[i * 16 + 1] = (i == C_[c].volta ? 4 : 0) | (i == C_[c].fim ? 1 | C_[c].repete << 1 : 0); } sai_cache(t, sizeof t);
        for (int q = 0; q < 2; q++) mistura(q, t, t + sizeof t, C_[c].hz);
        int d = 0, m = 0; for (int i = 0; i < 16384 * 2; i++) { int a = ((int16_t *)UncachedAddr(mix[0]))[i], b = ((int16_t *)UncachedAddr(mix[1]))[i]; d += a != b; if (abs(a) > m) m = abs(a); }
        debugf("%s %s: %d amostras diferentes na saida do mixer (pico %d)\n", d || !m ? "ERRO " : "certo", C_[c].nome, d, m); ok += !d && m;
    }
    debugf("RESULTADO: mixer %d de 6 iguais\n", ok);
}
int main(void) {
    static const int8_t F1[5] = { 0, 60, 115, 98, 122 }, F2[5] = { 0, 0, -52, -55, -60 };
    debug_init_isviewer(); som_init(&(SomCfg){ 0 }); uint32_t s = 7, est = PhysicalAddr(s_ve[0]), tc = 0, tr = 0; int certas = 0, erradas = 0, limite = 0, a = 0, b = 0;
    for (int i = 0; i < sizeof blocos; i++) { s = s * 1103515245 + 12345; blocos[i] = s >> 16; }
    /* os primeiros 1500: volume alto e todos os filtros, para bater muito no limite de 16 bits; depois, tudo sorteado */
    for (int i = 0; i < 1500; i++) blocos[i * 16] = (i % 7) << 4 | i % 3; sai_cache(blocos, sizeof blocos);
    for (int i = 0; i < 4096; i += 4) {
        int16_t c[112]; uint32_t t = TICKS_READ(); bool novo = i % 256 == 0; if (novo) a = b = 0;
        for (int m = 0; m < 4; m++) {
            const uint8_t *q = blocos + (i + m) * 16; int sh = q[0] & 15, f = q[0] >> 4; if (sh > 12) sh = 9; if (f > 4) f = 4;
            for (int k = 0; k < 28; k++) { int v = (int16_t)((q[2 + k / 2] >> (k & 1) * 4) << 12) >> sh; v += (a * F1[f] + b * F2[f] + 32) >> 6; if (v < -32768 || v > 32767) limite++; v = v < -32768 ? -32768 : v > 32767 ? 32767 : v; b = a; a = v; c[m * 28 + k] = v; }
        }
        tc += TICKS_READ() - t; data_cache_hit_writeback_invalidate(rsp, sizeof rsp); t = TICKS_READ();
        rspq_write(s_vid, 0, 4 | novo << 8, PhysicalAddr(blocos + i * 16), PhysicalAddr(rsp), est); rspq_wait(); tr += TICKS_READ() - t;
        for (int k = 0; k < 112; k++) if (rsp[k] == c[k]) certas++; else { if (erradas++ < 5) debugf("bloco %d amostra %d: %d, devia ser %d\n", i, k, rsp[k], c[k]); }
    }
    debugf("RESULTADO: %d certas, %d erradas; %d bateram no limite; por bloco: processador %lu ns, RSP com a espera %lu ns\n", certas, erradas, limite, (uint32_t)(TICKS_TO_US(tc) * 1000ull / 4096), (uint32_t)(TICKS_TO_US(tr) * 1000ull / 4096));
    toca_tudo(); while (1) ;
}
