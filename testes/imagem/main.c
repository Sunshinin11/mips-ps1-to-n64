/* testes/imagem: a imagem que o RSP grava na tela (rsp_tela64.S) sai igual, ponto a ponto, a que o processador gravaria? Confere a tela e a memoria de video. */
#include "../../desenho/tela64.c"
static uint16_t fonte[(320 * 240 + 64)] __attribute__((aligned(16)));
static int certos, erros;
static uint16_t esperado(const uint16_t *v, int i, TmModo m) { return m == TM_PALAVRA ? *(const uint16_t *)((uintptr_t)(v + i) ^ 2) : v[i]; }
static void confere(int x, int y, int w, int h, int desl, TmModo m, bool rsp) {
    static uint32_t s = 1; for (int i = 0; i < 320 * 240 + 64; i++) { s = s * 1103515245 + 12345; fonte[i] = s >> 16; }
    Ret r = { x, y, w, h }; const uint16_t *v = fonte + desl; int ruim = 0, ruimv = 0; uint32_t t = TICKS_READ(); bool foi = carrega_rsp(&r, v, m); t = TICKS_READ() - t;
    if (!foi) carrega(&r, v, m); uint32_t t2 = TICKS_READ(); tela64_espera(); t2 = TICKS_READ() - t2; room(); list_flush(); rspq_wait();
    const uint16_t *f = UncachedAddr(s_fb->buffer); int p = s_fb->stride / 2;
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
        uint16_t c = esperado(v, j * w + i, m), e = (c & 31) << 11 | (c & 0x3E0) << 1 | (c >> 9 & 0x3E); uint16_t q = f[(y - s_by + j) * p + x - s_bx + i];
        ruim += (q & 0xFFFE) != e; ruimv += texmem[y + j][x + i] != c;
    }
    bool ok = !ruim && !ruimv && foi == rsp; if (ok) certos++; else erros++;
    debugf("%s %3d,%3d %3dx%3d origem+%d modo %d: %s, tela %d errados, memoria %d errados, processador %lu us, espera %lu us\n", ok ? "certo" : "ERRO ", x, y, w, h, desl * 2, m, foi ? "RSP" : "processador", ruim, ruimv, TICKS_TO_US(t), TICKS_TO_US(t2));
}
int main(void) {
    debug_init_isviewer(); tela64_init();
    for (int q = 0; q < 2; q++) {                                               /* as duas telas do jogo: a de cima e a de baixo */
        int b = q * 240; Ambiente a = { .clip = { 0, b, 320, 240 }, .ox = 0, .oy = b, .limpa = true }; tela64_ambiente(&a); static uint32_t fim = 0xFFFFFF; tela64_lista(&fim);
        confere(0, b, 320, 240, 0, TM_PALAVRA, true); confere(0, b, 320, 240, 2, TM_PALAVRA, true); confere(0, b, 320, 240, 0, TM_VALOR, true); confere(0, b, 320, 240, 3, TM_VALOR, true);
        confere(8, b + 16, 304, 100, 2, TM_PALAVRA, true); confere(64, b + 9, 128, 63, 4, TM_PALAVRA, true); confere(312, b, 8, 240, 0, TM_VALOR, false); confere(304, b, 16, 240, 6, TM_PALAVRA, true);
        confere(3, b + 5, 100, 50, 0, TM_VALOR, false); confere(0, b, 320, 4, 0, TM_PALAVRA, false);
        tela64_mostra(&(Ret){ 0, b, 320, 240 });
    }
    debugf("RESULTADO: %d certos, %d erros\n", certos, erros); while (1) ;
}
